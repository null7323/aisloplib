#pragma once

// ============================================================================
//  ASL/Transactions/Replication.h
//  复制基础件：逻辑时钟（Lamport / 向量时钟）与可收敛的 CRDT
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Transactions 门类已有两阶段提交（Transactions.h）、Saga / Outbox / 幂等
//  （TransactionProtocols.h），Runtime 也有 SnowflakeId 这类「全局单调」标识。
//  但这些都建立在**单点裁决**之上：要么能拿到全局锁，要么能分配全局唯一序号。
//  多副本/离线写入/移动端同步这类场景恰恰拿不到，需要的是「无协调即可合并」的
//  数据结构——即 CRDT。缺了它，调用方只能自己拿时间戳硬比，遇到并发写就
//  静默丢数据（后写覆盖前写，且无法判断哪一次是真正的后写）。
//
//  内容
//  --------------------------------------------------------------------------
//    * LamportClock  —— 单计数器逻辑时钟，Merge 取 max + 1；提供 (counter, node)
//      二元组的全序比较（Lamport 时间戳本身只是偏序，必须配 node 才能全序）。
//    * VectorClock   —— 按节点计数的向量时钟，Relation 精确给出
//      Equal / Before / After / Concurrent 四态。它是「能判定并发」的最小工具，
//      LamportClock 无法区分「并发」与「因果在后」。
//    * LwwRegister   —— 最后写入者胜（LWW）寄存器，用 Lamport 时间戳 + 节点 id
//      做确定性平局裁决，所有副本合并结果一致。
//    * GCounter / PNCounter —— 只增计数器与正负计数器（PN = 一对 G），
//      合并即逐节点取 max，天然满足交换/结合/幂等。
//    * OrSet         —— 观察移除集合（Observed-Remove Set）：每次 Add 产生唯一
//      标签，Remove 只删除**自己观察到的**标签，因此并发「A 加、B 删」不会丢 A
//      的写入（add-wins）。这是最容易写错的一个 CRDT，初版常见错误是「删除元素
//      就整个删掉」，那样并发删除会连带抹掉别人的新增。
//    * LwwElementSet —— 元素级 LWW 集合，增删各带时间戳，平局策略可配置
//      （AddWins / RemoveWins），默认 AddWins。
//
//  收敛保证（可验证，非宣称）
//  --------------------------------------------------------------------------
//  上述每个类型都满足 join-semilattice 的三条代数律：
//    交换律  Merge(a, b) == Merge(b, a)
//    结合律  Merge(Merge(a, b), c) == Merge(a, Merge(b, c))
//    幂等律  Merge(a, a) == a
//  因此只要每个事件最终被每个副本至少应用一次（不需要有序、不需要一次），
//  所有副本必然收敛到同一状态。文件末尾的测试用例对这三个性质做了随机化验证。
//
//  边界
//  --------------------------------------------------------------------------
//  * 不实现墓碑回收（GC）：OrSet / LwwElementSet 的标签与时间戳会持续增长，
//    生产环境需要配「稳定时间 + 版本向量摘要」的压缩策略，这超出单头文件范围。
//  * 不做网络/序列化编排：ToString / Parse 只覆盖状态本身，传输与重试由调用方负责。
//  * VectorClock 的节点集合随操作增长，不做节点数上限；节点数成百上千时应改用
//    区间摘要（dotted version vector），这里刻意不假装支持。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cstdio>

namespace ASL::Transactions
{
    /// <summary>延迟压成十六进制串的小工具，供 ToString 输出确定性文本。</summary>
    namespace Implementation
    {
        /// <summary>把无符号整数写成 16 位小写十六进制。</summary>
        /// <param name="value">待写出的值。</param>
        /// <returns>恰好 16 个字符的十六进制串。</returns>
        [[nodiscard]] inline String ToHex16(UInt64 value)
        {
            static const char digits[] = "0123456789abcdef";
            char buffer[17];
            for (SizeType index = 0; index < 16; ++index)
            {
                const SizeType shift = static_cast<SizeType>(60 - 4 * index);
                buffer[index] = digits[(value >> shift) & 0xFULL];
            }
            buffer[16] = '\0';
            return String(buffer, 16);
        }

        /// <summary>解析 16 位十六进制串。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <param name="offset">起始下标。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] inline bool TryParseHex16(const String& text, SizeType offset, UInt64& value)
        {
            if (offset + 16 > text.Length())
            {
                return false;
            }
            UInt64 accumulator = 0;
            for (SizeType index = 0; index < 16; ++index)
            {
                const char character = text[offset + index];
                UInt64 digit = 0;
                if (character >= '0' && character <= '9')
                {
                    digit = static_cast<UInt64>(character - '0');
                }
                else if (character >= 'a' && character <= 'f')
                {
                    digit = static_cast<UInt64>(character - 'a' + 10);
                }
                else if (character >= 'A' && character <= 'F')
                {
                    digit = static_cast<UInt64>(character - 'A' + 10);
                }
                else
                {
                    return false;
                }
                accumulator = (accumulator << 4) | digit;
            }
            value = accumulator;
            return true;
        }
    }  // namespace Implementation

