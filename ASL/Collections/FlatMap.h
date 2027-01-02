#pragma once

// ============================================================================
//  ASL/Collections/FlatMap.h
//  FlatMap<Key, Value, Compare> —— Boost.Container flat_map 风格的有序向量字典
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 键值对保存在连续内存里并按 key 有序：查找 O(log n) 且缓存友好，
//    遍历顺序即 key 顺序；插入/删除 O(n)。
//  * 与 SortedDictionary（红黑树）/ Dictionary（哈希表）形成三选一：
//    读多写少 + 需要有序遍历 → FlatMap；写频繁 → SortedDictionary；
//    纯等值查询且不关心顺序 → Dictionary。
//  * 不保存指向元素的引用稳定性：插入后先前取得的指针/引用可能失效。
// ============================================================================

#include "../Core/Types.h"
#include "List.h"
#include "Span.h"
#include "../Runtime/Exceptions.h"

#include <functional>
#include <utility>

namespace ASL::Collections
{
    /// <summary>FlatMap 的键值对存储单元。</summary>
    /// <typeparam name="Key">键类型。</typeparam>
    /// <typeparam name="Value">值类型。</typeparam>
    template <typename Key, typename Value>
    struct FlatMapEntry
    {
        /// <summary>保存 <c>Key</c> 的状态；类型与取值范围见声明。</summary>
        Key key;
        /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
        Value value;

        /// <summary>构造默认键值对。</summary>
        FlatMapEntry() = default;

        /// <summary>用键与值构造。</summary>
        /// <param name="entryKey">键。</param>
        /// <param name="entryValue">值。</param>
        FlatMapEntry(const Key& entryKey, const Value& entryValue)
            : key(entryKey)
            , value(entryValue)
        {}

        /// <summary>用键构造（值默认初始化）。</summary>
        /// <param name="entryKey">键。</param>
        explicit FlatMapEntry(const Key& entryKey)
            : key(entryKey)
            , value()
        {}
    };

    template <typename Key, typename Value, typename Compare = std::less<Key>>
    /// <summary>类型 <c>FlatMap</c>：职责与用法见下列公开成员。</summary>
    class FlatMap
    {
    public:
        /// <summary>键值对类型。</summary>
        using Entry = FlatMapEntry<Key, Value>;

    private:
        /// <summary>保存 <c>entries</c> 的状态；类型与取值范围见声明。</summary>
        List<Entry> entries;
        /// <summary>保存 <c>compare</c> 的状态；类型与取值范围见声明。</summary>
        Compare compare;

        /// <summary>第一个键不小于 key 的下标。</summary>
        /// <param name="key">待定位的键。</param>
        /// <returns>下界下标。</returns>
        [[nodiscard]] SizeType LowerBoundCore(const Key& key) const
        {
            SizeType low = 0;
            SizeType high = entries.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (compare(entries[middle].key, key))
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            return low;
        }

        /// <summary>判断两个键在 Compare 下等价。</summary>
        /// <param name="left">左键。</param>
        /// <param name="right">右键。</param>
        /// <returns>等价时返回 true。</returns>
        [[nodiscard]] bool Equivalent(const Key& left, const Key& right) const
        {
            return !compare(left, right) && !compare(right, left);
        }

    public:
        /// <summary>构造空字典。</summary>
        FlatMap() = default;

        /// <summary>用比较器构造空字典。</summary>
        /// <param name="comparer">键比较器。</param>
        explicit FlatMap(Compare comparer)
            : compare(comparer)
        {}

        /// <summary>键值对个数。</summary>
        /// <returns>个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries.Count();
        }

