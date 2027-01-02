#pragma once

// ============================================================================
//  ASL/Collections/Frozen/FrozenDictionary.h
//  冻结字典（对应 System.Collections.Frozen.FrozenDictionary<TKey, TValue>）
//
//  设计目标
//  --------------------------------------------------------------------------
//  * **构建一次、只读查询**：创建时把全部键值一次性排好序，此后不再有任何
//    写操作，因此不需要扩容、不需要墓碑标记、不需要负载因子。
//  * 查询快：哈希低位决定桶，桶内按 64 位完整哈希升序排列；命中时通常只
//    扫 1~2 个槽位，且扫描的是连续内存。
//  * 内存省：没有链表指针、没有空槽（.NET 的实现也是"无空洞"布局）。
//
//  与 Dictionary 的取舍
//  --------------------------------------------------------------------------
//      Dictionary        插入/删除/查询都是 O(1)，有扩容与再哈希开销
//      FrozenDictionary  构建 O(n log n)，查询近似 O(1) 且常数更小，
//                        但**创建后不可修改**
//
//  用法
//  --------------------------------------------------------------------------
//      auto table = ToFrozenDictionary<String, int>({
//          { String("GET"), 1 }, { String("POST"), 2 }, { String("PUT"), 3 } });
//
//      int code = 0;
//      if (table.TryGetValue(String("POST"), code))
//      {
//          // code == 2
//      }
//
//  一致性
//  --------------------------------------------------------------------------
//  * 键唯一：Create 遇到重复键抛 ArgumentException（与 .NET 的
//    ToFrozenDictionary 一致）；
//  * operator[] 找不到键抛 KeyNotFoundException；
//  * Keys() / Values() 返回快照副本（不是活视图），与库内其它容器的约定一致。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Hash.h"
#include "../../Core/Utility.h"
#include "../../Runtime/Exceptions.h"
#include "../List.h"

#include <algorithm>
#include <initializer_list>
#include <utility>

namespace ASL::Collections::Frozen
{
    namespace Implementation
    {
        // --------------------------------------------------------------------
        // 冻结哈希索引
        //
        //  只负责"哈希 -> 槽位"的映射：
        //    * hashes 按 (hash & bucketMask, hash) 升序；
        //    * bucketStart[i] 是桶 i 的起始槽位，桶空间为
        //      [bucketStart[i], bucketStart[i + 1])；
        //    * 由于同一桶的槽位连续且桶号随槽位递增，一次扫描即可建表。
        // --------------------------------------------------------------------
        /// <summary>类型 <c>FrozenHashIndex</c>：职责与用法见下列公开成员。</summary>
        class FrozenHashIndex
        {
        public:
            /// <summary>保存 <c>NotFound</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr SizeType NotFound = static_cast<SizeType>(-1);

            /// <summary>桶数量：不小于 2 * count 的 2 的幂（至少 8）</summary>
            /// <param name="count">元素个数。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static SizeType ComputeBucketCount(SizeType count) noexcept
            {
                SizeType bucketCount = 8;
                while (bucketCount < count * 2)
                {
                    bucketCount <<= 1;
                }
                return bucketCount;
            }

            /// <summary>执行计算并返回结果；复杂度与边界条件见实现。</summary>
            /// <param name="count">元素个数。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static SizeType ComputeBucketMask(SizeType count) noexcept
            {
                return ComputeBucketCount(count) - 1;
            }

            /// <summary>接管已排好序的哈希序列并建立桶索引（掩码由调用方给出时需与排序键一致）</summary>
            /// <param name="sortedHashes">其类型与用途由方法签名决定。</param>
            /// <param name="bucketMaskValue">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Build(Collections::List<UInt64>&& sortedHashes, SizeType bucketMaskValue)
            {
                hashes = std::move(sortedHashes);
                const SizeType count = hashes.Count();
                bucketMask = bucketMaskValue;
                bucketStart.Assign(bucketMask + 2, 0);

                SizeType cursor = 0;
                for (SizeType bucket = 0; bucket <= bucketMask; ++bucket)
                {
                    while (cursor < count &&
                           static_cast<SizeType>(hashes[cursor] & bucketMask) == bucket)
                    {
                        ++cursor;
                    }
                    bucketStart[bucket + 1] = cursor;
                }
            }

            /// <summary>构造并返回 <c>Build</c> 描述的新实例或结果。</summary>
            /// <param name="sortedHashes">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Build(Collections::List<UInt64>&& sortedHashes)
            {
                const SizeType mask = ComputeBucketMask(sortedHashes.Count());
                Build(std::move(sortedHashes), mask);
            }

            /// <summary>查找哈希值所在的槽位；未命中返回 NotFound</summary>
            /// <param name="hashCode">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] SizeType Find(UInt64 hashCode) const noexcept
            {
                const SizeType bucket = static_cast<SizeType>(hashCode & bucketMask);
                for (SizeType slot = bucketStart[bucket]; slot < bucketStart[bucket + 1]; ++slot)
                {
                    if (hashes[slot] == hashCode)
                    {
                        return slot;
                    }
                }
                return NotFound;
            }