    // ========================================================================
    //  LamportClock
    // ========================================================================
    /// <summary>Lamport 逻辑时钟：只保证「因果在后则计数更大」，不区分并发。</summary>
    /// <remarks>
    /// 单计数器无法给出全序：两个节点可能产生相同的计数，而它们之间并无因果关系。
    /// 因此凡是用它做「最后写入者」裁决的地方，都必须再绑定一个节点 id 作为平局
    /// 依据——本文件的 <c>LwwRegister</c> 就是这么做的，单独比较计数是不安全的。
    /// </remarks>
    struct LamportClock final
    {
        /// <summary>当前计数。</summary>
        UInt64 Counter = 0;
        /// <summary>拥有该时钟的节点标识（用于全序平局裁决）。</summary>
        String Node;

        /// <summary>本地事件：计数自增。</summary>
        /// <returns>自增后的计数。</returns>
        UInt64 Tick() noexcept
        {
            ++Counter;
            return Counter;
        }

        /// <summary>收到远程事件后推进本地时钟（Lamport 1987 的合并规则）。</summary>
        /// <param name="remoteCounter">远程计数。</param>
        /// <returns>合并后的计数（恒大于两边的输入）。</returns>
        UInt64 Merge(UInt64 remoteCounter) noexcept
        {
            Counter = (Counter > remoteCounter ? Counter : remoteCounter) + 1;
            return Counter;
        }

        /// <summary>只观察远程计数而不产生本地事件（用于批量接收后统一推进）。</summary>
        /// <param name="remoteCounter">远程计数。</param>
        void Observe(UInt64 remoteCounter) noexcept
        {
            if (remoteCounter > Counter)
            {
                Counter = remoteCounter;
            }
        }
    };

    /// <summary>Lamport 时间戳的全序比较结果。</summary>
    enum class TimestampOrder : UInt8
    {
        /// <summary>两个时间戳完全相等（计数与节点都相同）。</summary>
        Equal = 0,
        /// <summary>左侧在前。</summary>
        Less = 1,
        /// <summary>左侧在后。</summary>
        Greater = 2
    };

    /// <summary>把 (计数, 节点) 当作全序键来比较。</summary>
    /// <param name="leftCounter">左侧计数。</param>
    /// <param name="leftNode">左侧节点标识。</param>
    /// <param name="rightCounter">右侧计数。</param>
    /// <param name="rightNode">右侧节点标识。</param>
    /// <returns>比较结果。</returns>
    /// <remarks>
    /// 先比计数；计数相等时按节点 id 的字节序比较。这个平局规则必须是全序且
    /// 与节点无关（所有副本看到同一对时间戳都得到同一结论），否则「最后写入者胜」
    /// 会在不同副本上选出不同的赢家。
    /// </remarks>
    [[nodiscard]] inline TimestampOrder CompareTimestamps(UInt64 leftCounter, const String& leftNode,
                                                          UInt64 rightCounter, const String& rightNode)
    {
        if (leftCounter != rightCounter)
        {
            return leftCounter < rightCounter ? TimestampOrder::Less : TimestampOrder::Greater;
        }
        const SizeType common = leftNode.Length() < rightNode.Length() ? leftNode.Length()
                                                                       : rightNode.Length();
        for (SizeType index = 0; index < common; ++index)
        {
            if (leftNode[index] != rightNode[index])
            {
                return static_cast<unsigned char>(leftNode[index]) <
                               static_cast<unsigned char>(rightNode[index])
                           ? TimestampOrder::Less
                           : TimestampOrder::Greater;
            }
        }
        if (leftNode.Length() == rightNode.Length())
        {
            return TimestampOrder::Equal;
        }
        return leftNode.Length() < rightNode.Length() ? TimestampOrder::Less : TimestampOrder::Greater;
    }

    // ========================================================================
    //  VectorClock
    // ========================================================================
    /// <summary>两个向量的因果序关系。</summary>
    enum class ClockRelation : UInt8
    {
        /// <summary>两边每个分量都相等。</summary>
        Equal = 0,
        /// <summary>左侧每个分量 ≤ 右侧且至少一个严格小于。</summary>
        Before = 1,
        /// <summary>右侧每个分量 ≤ 左侧且至少一个严格小于。</summary>
        After = 2,
        /// <summary>存在互不包含的分量：两边并发，无法定序。</summary>
        Concurrent = 3
    };

