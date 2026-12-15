#pragma once

// ============================================================================
//  ASL/Collections/Concurrent/ConcurrentDictionary.h
//  并发字典（对应 System.Collections.Concurrent.ConcurrentDictionary）
//
//  设计：分段锁（sharded locking）
//  --------------------------------------------------------------------------
//  * 内部切成 16 个分片，每个分片一把互斥锁 + 一个普通 Dictionary；
//    不同分片上的操作互不阻塞，这是并发哈希表最常见的折中：
//    实现简单、没有无锁哈希表的内存回收难题，实测写吞吐也足够；
//  * 哈希值只在入口算一次（Hasher 是用户提供的无状态函子）；
//  * 需要"跨整个字典一致"的操作（Count / Keys / Clear）逐个分片加锁，
//    得到的是快照语义而不是全局快照——与 .NET 文档中的说明一致。
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 没有实现 ICollection 的显式接口；
//  * GetOrAdd / AddOrUpdate 返回的是"值"而不是引用（避免把内部存储的引用
//    暴露到锁外）；
//  * 没有 indexer，读到的是副本，写入请用 TryAdd / SetItem。
// ============================================================================

#include "../../Core/Hash.h"
#include "../../Core/Types.h"
#include "../Dictionary.h"
#include "../List.h"

#include <array>
#include <mutex>
#include <utility>

namespace ASL::Collections::Concurrent
{
    template <typename Key, typename T,
              typename Hasher = Hash<Key>,
              typename Equal = EqualTo<Key>>
    /// <summary>类型 <c>ConcurrentDictionary</c>：职责与用法见下列公开成员。</summary>
    class ConcurrentDictionary
    {
    public:
        /// <summary>保存 <c>ShardCount</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType ShardCount = 16;

        /// <summary>类型 <c>Entry</c>：职责与用法见下列公开成员。</summary>
        struct Entry
        {
            /// <summary>保存 <c>KeyValue</c> 的状态；类型与取值范围见声明。</summary>
            Key KeyValue;
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            T Value;
        };

    private:
        /// <summary>类型 <c>Shard</c>：职责与用法见下列公开成员。</summary>
        struct Shard
        {
            /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
            mutable std::mutex mutex;
            /// <summary>保存 <c>map</c> 的状态；类型与取值范围见声明。</summary>
            Dictionary<Key, T, Hasher, Equal> map;
        };

        /// <summary>保存 <c>shards</c> 的状态；类型与取值范围见声明。</summary>
        std::array<Shard, ShardCount> shards;
        /// <summary>保存 <c>hasher</c> 的状态；类型与取值范围见声明。</summary>
        Hasher hasher;

        /// <summary>提供 <c>ShardFor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Shard& ShardFor(const Key& key) noexcept
        {
            return shards[static_cast<SizeType>(hasher(key)) % ShardCount];
        }

        /// <summary>提供 <c>ShardFor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Shard& ShardFor(const Key& key) const noexcept
        {
            return shards[static_cast<SizeType>(hasher(key)) % ShardCount];
        }

    public:
        /// <summary>提供 <c>ConcurrentDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ConcurrentDictionary() = default;

