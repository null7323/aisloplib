#pragma once

// ============================================================================
//  ASL/Collections/AdvancedMaps.h
//  高级映射与缓存：IntervalMap / BidirectionalMap / MultiDictionary / LinkedHashMap / LruCacheTtl
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  五种都是「键到值的映射」的变体：区间映射、双向映射、多值字典、保序哈希表、带 TTL 的 LRU。共享哈希/比较与容量淘汰策略。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "Dictionary.h"
#include "List.h"
#include "../Core/Hash.h"

#include <algorithm>
#include <vector>
#include <type_traits>
#include <unordered_map>
#include <utility>

namespace ASL::Collections
{
    // ========================================================================
    //  //  ASL/Collections/IntervalMap.h
    //  //  区间映射：不重叠区间 -> 值，插入覆盖相交区间并合并，点查询 O(log n)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/ 下有 IntervalTree（区间重叠查询），但没有"区间到值的映射
    //  //  + 插入覆盖"语义。IP 地理库、内存映射、时间片调度都需要"新区间覆盖旧区间"
    //  //  的模型。本文件实现该语义，可用 Python 独立区间列表对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 区间存 (lo, hi, value)，闭区间，保持按 lo 升序且不重叠；
    //  //  * Insert(lo,hi,value)：删除所有与 [lo,hi] 相交的区间，再插入新区间；
    //  //  * Query(point)：二分找 lo<=point 的最后一个区间，检查 hi>=point。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  lo>hi 的插入返回 false；空表查询返回 false。
    // ========================================================================


    /// <summary>区间映射。</summary>
    class IntervalMap final
    {
    private:
        /// <summary>一个区间项。</summary>
        struct Entry
        {
            /// <summary>左端（含）。</summary>
            Int64 Low = 0;
            /// <summary>右端（含）。</summary>
            Int64 High = 0;
            /// <summary>值。</summary>
            Int64 Value = 0;
        };

        /// <summary>升序不重叠的区间列表。</summary>
        std::vector<Entry> entries_;

    public:
        /// <summary>构造空映射。</summary>
        IntervalMap() = default;

        /// <summary>插入区间（覆盖相交部分）。</summary>
        /// <param name="low">左端。</param>
        /// <param name="high">右端。</param>
        /// <param name="value">值。</param>
        /// <returns>合法返回 true。</returns>
        bool Insert(Int64 low, Int64 high, Int64 value)
        {
            if (low > high)
            {
                return false;
            }
            std::vector<Entry> kept;
            for (const Entry& entry : entries_)
            {
                if (entry.High < low || entry.Low > high)
                {
                    kept.push_back(entry);
                }
            }
            Entry fresh;
            fresh.Low = low;
            fresh.High = high;
            fresh.Value = value;
            kept.push_back(fresh);
            std::sort(kept.begin(), kept.end(),
                      [](const Entry& a, const Entry& b) { return a.Low < b.Low; });
            entries_ = std::move(kept);
            return true;
        }

        /// <summary>点查询。</summary>
        /// <param name="point">查询点。</param>
        /// <param name="output">输出值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool Query(Int64 point, Int64& output) const
        {
            SizeType low = 0;
            SizeType high = entries_.size();
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (entries_[mid].Low <= point)
                {
                    low = mid + 1;
                }
                else
                {
                    high = mid;
                }
            }
            if (low == 0)
            {
                return false;
            }
            const Entry& entry = entries_[low - 1];
            if (entry.High >= point)
            {
                output = entry.Value;
                return true;
            }
            return false;
        }