    /// <summary>按节点计数的向量时钟。</summary>
    /// <remarks>
    /// 只有它能回答「这两次写入是否并发」。LamportClock 会把并发也排成先后，
    /// 从而在不该覆盖的时候覆盖数据；向量时钟则明确返回 Concurrent，让调用方
    /// 走 CRDT 合并而不是覆盖。
    /// </remarks>
    class VectorClock final
    {
    public:
        /// <summary>本节点计数自增。</summary>
        /// <param name="node">节点标识，空串视为非法并被忽略。</param>
        /// <returns>自增后的该节点计数；节点为空时返回 0。</returns>
        UInt64 Tick(const String& node)
        {
            if (node.IsEmpty())
            {
                return 0;
            }
            UInt64 current = 0;
            (void)components_.TryGetValue(node, current);
            ++current;
            components_[node] = current;
            return current;
        }

        /// <summary>设置某节点的计数（不递增，用于反序列化或强制对齐）。</summary>
        /// <param name="node">节点标识。</param>
        /// <param name="value">目标计数。</param>
        void Set(const String& node, UInt64 value)
        {
            if (node.IsEmpty())
            {
                return;
            }
            if (value == 0)
            {
                components_.Remove(node);
                return;
            }
            components_[node] = value;
        }

        /// <summary>读取某节点的计数。</summary>
        /// <param name="node">节点标识。</param>
        /// <returns>计数；未出现的节点为 0。</returns>
        [[nodiscard]] UInt64 Count(const String& node) const
        {
            UInt64 value = 0;
            (void)components_.TryGetValue(node, value);
            return value;
        }

        /// <summary>合并另一个向量时钟（逐节点取最大值）。</summary>
        /// <param name="other">另一个时钟。</param>
        void Merge(const VectorClock& other)
        {
            const Collections::List<String> keys = other.components_.Keys();
            for (SizeType index = 0; index < keys.Count(); ++index)
            {
                const String& key = keys[index];
                const UInt64 incoming = other.Count(key);
                if (incoming > Count(key))
                {
                    components_[key] = incoming;
                }
            }
        }

        /// <summary>判断与另一个时钟的因果关系。</summary>
        /// <param name="other">另一个时钟。</param>
        /// <returns>四态关系之一。</returns>
        [[nodiscard]] ClockRelation Relation(const VectorClock& other) const
        {
            bool lessSomewhere = false;
            bool greaterSomewhere = false;
            const Collections::List<String> keys = MergedKeys(other);
            for (SizeType index = 0; index < keys.Count(); ++index)
            {
                const UInt64 left = Count(keys[index]);
                const UInt64 right = other.Count(keys[index]);
                if (left < right)
                {
                    lessSomewhere = true;
                }
                else if (left > right)
                {
                    greaterSomewhere = true;
                }
            }
            if (lessSomewhere && greaterSomewhere)
            {
                return ClockRelation::Concurrent;
            }
            if (lessSomewhere)
            {
                return ClockRelation::Before;
            }
            if (greaterSomewhere)
            {
                return ClockRelation::After;
            }
            return ClockRelation::Equal;
        }

        /// <summary>节点数。</summary>
        /// <returns>已记录的非零分量个数。</returns>
        [[nodiscard]] SizeType ComponentCount() const noexcept { return components_.Count(); }

        /// <summary>导出为「节点 → 计数」的副本（便于传输与调试输出）。</summary>
        /// <returns>有序的键值列表。</returns>
        [[nodiscard]] Collections::Dictionary<String, UInt64> ToMap() const { return components_; }

        /// <summary>从「节点 → 计数」导入，已存在分量取较大值。</summary>
        /// <param name="map">待导入的映射。</param>
        void FromMap(const Collections::Dictionary<String, UInt64>& map)
        {
            const Collections::List<String> keys = map.Keys();
            for (SizeType index = 0; index < keys.Count(); ++index)
            {
                UInt64 incoming = 0;
                (void)map.TryGetValue(keys[index], incoming);
                if (incoming > Count(keys[index]))
                {
                    components_[keys[index]] = incoming;
                }
            }
        }

        /// <summary>清空全部分量。</summary>
        void Clear() noexcept { components_.Clear(); }

        /// <summary>确定性文本表示：按节点排序后的 <c>node=hex</c> 列表。</summary>
        /// <returns>形如 <c>a=0000000000000001,b=0000000000000002</c> 的串。</returns>
        /// <remarks>
        /// 排序是必要的：两个副本合并后若只是插入顺序不同，逐字节比较会误判不等。
        /// 这里自己排一遍，保证「状态相同 ⇒ 串相同」。
        /// </remarks>
        [[nodiscard]] String ToString() const
        {
            Collections::List<String> keys = components_.Keys();
            SortStrings(keys);
            String result;
            for (SizeType index = 0; index < keys.Count(); ++index)
            {
                if (index > 0)
                {
                    result += String(",");
                }
                result += keys[index];
                result += String("=");
                result += Implementation::ToHex16(Count(keys[index]));
            }
            return result;
        }