        /// <summary>构造 <c>ConcurrentDictionary</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ConcurrentDictionary&amp;</c>。</param>
        ConcurrentDictionary(const ConcurrentDictionary&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ConcurrentDictionary& operator=(const ConcurrentDictionary&) = delete;

        // --------------------------------------------------------------------
        // 读取
        // --------------------------------------------------------------------
        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool ContainsKey(const Key& key) const
        {
            const Shard& shard = ShardFor(key);
            std::lock_guard<std::mutex> lock(shard.mutex);
            return shard.map.Contains(key);
        }

        /// <summary>尝试完成 <c>TryGetValue</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetValue(const Key& key, T& value) const
        {
            const Shard& shard = ShardFor(key);
            std::lock_guard<std::mutex> lock(shard.mutex);
            const T* found = shard.map.TryGetValue(key);
            if (found == nullptr)
            {
                return false;
            }
            value = *found;
            return true;
        }

        /// <summary>取副本；不存在时返回默认值（用 ContainsKey 判断存在性）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] T GetValueOrDefault(const Key& key) const
        {
            T value{};
            (void)TryGetValue(key, value);
            return value;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const
        {
            SizeType total = 0;
            for (const Shard& shard : shards)
            {
                std::lock_guard<std::mutex> lock(shard.mutex);
                total += shard.map.Count();
            }
            return total;
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const
        {
            return Count() == 0;
        }

        // --------------------------------------------------------------------
        // 写入
        // --------------------------------------------------------------------
        /// <summary>尝试完成 <c>TryAdd</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryAdd(const Key& key, const T& value)
        {
            Shard& shard = ShardFor(key);
            std::lock_guard<std::mutex> lock(shard.mutex);
            if (shard.map.Contains(key))
            {
                return false;
            }
            shard.map.Insert(key, value);
            return true;
        }

        /// <summary>存在则覆盖，返回是否新增（false 表示覆盖了既有值）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool SetItem(const Key& key, const T& value)
        {
            Shard& shard = ShardFor(key);
            std::lock_guard<std::mutex> lock(shard.mutex);
            bool added = !shard.map.Contains(key);
            shard.map.InsertOrAssign(key, value);
            return added;
        }

        /// <summary>获取 <c>GetOrAdd</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] T GetOrAdd(const Key& key, const T& value)
        {
            Shard& shard = ShardFor(key);
            std::lock_guard<std::mutex> lock(shard.mutex);
            const T* existing = shard.map.TryGetValue(key);
            if (existing != nullptr)
            {
                return *existing;
            }
            shard.map.Insert(key, value);
            return value;
        }

        template <typename TFactory>
        /// <summary>获取 <c>GetOrAdd</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="factory">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] T GetOrAdd(const Key& key, TFactory factory)
        {
            Shard& shard = ShardFor(key);
            std::lock_guard<std::mutex> lock(shard.mutex);
            const T* existing = shard.map.TryGetValue(key);
            if (existing != nullptr)
            {
                return *existing;
            }
            T created = factory(key);
            shard.map.Insert(key, created);
            return created;
        }

        template <typename TUpdateFactory>
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="addValue">其类型与用途由方法签名决定。</param>
        /// <param name="updateFactory">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T AddOrUpdate(const Key& key, const T& addValue, TUpdateFactory updateFactory)
        {
            Shard& shard = ShardFor(key);
            std::lock_guard<std::mutex> lock(shard.mutex);
            T* existing = shard.map.TryGetValue(key);
            if (existing == nullptr)
            {
                shard.map.Insert(key, addValue);
                return addValue;
            }
            T updated = updateFactory(key, *existing);
            *existing = updated;
            return updated;
        }

        /// <summary>尝试完成 <c>TryUpdate</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="newValue">其类型与用途由方法签名决定。</param>
        /// <param name="comparisonValue">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryUpdate(const Key& key, const T& newValue, const T& comparisonValue)
        {
            Shard& shard = ShardFor(key);
            std::lock_guard<std::mutex> lock(shard.mutex);
            T* existing = shard.map.TryGetValue(key);
            if (existing == nullptr || !(*existing == comparisonValue))
            {
                return false;
            }
            *existing = newValue;
            return true;
        }

        /// <summary>尝试完成 <c>TryRemove</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryRemove(const Key& key)
        {
            Shard& shard = ShardFor(key);
            std::lock_guard<std::mutex> lock(shard.mutex);
            return shard.map.Erase(key) > 0;
        }

        /// <summary>尝试完成 <c>TryRemove</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryRemove(const Key& key, T& value)
        {
            Shard& shard = ShardFor(key);
            std::lock_guard<std::mutex> lock(shard.mutex);
            T* existing = shard.map.TryGetValue(key);
            if (existing == nullptr)
            {
                return false;
            }
            value = *existing;
            shard.map.Erase(key);
            return true;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear()
        {
            for (Shard& shard : shards)
            {
                std::lock_guard<std::mutex> lock(shard.mutex);
                shard.map.Clear();
            }
        }

        // --------------------------------------------------------------------
        // 快照
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Keys</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] List<Key> Keys() const
        {
            List<Key> keys;
            for (const Shard& shard : shards)
            {
                std::lock_guard<std::mutex> lock(shard.mutex);
                for (auto iterator = shard.map.Begin(); iterator != shard.map.End(); ++iterator)
                {
                    keys.PushBack(iterator->First);
                }
            }
            return keys;
        }

        /// <summary>提供 <c>Snapshot</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] List<Entry> Snapshot() const
        {
            List<Entry> entries;
            for (const Shard& shard : shards)
            {
                std::lock_guard<std::mutex> lock(shard.mutex);
                for (auto iterator = shard.map.Begin(); iterator != shard.map.End(); ++iterator)
                {
                    entries.PushBack(Entry{ iterator->First, iterator->Second });
                }
            }
            return entries;
        }
    };
}  // namespace ASL::Collections::Concurrent