        /// <summary>是否为空。</summary>
        /// <returns>为空时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return entries.IsEmpty();
        }

        /// <summary>当前容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return entries.Capacity();
        }

        /// <summary>预留容量。</summary>
        /// <param name="capacity">期望容量。</param>
        void Reserve(SizeType capacity)
        {
            entries.Reserve(capacity);
        }

        /// <summary>清空字典。</summary>
        void Clear() noexcept
        {
            entries.Clear();
        }

        /// <summary>是否含有指定键。</summary>
        /// <param name="key">待查键。</param>
        /// <returns>存在时返回 true。</returns>
        [[nodiscard]] bool ContainsKey(const Key& key) const
        {
            const SizeType index = LowerBoundCore(key);
            return index < entries.Count() && Equivalent(entries[index].key, key);
        }

        /// <summary>第一个键不小于 key 的下标。</summary>
        /// <param name="key">待定位的键。</param>
        /// <returns>下界下标。</returns>
        [[nodiscard]] SizeType LowerBound(const Key& key) const
        {
            return LowerBoundCore(key);
        }

        /// <summary>按键取值；找不到抛 KeyNotFoundException。</summary>
        /// <param name="key">待查键。</param>
        /// <returns>值引用。</returns>
        [[nodiscard]] Value& At(const Key& key)
        {
            const SizeType index = LowerBoundCore(key);
            if (index >= entries.Count() || !Equivalent(entries[index].key, key))
            {
                Runtime::ThrowHelpers::ThrowKeyNotFound();
            }
            return entries[index].value;
        }

        /// <summary>按键取值（只读）；找不到抛 KeyNotFoundException。</summary>
        /// <param name="key">待查键。</param>
        /// <returns>值常引用。</returns>
        [[nodiscard]] const Value& At(const Key& key) const
        {
            const SizeType index = LowerBoundCore(key);
            if (index >= entries.Count() || !Equivalent(entries[index].key, key))
            {
                Runtime::ThrowHelpers::ThrowKeyNotFound();
            }
            return entries[index].value;
        }

        /// <summary>安全地按键取值。</summary>
        /// <param name="key">待查键。</param>
        /// <param name="result">输出：取到的值。</param>
        /// <returns>找到时返回 true。</returns>
        [[nodiscard]] bool TryGetValue(const Key& key, Value& result) const
        {
            const SizeType index = LowerBoundCore(key);
            if (index >= entries.Count() || !Equivalent(entries[index].key, key))
            {
                return false;
            }
            result = entries[index].value;
            return true;
        }

        /// <summary>按键查找键值对。</summary>
        /// <param name="key">待查键。</param>
        /// <returns>键值对指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const Entry* Find(const Key& key) const
        {
            const SizeType index = LowerBoundCore(key);
            return (index < entries.Count() && Equivalent(entries[index].key, key))
                       ? &entries[index]
                       : nullptr;
        }

        /// <summary>按键查找键值对（可写版）。</summary>
        /// <param name="key">待查键。</param>
        /// <returns>键值对指针；不存在返回 nullptr。</returns>
        [[nodiscard]] Entry* Find(const Key& key)
        {
            const SizeType index = LowerBoundCore(key);
            return (index < entries.Count() && Equivalent(entries[index].key, key))
                       ? &entries[index]
                       : nullptr;
        }

        /// <summary>插入或覆盖（对应 boost::flat_map::insert_or_assign）。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>新建条目时返回 true，覆盖已有条目时返回 false。</returns>
        bool InsertOrAssign(const Key& key, const Value& value)
        {
            const SizeType index = LowerBoundCore(key);
            if (index < entries.Count() && Equivalent(entries[index].key, key))
            {
                entries[index].value = value;
                return false;
            }
            entries.Insert(static_cast<Int32>(index), Entry(key, value));
            return true;
        }

        /// <summary>仅在键不存在时插入（对应 emplace/insert 语义）。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>插入成功返回 true。</returns>
        bool TryAdd(const Key& key, const Value& value)
        {
            const SizeType index = LowerBoundCore(key);
            if (index < entries.Count() && Equivalent(entries[index].key, key))
            {
                return false;
            }
            entries.Insert(static_cast<Int32>(index), Entry(key, value));
            return true;
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">待删除键。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(const Key& key)
        {
            const SizeType index = LowerBoundCore(key);
            if (index >= entries.Count() || !Equivalent(entries[index].key, key))
            {
                return false;
            }
            entries.RemoveAt(static_cast<Int32>(index));
            return true;
        }

        /// <summary>按有序下标访问键值对。</summary>
        /// <param name="index">下标。</param>
        /// <returns>键值对引用。</returns>
        [[nodiscard]] const Entry& operator[](SizeType index) const
        {
            return entries[index];
        }

        /// <summary>按有序下标访问键值对（可写版）。</summary>
        /// <param name="index">下标。</param>
        /// <returns>键值对引用。</returns>
        [[nodiscard]] Entry& operator[](SizeType index)
        {
            return entries[index];
        }

        /// <summary>全部键值对的连续视图。</summary>
        /// <returns>键值对视图。</returns>
        [[nodiscard]] Span<const Entry> AsSpan() const noexcept
        {
            return entries.AsSpan();
        }

        /// <summary>收集有序键列表。</summary>
        /// <returns>键列表。</returns>
        [[nodiscard]] List<Key> Keys() const
        {
            List<Key> result;
            result.Reserve(entries.Count());
            for (const Entry& entry : entries)
            {
                result.PushBack(entry.key);
            }
            return result;
        }

        /// <summary>按 key 顺序收集值列表。</summary>
        /// <returns>值列表。</returns>
        [[nodiscard]] List<Value> Values() const
        {
            List<Value> result;
            result.Reserve(entries.Count());
            for (const Entry& entry : entries)
            {
                result.PushBack(entry.value);
            }
            return result;
        }
    };
}  // namespace ASL::Collections