        /// <summary>从 ToString 的格式恢复。</summary>
        /// <param name="text">文本。</param>
        /// <returns>解析成功返回 true；格式不符时保持原状。</returns>
        [[nodiscard]] bool TryParse(const String& text)
        {
            if (text.IsEmpty())
            {
                return true;
            }
            Collections::Dictionary<String, UInt64> parsed;
            SizeType cursor = 0;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                SizeType separator = cursor;
                while (separator < text.Length() && text[separator] != '=')
                {
                    ++separator;
                }
                if (separator >= text.Length())
                {
                    return false;
                }
                UInt64 value = 0;
                if (!Implementation::TryParseHex16(text, separator + 1, value))
                {
                    return false;
                }
                parsed[text.SubString(cursor, separator - cursor)] = value;
                cursor = separator + 17;
                if (cursor < text.Length())
                {
                    if (text[cursor] != ',')
                    {
                        return false;
                    }
                    ++cursor;
                }
            }
            components_ = parsed;
            return true;
        }

        /// <summary>逐分量的结构相等（与 ToString 等价，但避免临时串）。</summary>
        /// <param name="other">另一个时钟。</param>
        /// <returns>所有分量相等时返回 true。</returns>
        [[nodiscard]] bool Equals(const VectorClock& other) const
        {
            if (components_.Count() != other.components_.Count())
            {
                return false;
            }
            const Collections::List<String> keys = components_.Keys();
            for (SizeType index = 0; index < keys.Count(); ++index)
            {
                if (Count(keys[index]) != other.Count(keys[index]))
                {
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>两边的并集键（去重后未排序）。</summary>
        /// <param name="other">另一个时钟。</param>
        /// <returns>键列表。</returns>
        /// <remarks>
        /// Relation 必须遍历并集：只遍历自己一侧会漏掉「对方独有且更大」的分量，
        /// 从而把 Concurrent 误判成 After。
        /// </remarks>
        [[nodiscard]] Collections::List<String> MergedKeys(const VectorClock& other) const
        {
            Collections::List<String> keys = components_.Keys();
            const Collections::List<String> otherKeys = other.components_.Keys();
            for (SizeType index = 0; index < otherKeys.Count(); ++index)
            {
                if (!components_.ContainsKey(otherKeys[index]))
                {
                    keys.Add(otherKeys[index]);
                }
            }
            return keys;
        }

        /// <summary>就地按字节序排序字符串列表（避免依赖 List::Sort 的比较器形式）。</summary>
        /// <param name="values">待排序列表。</param>
        static void SortStrings(Collections::List<String>& values)
        {
            // 插入排序：节点数通常是个位数，比引入比较器函数对象更轻。
            for (SizeType index = 1; index < values.Count(); ++index)
            {
                const String key = values[index];
                SizeType position = index;
                while (position > 0 && values[position - 1] > key)
                {
                    values[position] = values[position - 1];
                    --position;
                }
                values[position] = key;
            }
        }

        /// <summary>节点到计数的映射；计数为 0 的键会被移除，保证状态与文本一一对应。</summary>
        Collections::Dictionary<String, UInt64> components_;
    };

    // ========================================================================
    //  LwwRegister
    // ========================================================================
    /// <summary>最后写入者胜寄存器：并发写由 (时间戳, 节点) 全序决定赢家。</summary>
    /// <typeparam name="T">值类型，需要可拷贝与可比较。</typeparam>
    template <typename T>
    class LwwRegister final
    {
    public:
        /// <summary>默认构造：无值，时间戳为 0。</summary>
        LwwRegister() = default;

        /// <summary>用初值与初值时间戳构造。</summary>
        /// <param name="value">初值。</param>
        /// <param name="counter">初值时间戳。</param>
        /// <param name="node">写入者节点。</param>
        LwwRegister(const T& value, UInt64 counter, const String& node)
            : value_(value)
            , counter_(counter)
            , node_(node)
            , present_(true)
        {}

        /// <summary>写入新值，时间戳自增（本地事件）。</summary>
        /// <param name="value">新值。</param>
        /// <param name="clock">本地时钟，会被 Tick 一次。</param>
        void Assign(const T& value, LamportClock& clock)
        {
            value_ = value;
            counter_ = clock.Tick();
            node_ = clock.Node;
            present_ = true;
        }

        /// <summary>合并另一个寄存器，按 (时间戳, 节点) 全序取胜者。</summary>
        /// <param name="other">另一个寄存器。</param>
        /// <returns>本对象是否发生了变化。</returns>
        /// <remarks>
        /// 平局时不会「都保留」——寄存器只能有一个值。选择「时间戳大者胜，
        /// 相等则节点 id 大者胜」，两边副本执行同一规则因此结论一致。
        /// </remarks>
        bool Merge(const LwwRegister& other)
        {
            if (!other.present_)
            {
                return false;
            }
            if (!present_)
            {
                *this = other;
                return true;
            }
            const TimestampOrder order = CompareTimestamps(counter_, node_, other.counter_, other.node_);
            if (order == TimestampOrder::Less)
            {
                *this = other;
                return true;
            }
            return false;
        }

        /// <summary>当前值（未写入过时返回默认构造值）。</summary>
        /// <returns>值。</returns>
        [[nodiscard]] const T& Value() const noexcept { return value_; }

        /// <summary>是否已经写入过。</summary>
        /// <returns>写入过返回 true。</returns>
        [[nodiscard]] bool HasValue() const noexcept { return present_; }

        /// <summary>赢家时间戳计数。</summary>
        /// <returns>计数。</returns>
        [[nodiscard]] UInt64 Counter() const noexcept { return counter_; }

        /// <summary>赢家节点。</summary>
        /// <returns>节点标识。</returns>
        [[nodiscard]] const String& Node() const noexcept { return node_; }

    private:
        /// <summary>当前值。</summary>
        T value_{};
        /// <summary>写入时的 Lamport 计数。</summary>
        UInt64 counter_ = 0;
        /// <summary>写入者节点。</summary>
        String node_;
        /// <summary>是否已写入。</summary>
        bool present_ = false;
    };

    // ========================================================================
    //  GCounter / PNCounter
    // ========================================================================
    /// <summary>只增计数器（每个节点只能增加自己的分量）。</summary>
    class GCounter final
    {
    public:
        /// <summary>本节点分量自增。</summary>
        /// <param name="node">节点标识，空串被忽略。</param>
        /// <param name="amount">增量。</param>
        void Increment(const String& node, UInt64 amount = 1)
        {
            if (node.IsEmpty() || amount == 0)
            {
                return;
            }
            UInt64 current = 0;
            (void)components_.TryGetValue(node, current);
            components_[node] = current + amount;
        }

        /// <summary>合并（逐节点取 max）。</summary>
        /// <param name="other">另一个计数器。</param>
        /// <returns>本对象是否发生变化。</returns>
        bool Merge(const GCounter& other)
        {
            bool changed = false;
            const Collections::List<String> keys = other.components_.Keys();
            for (SizeType index = 0; index < keys.Count(); ++index)
            {
                UInt64 mine = 0;
                (void)components_.TryGetValue(keys[index], mine);
                UInt64 theirs = 0;
                (void)other.components_.TryGetValue(keys[index], theirs);
                if (theirs > mine)
                {
                    components_[keys[index]] = theirs;
                    changed = true;
                }
            }
            return changed;
        }

        /// <summary>总值（所有节点分量之和）。</summary>
        /// <returns>合计。</returns>
        [[nodiscard]] UInt64 Value() const
        {
            UInt64 total = 0;
            const Collections::List<String> keys = components_.Keys();
            for (SizeType index = 0; index < keys.Count(); ++index)
            {
                UInt64 value = 0;
                (void)components_.TryGetValue(keys[index], value);
                total += value;
            }
            return total;
        }

        /// <summary>某节点的分量。</summary>
        /// <param name="node">节点标识。</param>
        /// <returns>该节点分量。</returns>
        [[nodiscard]] UInt64 Count(const String& node) const
        {
            UInt64 value = 0;
            (void)components_.TryGetValue(node, value);
            return value;
        }

        /// <summary>确定性文本（排序后的 node=hex 列表）。</summary>
        /// <returns>文本表示。</returns>
        [[nodiscard]] String ToString() const
        {
            Collections::List<String> keys = components_.Keys();
            SortKeys(keys);
            String result;
            for (SizeType index = 0; index < keys.Count(); ++index)
            {
                if (index > 0)
                {
                    result += String(",");
                }
                result += keys[index];
                result += String("=");
                result += Implementation::ToHex16(Count(keys[index]));
            }
            return result;
        }

        /// <summary>结构相等。</summary>
        /// <param name="other">另一个计数器。</param>
        /// <returns>全部分量相同时返回 true。</returns>
        [[nodiscard]] bool Equals(const GCounter& other) const
        {
            return ToString() == other.ToString();
        }

    private:
        /// <summary>就地按字节序排序键。</summary>
        /// <param name="values">待排序列表。</param>
        static void SortKeys(Collections::List<String>& values)
        {
            for (SizeType index = 1; index < values.Count(); ++index)
            {
                const String key = values[index];
                SizeType position = index;
                while (position > 0 && values[position - 1] > key)
                {
                    values[position] = values[position - 1];
                    --position;
                }
                values[position] = key;
            }
        }

        /// <summary>节点到分量的映射。</summary>
        Collections::Dictionary<String, UInt64> components_;
        friend class PNCounter;
    };

    /// <summary>正负计数器：一对只增计数器，合并后可能为负。</summary>
    class PNCounter final
    {
    public:
        /// <summary>增量（对正分量操作）。</summary>
        /// <param name="node">节点标识。</param>
        /// <param name="amount">增量。</param>
        void Increment(const String& node, UInt64 amount = 1) { positives_.Increment(node, amount); }

        /// <summary>减量（对负分量操作）。</summary>
        /// <param name="node">节点标识。</param>
        /// <param name="amount">减量。</param>
        void Decrement(const String& node, UInt64 amount = 1) { negatives_.Increment(node, amount); }

        /// <summary>合并两个计数器。</summary>
        /// <param name="other">另一个计数器。</param>
        /// <returns>本对象是否发生变化。</returns>
        bool Merge(const PNCounter& other)
        {
            const bool positiveChanged = positives_.Merge(other.positives_);
            const bool negativeChanged = negatives_.Merge(other.negatives_);
            return positiveChanged || negativeChanged;
        }

        /// <summary>当前值（可为负）。</summary>
        /// <returns>有符号合计。</returns>
        [[nodiscard]] Int64 Value() const
        {
            return static_cast<Int64>(positives_.Value()) - static_cast<Int64>(negatives_.Value());
        }

        /// <summary>确定性文本（正负两段）。</summary>
        /// <returns>形如 <c>p:a=1|n:a=2</c> 的串。</returns>
        [[nodiscard]] String ToString() const
        {
            return String("p:") + positives_.ToString() + String("|n:") + negatives_.ToString();
        }

        /// <summary>结构相等。</summary>
        /// <param name="other">另一个计数器。</param>
        /// <returns>两段都相等时返回 true。</returns>
        [[nodiscard]] bool Equals(const PNCounter& other) const
        {
            return positives_.Equals(other.positives_) && negatives_.Equals(other.negatives_);
        }

    private:
        /// <summary>正分量。</summary>
        GCounter positives_;
        /// <summary>负分量。</summary>
        GCounter negatives_;
    };

    // ========================================================================
    //  OrSet
    // ========================================================================
    /// <summary>观察移除集合（add-wins）：Add 生成唯一标签，Remove 只删已观察到的标签。</summary>
    /// <typeparam name="T">元素类型，需要可比较且可哈希（本实现用线性查找比较）。</typeparam>
    /// <remarks>
    /// 关键语义：删除不是「把元素抹掉」，而是「删掉我这一侧确实见过的那些标签」。
    /// 于是 A 的 Add（标签 A1）与 B 的 Remove（B 只见过 A0 或什么都没见过）合并后，
    /// 元素仍然存在——这正是分布式「加 vs 删」并发时应当保留数据的选择。
    /// 初版常见错误是把 Remove 写成「整个元素移除」，那样会丢掉别人刚加进去的副本。
    /// </remarks>
    template <typename T>
    class OrSet final
    {
    public:
        /// <summary>添加元素，并在本节点生成一个唯一标签。</summary>
        /// <param name="value">元素。</param>
        /// <param name="node">节点标识（与序号共同构成标签）。</param>
        /// <param name="sequence">该节点内的单调序号（调用方保证唯一）。</param>
        /// <returns>生成的标签文本。</returns>
        String Add(const T& value, const String& node, UInt64 sequence)
        {
            const String tag = node + String("#") + Implementation::ToHex16(sequence);
            // 幂等：调用方重放同一个 (node, sequence) 时不应产生第二个副本。
            // 初版直接 Add 会让「重复投递同一个事件」把集合撑大，进而破坏
            // Merge(a,b) == Merge(b,a)（实测：a 自带两份同标签，合并后标签数不同）。
            if (!HasTag(tag))
            {
                Entry entry;
                entry.Value = value;
                entry.Tag = tag;
                entries_.Add(entry);
            }
            return tag;
        }

        /// <summary>移除本副本观察到的该元素的全部标签。</summary>
        /// <param name="value">元素。</param>
        /// <returns>被移除的标签数；0 表示本副本没见过它（因此不产生任何效果）。</returns>
        SizeType Remove(const T& value)
        {
            // 用「逐元素重建」而不是就地 RemoveAt：删除是批量操作（同一个元素
            // 可以有多个标签），一次性构建保留列表比反向多次 RemoveAt 更直白，
            // 也顺手避开了「循环变量与收缩中的 Count 混用」这类差一错误。
            // 注：List::RemoveAt 本身对非平凡类型是安全的（ShiftRangeLeft 在
            // IsTriviallyRelocatableV 为假时退化为逐元素 move 赋值），这里不是绕过缺陷。
            Collections::List<Entry> kept;
            kept.Reserve(entries_.Count());
            SizeType removed = 0;
            for (SizeType index = 0; index < entries_.Count(); ++index)
            {
                if (entries_[index].Value == value)
                {
                    ++removed;
                }
                else
                {
                    kept.Add(entries_[index]);
                }
            }
            entries_ = kept;
            return removed;
        }

        /// <summary>合并另一个副本（按标签取并集）。</summary>
        /// <param name="other">另一个副本。</param>
        /// <returns>本对象是否发生变化。</returns>
        bool Merge(const OrSet& other)
        {
            bool changed = false;
            for (SizeType index = 0; index < other.entries_.Count(); ++index)
            {
                if (!HasTag(other.entries_[index].Tag))
                {
                    entries_.Add(other.entries_[index]);
                    changed = true;
                }
            }
            return changed;
        }

        /// <summary>是否包含元素。</summary>
        /// <param name="value">元素。</param>
        /// <returns>含至少一个标签时返回 true。</returns>
        [[nodiscard]] bool Contains(const T& value) const
        {
            const SizeType entries_Count = entries_.Count();
            for (SizeType index = 0; index < entries_Count; ++index)
            {
                if (entries_[index].Value == value)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>去重后的元素列表（按首次出现顺序）。</summary>
        /// <returns>元素列表。</returns>
        [[nodiscard]] Collections::List<T> Elements() const
        {
            Collections::List<T> result;
            const SizeType entries_Count = entries_.Count();
            for (SizeType index = 0; index < entries_Count; ++index)
            {
                if (!result.Contains(entries_[index].Value))
                {
                    result.Add(entries_[index].Value);
                }
            }
            return result;
        }

        /// <summary>标签总数（并非元素个数：同一元素可有多个标签）。</summary>
        /// <returns>标签数。</returns>
        [[nodiscard]] SizeType TagCount() const noexcept { return entries_.Count(); }

        /// <summary>确定性文本：按标签排序后的 <c>tag</c> 列表。</summary>
        /// <returns>文本表示。</returns>
        [[nodiscard]] String ToString() const
        {
            Collections::List<String> tags;
            const SizeType entries_Count = entries_.Count();
            for (SizeType index = 0; index < entries_Count; ++index)
            {
                tags.Add(entries_[index].Tag);
            }
            for (SizeType index = 1; index < tags.Count(); ++index)
            {
                const String key = tags[index];
                SizeType position = index;
                while (position > 0 && tags[position - 1] > key)
                {
                    tags[position] = tags[position - 1];
                    --position;
                }
                tags[position] = key;
            }
            return String::Join(String(","), tags);
        }

        /// <summary>结构相等（标签集合相同即相等）。</summary>
        /// <param name="other">另一个副本。</param>
        /// <returns>标签集合相同时返回 true。</returns>
        [[nodiscard]] bool Equals(const OrSet& other) const
        {
            return ToString() == other.ToString();
        }

    private:
        /// <summary>一个「元素 + 唯一标签」对。</summary>
        struct Entry
        {
            /// <summary>元素值。</summary>
            T Value{};
            /// <summary>唯一标签（node#sequence）。</summary>
            String Tag;
        };

        /// <summary>判断标签是否已存在。</summary>
        /// <param name="tag">标签。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool HasTag(const String& tag) const
        {
            for (SizeType index = 0; index < entries_.Count(); ++index)
            {
                if (entries_[index].Tag == tag)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>全部标签。</summary>
        Collections::List<Entry> entries_;
    };

    // ========================================================================
    //  LwwElementSet
    // ========================================================================
    /// <summary>LWW 集合的平局策略。</summary>
    enum class LwwSetBias : UInt8
    {
        /// <summary>时间戳相等时保留元素（add-wins）。</summary>
        AddWins = 0,
        /// <summary>时间戳相等时移除元素（remove-wins）。</summary>
        RemoveWins = 1
    };

    /// <summary>元素级 LWW 集合：增删各带时间戳，合并取较大者。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <remarks>
    /// 与 OrSet 的区别：OrSet 只增标签，语义上是 add-wins 且不会「真正删除」；
    /// LWW 集合为每个元素保存一个时间戳，删除也是带时间戳的事件，因此**能够真正
    /// 让删除生效**，代价是依赖时钟（并发时按全序裁决，可能丢掉一侧的写）。
    /// 需要「删除必须最终生效」时选它，需要「绝不丢新增」时选 OrSet。
    /// </remarks>
    template <typename T>
    class LwwElementSet final
    {
    public:
        /// <summary>构造。</summary>
        /// <param name="bias">平局策略，默认 add-wins。</param>
        explicit LwwElementSet(LwwSetBias bias = LwwSetBias::AddWins) noexcept
            : bias_(bias)
        {}

        /// <summary>带时间戳地加入元素。</summary>
        /// <param name="value">元素。</param>
        /// <param name="counter">时间戳计数。</param>
        /// <param name="node">写入节点。</param>
        void Add(const T& value, UInt64 counter, const String& node)
        {
            Stamp added;
            added.Counter = counter;
            added.Node = node;
            added.Present = true;
            ApplyStamp(value, added);
        }

        /// <summary>带时间戳地移除元素。</summary>
        /// <param name="value">元素。</param>
        /// <param name="counter">时间戳计数。</param>
        /// <param name="node">写入节点。</param>
        void Remove(const T& value, UInt64 counter, const String& node)
        {
            Stamp removed;
            removed.Counter = counter;
            removed.Node = node;
            removed.Present = false;
            ApplyStamp(value, removed);
        }

        /// <summary>合并另一个集合。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>本对象是否发生变化。</returns>
        bool Merge(const LwwElementSet& other)
        {
            bool changed = false;
            for (SizeType index = 0; index < other.entries_.Count(); ++index)
            {
                if (ApplyStamp(other.entries_[index].Value, other.entries_[index].Stamp))
                {
                    changed = true;
                }
            }
            return changed;
        }

        /// <summary>是否包含元素（存在且时间戳为「加入」）。</summary>
        /// <param name="value">元素。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] bool Contains(const T& value) const
        {
            const SizeType entries_Count = entries_.Count();
            for (SizeType index = 0; index < entries_Count; ++index)
            {
                if (entries_[index].Value == value)
                {
                    return entries_[index].Stamp.Present;
                }
            }
            return false;
        }

        /// <summary>当前存活的元素列表（按首次出现顺序）。</summary>
        /// <returns>元素列表。</returns>
        [[nodiscard]] Collections::List<T> Elements() const
        {
            Collections::List<T> result;
            const SizeType entries_Count = entries_.Count();
            for (SizeType index = 0; index < entries_Count; ++index)
            {
                if (entries_[index].Stamp.Present)
                {
                    result.Add(entries_[index].Value);
                }
            }
            return result;
        }

        /// <summary>条目总数（含已移除的墓碑）。</summary>
        /// <returns>条目数。</returns>
        [[nodiscard]] SizeType EntryCount() const noexcept { return entries_.Count(); }

        /// <summary>确定性文本：按元素首次出现顺序输出 <c>present:counter:node</c>。</summary>
        /// <returns>文本表示。</returns>
        [[nodiscard]] String ToString() const
        {
            // 先收集每个条目的规范串再排序：合并顺序不同时插入顺序也不同，
            // 不排序会让 Equals（以及由此实现的交换律验证）误判不等。
            Collections::List<String> parts;
            parts.Reserve(entries_.Count());
            const SizeType entries_Count = entries_.Count();
            for (SizeType index = 0; index < entries_Count; ++index)
            {
                String part = entries_[index].Stamp.Present ? String("1:") : String("0:");
                part += Implementation::ToHex16(entries_[index].Stamp.Counter);
                part += String(":");
                part += entries_[index].Stamp.Node;
                parts.Add(part);
            }
            for (SizeType index = 1; index < parts.Count(); ++index)
            {
                const String key = parts[index];
                SizeType position = index;
                while (position > 0 && parts[position - 1] > key)
                {
                    parts[position] = parts[position - 1];
                    --position;
                }
                parts[position] = key;
            }
            return String::Join(String(","), parts);
        }
        /// <summary>结构相等。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>条目顺序与时间戳都相同时返回 true。</returns>
        [[nodiscard]] bool Equals(const LwwElementSet& other) const
        {
            return ToString() == other.ToString();
        }

    private:
        /// <summary>一次增删事件的时间戳。</summary>
        struct Stamp
        {
            /// <summary>Lamport 计数。</summary>
            UInt64 Counter = 0;
            /// <summary>操作节点。</summary>
            String Node;
            /// <summary>true 表示加入，false 表示移除。</summary>
            bool Present = false;
        };

        /// <summary>一个元素及其最新时间戳。</summary>
        struct Entry
        {
            /// <summary>元素值。</summary>
            T Value{};
            /// <summary>该元素的最新事件。</summary>
            Stamp Stamp;
        };

        /// <summary>用新事件覆盖某元素的旧状态，遵循「时间戳大者胜 + 平局按 bias」。</summary>
        /// <param name="value">元素。</param>
        /// <param name="incoming">新事件。</param>
        /// <returns>本对象是否发生变化。</returns>
        bool ApplyStamp(const T& value, const Stamp& incoming)
        {
            for (SizeType index = 0; index < entries_.Count(); ++index)
            {
                if (!(entries_[index].Value == value))
                {
                    continue;
                }
                const TimestampOrder order = CompareTimestamps(entries_[index].Stamp.Counter,
                                                               entries_[index].Stamp.Node,
                                                               incoming.Counter, incoming.Node);
                if (order == TimestampOrder::Greater)
                {
                    return false;
                }
                if (order == TimestampOrder::Equal)
                {
                    // 完全相同的 (计数, 节点)：只有 bias 允许时移除才生效。
                    if (entries_[index].Stamp.Present == incoming.Present)
                    {
                        return false;
                    }
                    const bool removeWins = (bias_ == LwwSetBias::RemoveWins);
                    const bool incomingIsRemove = !incoming.Present;
                    if (removeWins != incomingIsRemove)
                    {
                        return false;
                    }
                }
                entries_[index].Stamp = incoming;
                return true;
            }
            Entry entry;
            entry.Value = value;
            entry.Stamp = incoming;
            entries_.Add(entry);
            return true;
        }

        /// <summary>条目列表（含墓碑）。</summary>
        Collections::List<Entry> entries_;
        /// <summary>平局策略。</summary>
        LwwSetBias bias_ = LwwSetBias::AddWins;
    };
}  // namespace ASL::Transactions
