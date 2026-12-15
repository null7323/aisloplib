#pragma once

// ============================================================================
//  ASL/Caching/LruTtlCache.h
//  带存活期（TTL）的 LRU 缓存
//
//  与 MemoryCache / TieredCache 的分工
//  --------------------------------------------------------------------------
//    MemoryCache  —— 功能全（策略、变更令牌、回调），对象多、开销大，适合"少而重"
//    TieredCache  —— L1 + L2 两级编排，负责回填 / 写穿透 / 标签失效
//    LruTtlCache  —— 只有一个固定容量 + 每条目的绝对过期时间，结构最薄；
//                    适合"多而小"的映射（解析结果、句柄映射、热路径上的小查询）
//
//  结构
//  --------------------------------------------------------------------------
//    std::list<Entry>          维护 LRU 顺序：头部最新、尾部最旧
//    std::unordered_map<
//        StringView,
//        list::iterator,
//        transparent Hash/Equal> 键 -> 链表节点，O(1) 定位
//
//  为什么索引键是 StringView
//  --------------------------------------------------------------------------
//    索引视图指向**链表节点内**那份 ASL::String 的字符缓冲。std::list 的节点
//    地址在 splice / erase 之外永远不变，所以：
//      * TryGet / Contains / Remove 直接接收 ASL::String、StringView、
//        std::string_view 等同字符类型键，透明查找不构造临时字符串；
//      * 键只存一份，插入时才从 StringView 复制进拥有内存的 ASL::String。
//    哈希复用 ASL::Hash<BasicString> 的 StringView 重载和 CharTraits 比较语义。
//    这也是本类不用 Projects 的 Collections::Dictionary 的原因：它按值持有键，
//    而本缓存需要稳定节点地址以支持 LRU splice。
//
//  为什么不用项目容器 List
//  --------------------------------------------------------------------------
//    这里需要 splice（把节点原地搬到头部，不复制 value、不使迭代器失效）。
//    Collections::List 没有暴露 splice 语义，用 std::list 更直接。
//
//  键类型说明
//  --------------------------------------------------------------------------
//    项目为 ASL::String 提供的是 ASL::Hash 特化（供 Dictionary / HashSet 使用），
//    并没有 std::hash<ASL::String>，所以本类用 std::string / std::string_view
//    承载键，边界转换成本只出现在 Put 上。
//
//  过期语义
//  --------------------------------------------------------------------------
//    expiresAtMs != 0 && nowMs >= expiresAtMs  =>  过期
//    expiresAtMs == 0 表示永不过期（Put 时用 defaultTtlMs 计算）
//    nowMs 由调用方传入，本类不读时钟——测试可完全确定，也避免每条目一次取时。
//    过期条目在读取路径上**只当作未命中，不主动删除**（删除会让读操作变成写
//    操作）；需要回收时显式调 PurgeExpired。
//
//  线程安全
//  --------------------------------------------------------------------------
//    不提供任何同步（与 ASL 其它容器一致）。跨线程使用请在外层加锁。
//
//  异常
//  --------------------------------------------------------------------------
//    除内存分配（std::bad_alloc）外不抛异常。TValue 需可拷贝。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cstddef>
#include <iterator>
#include <list>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace ASL::Caching
{
    /// <summary>
    /// 定容量的 LRU + TTL 缓存。所有时间参数都是毫秒为单位的绝对时刻
    /// （通常取自 steady_clock），由调用方统一提供。
    /// </summary>
    /// <typeparam name="TValue">值类型，需可拷贝。</typeparam>
    template <typename TValue>
    class LruTtlCache final
    {
    public:
        /// <summary>值类型别名。</summary>
        using ValueType = TValue;

    private:
        /// <summary>链表节点：键、值与绝对过期时刻。</summary>
        struct Entry
        {
            /// <summary>拥有的键（索引中的 string_view 指向这里）。</summary>
            std::string key;
            /// <summary>缓存的值。</summary>
            TValue value;
            /// <summary>绝对过期时刻（毫秒）；0 表示永不过期。</summary>
            Int64 expiresAtMs;
        };

        /// <summary>LRU 链表的类型。</summary>
        using EntryList = std::list<Entry>;
        /// <summary>链表迭代器的类型（索引里存的就是它）。</summary>
        using EntryIterator = typename EntryList::iterator;
        /// <summary>键索引的类型（键视图指向链表节点内的字符串）。</summary>
        using LookupMap = std::unordered_map<std::string_view, EntryIterator>;

        /// <summary>按 LRU 排列的条目；头部为最近使用。</summary>
        EntryList entries;
        /// <summary>键到链表节点的索引。</summary>
        LookupMap index;
        /// <summary>最大条目数（构造后不再改变）。</summary>
        SizeType capacity;
        /// <summary>默认存活期（毫秒）；&lt;= 0 表示不过期。</summary>
        Int64 defaultTtlMs;

        /// <summary>把调用方的键转成索引可比较的视图（不复制）。</summary>
        /// <param name="key">调用方提供的键。</param>
        /// <returns>指向调用方缓冲的视图。</returns>
        [[nodiscard]] static std::string_view MakeView(StringView key) noexcept
        {
            return key.ToStdView();
        }

        /// <summary>过期判定：绝对时刻非 0 且已到点。</summary>
        /// <param name="entry">待判定的条目。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>已过期返回 true。</returns>
        [[nodiscard]] static bool IsExpired(const Entry& entry, Int64 nowMs) noexcept
        {
            return entry.expiresAtMs != 0 && nowMs >= entry.expiresAtMs;
        }

        /// <summary>算出条目最终的绝对过期时刻：显式值优先，否则按默认 TTL 折算。</summary>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <param name="expiresAtMs">显式绝对时刻；0 表示按默认 TTL 计算。</param>
        /// <returns>绝对过期时刻；0 表示永不过期。</returns>
        [[nodiscard]] Int64 ResolveExpiry(Int64 nowMs, Int64 expiresAtMs) const noexcept
        {
            if (expiresAtMs != 0)
            {
                return expiresAtMs;
            }
            if (defaultTtlMs <= 0)
            {
                return 0;
            }

            // 饱和加法：nowMs + defaultTtlMs 溢出是 UB，这里封顶到 Int64 最大值
            const Int64 maxValue = NumericLimits::MaxValue<Int64>();
            if (nowMs > maxValue - defaultTtlMs)
            {
                return maxValue;
            }
            return nowMs + defaultTtlMs;
        }

    public:
        /// <summary>构造缓存。</summary>
        /// <param name="capacity">
        /// 最大条目数；0 表示不缓存（Put 全部丢弃、读永远未命中）。
        /// </param>
        /// <param name="defaultTtlMs">默认存活期（毫秒）；&lt;= 0 表示不过期。</param>
        explicit LruTtlCache(SizeType capacity, Int64 defaultTtlMs = 0)
            : capacity(capacity)
            , defaultTtlMs(defaultTtlMs)
        {
        }

        /// <summary>拷贝构造（禁止）：索引视图指向链表节点，拷贝会产生悬垂视图。</summary>
        LruTtlCache(const LruTtlCache&) = delete;
        /// <summary>拷贝赋值（禁止）。</summary>
        LruTtlCache& operator=(const LruTtlCache&) = delete;

        /// <summary>移动构造（节点地址不变，索引视图仍然有效）。</summary>
        LruTtlCache(LruTtlCache&&) noexcept = default;
        /// <summary>移动赋值（节点地址不变，索引视图仍然有效）。</summary>
        LruTtlCache& operator=(LruTtlCache&&) noexcept = default;

        /// <summary>
        /// 写入或更新条目。已存在则更新值与过期时刻并移到 LRU 头部；
        /// 否则插入到头部，超出容量时淘汰尾部（淘汰是静默的）。
        /// </summary>
        /// <param name="key">键（内部会复制一份持有）。</param>
        /// <param name="value">值（拷贝）。</param>
        /// <param name="nowMs">当前时刻（毫秒），用于按默认 TTL 折算过期时刻。</param>
        /// <param name="expiresAtMs">绝对过期时刻（毫秒）；0 表示用默认 TTL。</param>
        void Put(StringView key, const TValue& value, Int64 nowMs, Int64 expiresAtMs = 0)
        {
            if (capacity == 0)
            {
                return;
            }

            const Int64 expiry = ResolveExpiry(nowMs, expiresAtMs);
            const std::string_view view = MakeView(key);

            const auto found = index.find(view);
            if (found != index.end())
            {
                EntryIterator node = found->second;
                node->value = value;
                node->expiresAtMs = expiry;
                entries.splice(entries.begin(), entries, node);
                return;
            }

            entries.push_front(Entry{std::string(view), value, expiry});
            // 视图指向刚插入节点的 key 缓冲；此后该节点只被 splice，地址不变
            index.emplace(std::string_view(entries.front().key), entries.begin());

            if (entries.size() > capacity)
            {
                const auto last = std::prev(entries.end());
                index.erase(std::string_view(last->key));
                entries.pop_back();
            }
        }

        /// <summary>
        /// 读取命中值，并把该条目移到 LRU 头部。
        /// 过期条目按未命中处理，但**不会**被删除（Count 不变）。
        /// </summary>
        /// <param name="key">键。</param>
        /// <param name="out">命中时写入值的引用；未命中时保持原样。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>命中且未过期返回 true。</returns>
        [[nodiscard]] bool TryGet(StringView key, TValue& out, Int64 nowMs)
        {
            const auto found = index.find(MakeView(key));
            if (found == index.end())
            {
                return false;
            }

            EntryIterator node = found->second;
            if (IsExpired(*node, nowMs))
            {
                return false;
            }

            out = node->value;
            entries.splice(entries.begin(), entries, node);
            return true;
        }

        /// <summary>
        /// 判断键是否存在且未过期。
        /// 与 TryGet 的区别：**不刷新** LRU 位置（只问在不在，不算使用），
        /// 因此可以被 const 对象调用，也不会把冷条目"保活"。
        /// </summary>
        /// <param name="key">键。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>存在且未过期返回 true。</returns>
        [[nodiscard]] bool Contains(StringView key, Int64 nowMs) const
        {
            const auto found = index.find(MakeView(key));
            if (found == index.end())
            {
                return false;
            }
            return !IsExpired(*(found->second), nowMs);
        }

        /// <summary>
        /// 删除条目。已过期的条目按"不存在"处理：返回 false 且不删除
        /// （与 TryGet 的过期语义保持一致，回收交给 PurgeExpired）。
        /// </summary>
        /// <param name="key">键。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>确实删除了一条未过期条目返回 true。</returns>
        [[nodiscard]] bool Remove(StringView key, Int64 nowMs)
        {
            const auto found = index.find(MakeView(key));
            if (found == index.end())
            {
                return false;
            }

            EntryIterator node = found->second;
            if (IsExpired(*node, nowMs))
            {
                return false;
            }

            index.erase(found);
            entries.erase(node);
            return true;
        }

        /// <summary>遍历全部条目，删除已过期的，返回删除数量。</summary>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>被清除的条目数。</returns>
        SizeType PurgeExpired(Int64 nowMs)
        {
            SizeType removed = 0;
            for (auto it = entries.begin(); it != entries.end();)
            {
                if (IsExpired(*it, nowMs))
                {
                    index.erase(std::string_view(it->key));
                    it = entries.erase(it);
                    ++removed;
                }
                else
                {
                    ++it;
                }
            }
            return removed;
        }

        /// <summary>当前条目数（包含尚未清理的过期条目）。</summary>
        /// <returns>条目数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries.size();
        }

        /// <summary>容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacity;
        }

        /// <summary>清空全部条目（不改变容量与默认 TTL）。</summary>
        void Clear() noexcept
        {
            index.clear();
            entries.clear();
        }
    };
}  // namespace ASL::Caching