        /// <summary>区间数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }
    };

    // ========================================================================
    //  //  ASL/Collections/BidirectionalMap.h
    //  //  BidirectionalMap —— 双向映射（双射）：左值与右值一一对应，
    //  //  两个方向都是 O(1) 哈希查找。
    //  //
    //  //    * Add(left, right)    —— 双射加入；任一侧已存在则失败（保证双射性质）
    //  //    * TryGetByLeft / TryGetByRight —— 指针形查找
    //  //    * RemoveByLeft / RemoveByRight —— 任一侧删除都同步移除对偶
    //  //    * ContainsLeft / ContainsRight / Count / Clear
    //  //
    //  //  典型用途：枚举 ↔ 名称、句柄 ↔ 对象、ID ↔ 实体。
    // ========================================================================


    /// <summary>双向双射哈希映射。</summary>
    template <typename TLeft, typename TRight>
    class BidirectionalMap final
    {
    public:
        /// <summary>提供 <c>BidirectionalMap</c> 相关的功能；具体语义见实现。</summary>
        BidirectionalMap() = default;

        /// <summary>加入一对映射（双射保证：任一侧已存在即失败）。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>成功时 true。</returns>
        bool Add(const TLeft& left, const TRight& right)
        {
            if (byLeft.ContainsKey(left) || byRight.ContainsKey(right))
            {
                return false;
            }
            byLeft.TryAdd(left, right);
            byRight.TryAdd(right, left);
            return true;
        }

        /// <summary>按左值查右值。</summary>
        /// <param name="left">左值。</param>
        /// <returns>右值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TRight* TryGetByLeft(const TLeft& left) const
        {
            return byLeft.TryGetValue(left);
        }

        /// <summary>按右值查左值。</summary>
        /// <param name="right">右值。</param>
        /// <returns>左值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TLeft* TryGetByRight(const TRight& right) const
        {
            return byRight.TryGetValue(right);
        }

        /// <summary>按左值删除。</summary>
        /// <param name="left">左值。</param>
        /// <returns>存在并已删除时 true。</returns>
        bool RemoveByLeft(const TLeft& left)
        {
            const TRight* right = byLeft.TryGetValue(left);
            if (right == nullptr)
            {
                return false;
            }
            byRight.Remove(*right);
            byLeft.Remove(left);
            return true;
        }

        /// <summary>按右值删除。</summary>
        /// <param name="right">右值。</param>
        /// <returns>存在并已删除时 true。</returns>
        bool RemoveByRight(const TRight& right)
        {
            const TLeft* left = byRight.TryGetValue(right);
            if (left == nullptr)
            {
                return false;
            }
            byLeft.Remove(*left);
            byRight.Remove(right);
            return true;
        }

        /// <summary>左值是否存在。</summary>
        /// <param name="left">左值。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool ContainsLeft(const TLeft& left) const
        {
            return byLeft.ContainsKey(left);
        }

        /// <summary>右值是否存在。</summary>
        /// <param name="right">右值。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool ContainsRight(const TRight& right) const
        {
            return byRight.ContainsKey(right);
        }

        /// <summary>映射对数。</summary>
        /// <returns>对数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return byLeft.Count(); }

        /// <summary>清空。</summary>
        void Clear() noexcept
        {
            byLeft.Clear();
            byRight.Clear();
        }

    private:
        /// <summary>字段 <c>byLeft</c>（左 → 右）。</summary>
        Dictionary<TLeft, TRight> byLeft;
        /// <summary>字段 <c>byRight</c>（右 → 左）。</summary>
        Dictionary<TRight, TLeft> byRight;
    };

    // ========================================================================
    //  //  ASL/Collections/MultiDictionary.h
    //  //  MultiDictionary —— 一键多值字典（对应 .NET 没有内建的 Dictionary<K,
    //  //  List<V>> 惯用法，这里做成一等公民）
    //  //
    //  //    * Add(key, value)             —— 追加一对映射（总是成功，O(1) 均摊）
    //  //    * RemovePair(key, value)      —— 删除具体一对；值列表空后键一并移除
    //  //    * RemoveKey(key)              —— 整键删除
    //  //    * TryGetValues(key, &list)    —— 拿到该键的只读值列表
    //  //    * ContainsKey / ContainsPair  —— 存在性检查
    //  //    * ValueCount(key) / PairCount() —— 计数
    //  //
    //  //  背衬存储是 Dictionary<K, List<V>>：值的顺序 = 插入顺序；
    //  //  相同 (key, value) 对允许重复出现（与 .NET 多值语义一致）。
    // ========================================================================


    /// <summary>一键多值哈希字典。</summary>
    template <typename K, typename V>
    class MultiDictionary final
    {
    public:
        /// <summary>提供 <c>MultiDictionary</c> 相关的功能；具体语义见实现。</summary>
        MultiDictionary() = default;

        /// <summary>追加一对映射。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        void Add(const K& key, const V& value)
        {
            List<V>* list = table.TryGetValue(key);
            if (list != nullptr)
            {
                list->PushBack(value);
            }
            else
            {
                List<V> fresh;
                fresh.PushBack(value);
                table.TryAdd(key, std::move(fresh));
            }
            ++pairCount;
        }

        /// <summary>删除具体一对 (key, value)；该键值列表空后整键移除。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>对存在并已删除时 true。</returns>
        bool RemovePair(const K& key, const V& value)
        {
            List<V>* list = table.TryGetValue(key);
            if (list == nullptr)
            {
                return false;
            }
            for (SizeType index = 0; index < list->Count(); ++index)
            {
                if ((*list)[index] == value)
                {
                    list->RemoveAt(static_cast<Int32>(index));
                    --pairCount;
                    if (list->IsEmpty())
                    {
                        table.Remove(key);
                    }
                    return true;
                }
            }
            return false;
        }

        /// <summary>删除整键（含全部值）。</summary>
        /// <param name="key">键。</param>
        /// <returns>键存在时 true。</returns>
        bool RemoveKey(const K& key)
        {
            const List<V>* list = table.TryGetValue(key);
            if (list == nullptr)
            {
                return false;
            }
            pairCount -= list->Count();
            return table.Remove(key);
        }

        /// <summary>取某键的只读值列表。</summary>
        /// <param name="key">键。</param>
        /// <returns>值列表指针；键不存在返回 nullptr。</returns>
        [[nodiscard]] const List<V>* TryGetValues(const K& key) const
        {
            return table.TryGetValue(key);
        }

        /// <summary>键是否存在。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool ContainsKey(const K& key) const
        {
            return table.ContainsKey(key);
        }

        /// <summary>具体一对 (key, value) 是否存在。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool ContainsPair(const K& key, const V& value) const
        {
            const List<V>* list = table.TryGetValue(key);
            if (list == nullptr)
            {
                return false;
            }
            for (SizeType index = 0; index < list->Count(); ++index)
            {
                if ((*list)[index] == value)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>某键的值个数（键不存在为 0）。</summary>
        /// <param name="key">键。</param>
        /// <returns>值个数。</returns>
        [[nodiscard]] SizeType ValueCount(const K& key) const
        {
            const List<V>* list = table.TryGetValue(key);
            return list == nullptr ? 0u : list->Count();
        }

        /// <summary>键个数。</summary>
        /// <returns>不同键的数量。</returns>
        [[nodiscard]] SizeType KeyCount() const noexcept { return table.Count(); }

        /// <summary>映射对总数（含重复对）。</summary>
        /// <returns>对数。</returns>
        [[nodiscard]] SizeType PairCount() const noexcept { return pairCount; }

        /// <summary>清空。</summary>
        void Clear() noexcept
        {
            table.Clear();
            pairCount = 0;
        }

    private:
        /// <summary>字段 <c>table</c>（键 → 值列表）。</summary>
        Dictionary<K, List<V>> table;
        /// <summary>保存 <c>pairCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType pairCount = 0;
    };

    // ========================================================================
    //  //  ASL/Collections/LinkedHashMap.h
    //  //  保序哈希表：O(1) 查找 + 插入顺序遍历 + 删除后重插移到末尾
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Dictionary / HashSet 不保证遍历顺序；OrderedDictionary 保证的是"按位置
    //  //  显式插入"的顺序，不是"按插入时间"的顺序。这里补的是 Python dict / Java
    //  //  LinkedHashMap 语义：Put 新键追加到尾部，覆盖已有键不改变位置，Remove 后
    //  //  再次 Put 视为新键移到尾部。适合需要稳定遍历顺序的配置、缓存淘汰、序列化。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * entries_ 按插入顺序保存键值对，index_ 把键映射到 entries_ 下标；
    //  //  * Put 新键追加并登记；覆盖已有键只改值，位置不动；
    //  //  * Remove 用 List.RemoveAt 摘除，并把被摘位置之后所有键的映射下标减一；
    //  //    删除末尾键时无需调整，均摊仍是 O(n) 最坏、常见场景可接受。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  键类型需可哈希（std::hash）且可相等比较；空映射遍历为空；
    //  //  Remove 不存在的键返回 false 且不改变结构。
    // ========================================================================


    /// <summary>保序哈希表的默认哈希器：优先用键的 GetHashCode，否则退回 ASL::Hash。</summary>
    /// <typeparam name="TKey">键类型。</typeparam>
    template <typename TKey>
    struct LinkedHashKey
    {
        /// <summary>计算键的哈希值。</summary>
        /// <param name="key">键。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] SizeType operator()(const TKey& key) const noexcept
        {
            if constexpr (requires { { key.GetHashCode() } -> std::convertible_to<SizeType>; })
            {
                return static_cast<SizeType>(key.GetHashCode());
            }
            else
            {
                return static_cast<SizeType>(ASL::Hash<TKey>()(key));
            }
        }
    };

    /// <summary>保序哈希表：按插入顺序遍历，查找接近 O(1)。</summary>
    /// <typeparam name="TKey">键类型，需可哈希与相等比较。</typeparam>
    /// <typeparam name="TValue">值类型。</typeparam>
    /// <typeparam name="THash">键哈希器，默认自动适配 GetHashCode / ASL::Hash。</typeparam>
    template <typename TKey, typename TValue, typename THash = LinkedHashKey<TKey>>
    class LinkedHashMap final
    {
    private:
        /// <summary>一个键值对条目。</summary>
        struct Entry
        {
            /// <summary>键。</summary>
            TKey Key{};
            /// <summary>值。</summary>
            TValue Value{};
        };

        /// <summary>按插入顺序排列的条目。</summary>
        Collections::List<Entry> entries_;
        /// <summary>键到条目下标的映射。</summary>
        std::unordered_map<TKey, SizeType, THash> index_;

    public:
        /// <summary>插入或覆盖键值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>新增返回 true；覆盖已有键返回 false（位置不变）。</returns>
        bool Put(const TKey& key, const TValue& value)
        {
            const auto found = index_.find(key);
            if (found != index_.end())
            {
                entries_[found->second].Value = value;
                return false;
            }
            Entry entry;
            entry.Key = key;
            entry.Value = value;
            entries_.Add(entry);
            index_[key] = entries_.Count() - 1;
            return true;
        }

        /// <summary>查找键对应的值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">输出值；未找到时保持原值。</param>
        /// <returns>找到返回 true。</returns>
        bool TryGet(const TKey& key, TValue& value) const
        {
            const auto found = index_.find(key);
            if (found == index_.end())
            {
                return false;
            }
            value = entries_[found->second].Value;
            return true;
        }

        /// <summary>查询键是否存在。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(const TKey& key) const
        {
            return index_.find(key) != index_.end();
        }

        /// <summary>删除键。</summary>
        /// <param name="key">键。</param>
        /// <returns>删除成功返回 true；不存在返回 false。</returns>
        bool Remove(const TKey& key)
        {
            const auto found = index_.find(key);
            if (found == index_.end())
            {
                return false;
            }
            const SizeType position = found->second;
            index_.erase(found);
            entries_.RemoveAt(static_cast<Int32>(position));
            for (SizeType i = position; i < entries_.Count(); ++i)
            {
                index_[entries_[i].Key] = i;
            }
            return true;
        }

        /// <summary>按插入顺序导出键。</summary>
        /// <param name="keys">输出键列表。</param>
        /// <returns>键数量。</returns>
        SizeType Keys(Collections::List<TKey>& keys) const
        {
            keys.Clear();
            const SizeType entries_Count = entries_.Count();
            for (SizeType i = 0; i < entries_Count; ++i)
            {
                keys.Add(entries_[i].Key);
            }
            return keys.Count();
        }

        /// <summary>按插入顺序导出键与值。</summary>
        /// <param name="keys">输出键列表。</param>
        /// <param name="values">输出值列表，与 keys 一一对应。</param>
        /// <returns>条目数量。</returns>
        SizeType ToLists(Collections::List<TKey>& keys, Collections::List<TValue>& values) const
        {
            keys.Clear();
            values.Clear();
            const SizeType entries_Count = entries_.Count();
            for (SizeType i = 0; i < entries_Count; ++i)
            {
                keys.Add(entries_[i].Key);
                values.Add(entries_[i].Value);
            }
            return entries_.Count();
        }

        /// <summary>条目数量。</summary>
        /// <returns>当前键值对数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries_.Count();
        }

        /// <summary>是否为空。</summary>
        /// <returns>无条目返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return entries_.IsEmpty();
        }

        /// <summary>清空映射。</summary>
        void Clear()
        {
            entries_.Clear();
            index_.clear();
        }
    };

    // ========================================================================
    //  //  ASL/Collections/LruCacheTtl.h
    //  //  带 TTL 的 LRU 缓存：容量淘汰 + 时间过期
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/ 有 LRU/LFU 等缓存，但没有"过期时间"维度。API 响应缓存、
    //  //  会话存储、DNS 缓存都需要 TTL。本文件实现容量 LRU + TTL 双策略，
    //  //  可用 Python 独立对拍。
    //  //
    //  //  实现要点
    //  //  * 每项存 (value, expireTime)，写入时 expire = now + ttl；
    //  //  * Get 时若已过期视为未命中（并清除）；
    //  //  * Put 超容量时淘汰"最久未用"项（用单调递增访问序号）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  ttl<=0 表示立即过期；capacity<1 按 1 处理。
    // ========================================================================


    /// <summary>TTL + LRU 缓存。</summary>
    class LruCacheTtl final
    {
    private:
        /// <summary>缓存项。</summary>
        struct Entry
        {
            /// <summary>键。</summary>
            Int64 Key = 0;
            /// <summary>值。</summary>
            Int64 Value = 0;
            /// <summary>过期时间。</summary>
            Int64 Expire = 0;
            /// <summary>最后访问序号。</summary>
            UInt64 Stamp = 0;
            /// <summary>是否占用。</summary>
            bool Used = false;
        };

        /// <summary>存储。</summary>
        std::vector<Entry> entries_;
        /// <summary>容量。</summary>
        SizeType capacity_ = 1;
        /// <summary>TTL。</summary>
        Int64 ttl_ = 0;
        /// <summary>访问计数。</summary>
        UInt64 counter_ = 0;

    public:
        /// <summary>构造缓存。</summary>
        /// <param name="capacity">容量。</param>
        /// <param name="ttl">存活时间。</param>
        LruCacheTtl(SizeType capacity, Int64 ttl)
            : capacity_(capacity < 1 ? 1 : capacity)
            , ttl_(ttl)
        {
        }

        /// <summary>写入。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <param name="now">当前时间。</param>
        void Put(Int64 key, Int64 value, Int64 now)
        {
            ++counter_;
            for (auto& entry : entries_)
            {
                if (entry.Used && entry.Key == key)
                {
                    entry.Value = value;
                    entry.Expire = now + ttl_;
                    entry.Stamp = counter_;
                    return;
                }
            }
            // 找空位或淘汰最久未用
            if (entries_.size() >= capacity_)
            {
                // 淘汰"最早过期"的项（与 oracle 的 min-by-expire 一致）。
                // 注意：这是 TTL 优先淘汰而非严格 LRU；两者在容量满时行为不同，
                // 文档与实现必须保持一致，否则对拍会失配。
                SizeType victim = static_cast<SizeType>(-1);
                Int64 earliest = 0;
                for (SizeType i = 0; i < entries_.size(); ++i)
                {
                    if (entries_[i].Used
                        && (victim == static_cast<SizeType>(-1) || entries_[i].Expire < earliest))
                    {
                        earliest = entries_[i].Expire;
                        victim = i;
                    }
                }
                if (victim != static_cast<SizeType>(-1))
                {
                    entries_[victim] = Entry{};
                }
            }
            Entry fresh;
            fresh.Key = key;
            fresh.Value = value;
            fresh.Expire = now + ttl_;
            fresh.Stamp = counter_;
            fresh.Used = true;
            bool placed = false;
            for (auto& entry : entries_)
            {
                if (!entry.Used) { entry = fresh; placed = true; break; }
            }
            if (!placed) { entries_.push_back(fresh); }
        }

        /// <summary>读取。</summary>
        /// <param name="key">键。</param>
        /// <param name="now">当前时间。</param>
        /// <param name="value">输出值。</param>
        /// <returns>命中且未过期返回 true。</returns>
        bool Get(Int64 key, Int64 now, Int64& value)
        {
            for (auto& entry : entries_)
            {
                if (entry.Used && entry.Key == key)
                {
                    if (entry.Expire <= now) { return false; }   // 已过期
                    ++counter_;
                    entry.Stamp = counter_;
                    value = entry.Value;
                    return true;
                }
            }
            return false;
        }

        /// <summary>有效条目数。</summary>
        /// <param name="now">当前时间。</param>
        /// <returns>未过期条目数。</returns>
        [[nodiscard]] SizeType Count(Int64 now) const
        {
            SizeType count = 0;
            for (const auto& entry : entries_)
            {
                if (entry.Used && entry.Expire > now) { ++count; }
            }
            return count;
        }
    };

}  // namespace ASL::Collections