            /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
            /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
            [[nodiscard]] SizeType Count() const noexcept
            {
                return hashes.Count();
            }

            /// <summary>提供 <c>Hashes</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] const Collections::List<UInt64>& Hashes() const noexcept
            {
                return hashes;
            }

            /// <summary>提供 <c>BucketCount</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] SizeType BucketCount() const noexcept
            {
                return bucketMask + 1;
            }

            /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Clear() noexcept
            {
                hashes.Clear();
                bucketStart.Clear();
                bucketMask = 0;
            }

        private:
            /// <summary>保存 <c>hashes</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<UInt64> hashes;
            /// <summary>保存 <c>bucketStart</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<SizeType> bucketStart;
            /// <summary>保存 <c>bucketMask</c> 的状态；类型与取值范围见声明。</summary>
            SizeType bucketMask = 0;
        };
    }  // namespace Implementation

    // ------------------------------------------------------------------------
    // FrozenDictionary
    // ------------------------------------------------------------------------
    template <typename TKey, typename TValue,
              typename HashFunction = ASL::Hash<TKey>,
              typename KeyEqual = ASL::EqualTo<TKey>>
    /// <summary>类型 <c>FrozenDictionary</c>：职责与用法见下列公开成员。</summary>
    class FrozenDictionary
    {
    public:
        /// <summary>类型 <c>Entry</c>：职责与用法见下列公开成员。</summary>
        struct Entry
        {
            /// <summary>保存 <c>HashCode</c> 的状态；类型与取值范围见声明。</summary>
            UInt64 HashCode;
            /// <summary>保存 <c>Key</c> 的状态；类型与取值范围见声明。</summary>
            TKey Key;
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            TValue Value;
        };

        /// <summary>别名 <c>KeyType</c>：等价于声明中的目标类型。</summary>
        using KeyType = TKey;
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = TValue;
        /// <summary>别名 <c>EntryList</c>：等价于声明中的目标类型。</summary>
        using EntryList = Collections::List<Entry>;

        // ---- 构造 ----------------------------------------------------------
        /// <summary>提供 <c>FrozenDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FrozenDictionary() = default;

        /// <summary>构造 <c>FrozenDictionary</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const FrozenDictionary&amp;</c>。</param>
        FrozenDictionary(const FrozenDictionary&) = default;
        /// <summary>构造 <c>FrozenDictionary</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>FrozenDictionary&amp;&amp;</c>。</param>
        FrozenDictionary(FrozenDictionary&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        FrozenDictionary& operator=(const FrozenDictionary&) = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        FrozenDictionary& operator=(FrozenDictionary&&) noexcept = default;

        // ---- 工厂 ----------------------------------------------------------
        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static FrozenDictionary Create(std::initializer_list<Pair<TKey, TValue>> source)
        {
            FrozenDictionary result;
            result.Build(source.begin(), static_cast<SizeType>(source.size()));
            return result;
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static FrozenDictionary Create(const Collections::List<Pair<TKey, TValue>>& source)
        {
            FrozenDictionary result;
            result.Build(source.Data(), source.Count());
            return result;
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static FrozenDictionary Create(const Pair<TKey, TValue>* source, SizeType count)
        {
            FrozenDictionary result;
            result.Build(source, count);
            return result;
        }

        // ---- 查询 ----------------------------------------------------------
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries.Count();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return entries.Count() == 0;
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool ContainsKey(const TKey& key) const
        {
            return FindSlot(key) != Implementation::FrozenHashIndex::NotFound;
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool ContainsValue(const TValue& value) const
        {
            const SizeType entriesCount = entries.Count();
            for (SizeType i = 0; i < entriesCount; ++i)
            {
                if (entries[i].Value == value)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>尝试完成 <c>TryGetValue</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetValue(const TKey& key, TValue& value) const
        {
            const SizeType slot = FindSlot(key);
            if (slot == Implementation::FrozenHashIndex::NotFound)
            {
                return false;
            }
            value = entries[slot].Value;
            return true;
        }

        /// <summary>对应 FrozenDictionary&lt;TKey, TValue&gt;.TryGetValue(..., out TValue)</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetValue(const TKey& key, TValue* value) const
        {
            if (value == nullptr)
            {
                return false;
            }
            return TryGetValue(key, *value);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const TValue& operator[](const TKey& key) const
        {
            const SizeType slot = FindSlot(key);
            if (slot == Implementation::FrozenHashIndex::NotFound)
            {
                Runtime::ThrowHelpers::ThrowKeyNotFound();
            }
            return entries[slot].Value;
        }

        /// <summary>对应 FrozenDictionary&lt;TKey, TValue&gt;.TryGetAlternateLookup（此处退化为普通查询）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] const TValue* TryGet(const TKey& key) const noexcept
        {
            const SizeType slot = FindSlot(key);
            return slot == Implementation::FrozenHashIndex::NotFound ? nullptr : &entries[slot].Value;
        }

        // ---- 视图 ----------------------------------------------------------
        /// <summary>提供 <c>Items</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const EntryList& Items() const noexcept
        {
            return entries;
        }

        /// <summary>提供 <c>Keys</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<TKey> Keys() const
        {
            Collections::List<TKey> keys;
            keys.Reserve(entries.Count());
            const SizeType entriesCount = entries.Count();
            for (SizeType i = 0; i < entriesCount; ++i)
            {
                keys.PushBack(entries[i].Key);
            }
            return keys;
        }

        /// <summary>提供 <c>Values</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<TValue> Values() const
        {
            Collections::List<TValue> values;
            values.Reserve(entries.Count());
            const SizeType entriesCount = entries.Count();
            for (SizeType i = 0; i < entriesCount; ++i)
            {
                values.PushBack(entries[i].Value);
            }
            return values;
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] typename EntryList::ConstIterator Begin() const noexcept
        {
            return entries.Begin();
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] typename EntryList::ConstIterator End() const noexcept
        {
            return entries.End();
        }

    private:
        /// <summary>提供 <c>FindSlot</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType FindSlot(const TKey& key) const
        {
            if (entries.Count() == 0)
            {
                return Implementation::FrozenHashIndex::NotFound;
            }
            const UInt64 hashCode = static_cast<UInt64>(HashFunction{}(key));
            const SizeType slot = index.Find(hashCode);
            if (slot == Implementation::FrozenHashIndex::NotFound)
            {
                return Implementation::FrozenHashIndex::NotFound;
            }
            if (!KeyEqual{}(entries[slot].Key, key))
            {
                // 桶内可能出现哈希碰撞：继续向后线性扫描同哈希槽位
                for (SizeType candidate = slot + 1;
                     candidate < entries.Count() && entries[candidate].HashCode == hashCode;
                     ++candidate)
                {
                    if (KeyEqual{}(entries[candidate].Key, key))
                    {
                        return candidate;
                    }
                }
                return Implementation::FrozenHashIndex::NotFound;
            }
            return slot;
        }

        /// <summary>构造并返回 <c>Build</c> 描述的新实例或结果。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Build(const Pair<TKey, TValue>* source, SizeType count)
        {
            entries.Clear();
            entries.Reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                Entry entry;
                entry.HashCode = static_cast<UInt64>(HashFunction{}(source[i].First));
                entry.Key = source[i].First;
                entry.Value = source[i].Second;
                entries.PushBack(std::move(entry));
            }

            const SizeType bucketMask = Implementation::FrozenHashIndex::ComputeBucketMask(entries.Count());
            Entry* data = entries.Data();
            std::sort(data, data + entries.Count(), [bucketMask](const Entry& left, const Entry& right)
            {
                const SizeType leftBucket = static_cast<SizeType>(left.HashCode & bucketMask);
                const SizeType rightBucket = static_cast<SizeType>(right.HashCode & bucketMask);
                if (leftBucket != rightBucket)
                {
                    return leftBucket < rightBucket;
                }
                return left.HashCode < right.HashCode;
            });

            // 重复键检测：排序后同哈希的槽位相邻
            for (SizeType i = 1; i < entries.Count(); ++i)
            {
                if (entries[i].HashCode == entries[i - 1].HashCode &&
                    KeyEqual{}(entries[i].Key, entries[i - 1].Key))
                {
                    Runtime::ThrowHelper::Throw<Runtime::ArgumentException>(
                        "An item with the same key has already been added.", "source");
                }
            }

            Collections::List<UInt64> hashes;
            hashes.Reserve(entries.Count());
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                hashes.PushBack(entries[i].HashCode);
            }
            index.Build(std::move(hashes));
        }

        /// <summary>保存 <c>entries</c> 的状态；类型与取值范围见声明。</summary>
        EntryList entries;
        /// <summary>保存 <c>index</c> 的状态；类型与取值范围见声明。</summary>
        Implementation::FrozenHashIndex index;
    };

    // ------------------------------------------------------------------------
    // 工厂函数（对应 Enumerable.ToFrozenDictionary）
    // ------------------------------------------------------------------------
    template <typename TKey, typename TValue,
              typename HashFunction = ASL::Hash<TKey>,
              typename KeyEqual = ASL::EqualTo<TKey>>
    [[nodiscard]] FrozenDictionary<TKey, TValue, HashFunction, KeyEqual>
    /// <summary>执行 <c>ToFrozenDictionary</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="source">源对象或源数据。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    ToFrozenDictionary(const Collections::List<Pair<TKey, TValue>>& source)
    {
        return FrozenDictionary<TKey, TValue, HashFunction, KeyEqual>::Create(source);
    }

    template <typename TKey, typename TValue,
              typename HashFunction = ASL::Hash<TKey>,
              typename KeyEqual = ASL::EqualTo<TKey>>
    [[nodiscard]] FrozenDictionary<TKey, TValue, HashFunction, KeyEqual>
    /// <summary>执行 <c>ToFrozenDictionary</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="source">源对象或源数据。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    ToFrozenDictionary(std::initializer_list<Pair<TKey, TValue>> source)
    {
        return FrozenDictionary<TKey, TValue, HashFunction, KeyEqual>::Create(source);
    }

}  // namespace ASL::Collections::Frozen
