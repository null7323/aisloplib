#pragma once

// ============================================================================
//  ASL/Caching/TieredCache.h
//  两级缓存（L1 内存 + L2 后端）
//
//  为什么需要
//  --------------------------------------------------------------------------
//  MemoryCache 只有一层。真实系统通常想要：进程内极快的 L1（容量小、按 LRU
//  淘汰）+ 进程外/远程的 L2（Redis、文件、数据库）。L1 未命中时查 L2 并回填，
//  既保住延迟又不至于每 256 个键就穿透到远端。
//
//  内容
//  --------------------------------------------------------------------------
//    TieredCache<T>::Backend  —— L2 抽象（TryGet / Set / Remove），由调用方实现
//    TieredCache<T>           —— L1 LRU + 可选 L2 回填、写穿透、标签失效、命中统计
//
//  设计
//  --------------------------------------------------------------------------
//  * L1 用顺序表保存条目，最近使用的一律移到表尾，淘汰时取表头。查询是 O(n)，
//    因此容量按 32~1024 设计；再大应换成哈希表 + 侵入式链表；
//  * L2 命中后自动回填 L1（cache-aside 的 "read-through" 变体），避免同一键
//    反复打到远端；
//  * 写模式可选：WriteThrough（同时写 L2）或 WriteBack（只写 L1，后续由调用方
//    自己刷）。默认 WriteThrough，语义最不容易出错；
//  * 标签失效只作用于 L1——L2 是外部系统，本类无法枚举它的键，所以按标签
//    清理后要由调用方负责 L2 侧的一致性（文档里明确写出这个边界）；
//  * 统计里区分 L1Hits / L2Hits / Misses，可直接算出两级各自的命中率。
//
//  用法
//  --------------------------------------------------------------------------
//      class RedisBackend final : public TieredCache<String>::Backend { ... };
//      TieredCache<String> cache(128);
//      cache.SetBackend(&redis);
//      String value;
//      if (cache.TryGet(String("user:42"), value)) { ... }
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <utility>

namespace ASL::Caching
{
    /// <summary>两级缓存：L1 进程内 LRU + 可选 L2 外部后端。</summary>
    /// <typeparam name="TValue">缓存值类型，需要可拷贝。</typeparam>
    template <typename TValue>
    class TieredCache final
    {
    public:
        /// <summary>L2 后端的抽象接口，由调用方实现。</summary>
        class Backend
        {
        public:
            /// <summary>析构。</summary>
            virtual ~Backend() = default;

            /// <summary>从后端取值。</summary>
            /// <param name="key">键。</param>
            /// <param name="value">输出值。</param>
            /// <returns>命中时 true。</returns>
            [[nodiscard]] virtual bool TryGet(const String& key, TValue& value) = 0;

            /// <summary>写入后端。</summary>
            /// <param name="key">键。</param>
            /// <param name="value">值。</param>
            virtual void Set(const String& key, const TValue& value) = 0;

            /// <summary>从后端删除。</summary>
            /// <param name="key">键。</param>
            virtual void Remove(const String& key) = 0;
        };

        /// <summary>命中统计。</summary>
        struct Statistics final
        {
            /// <summary>L1 命中次数。</summary>
            UInt64 L1Hits = 0;
            /// <summary>L1 未命中但 L2 命中次数。</summary>
            UInt64 L2Hits = 0;
            /// <summary>两级都未命中次数。</summary>
            UInt64 Misses = 0;
            /// <summary>L1 因容量淘汰的次数。</summary>
            UInt64 Evictions = 0;
            /// <summary>写入次数（含 L1 与 L2）。</summary>
            UInt64 Writes = 0;
            /// <summary>当前 L1 条目数。</summary>
            SizeType Count = 0;
        };

        /// <summary>写模式。</summary>
        enum class WriteMode : UInt8
        {
            /// <summary>同时写 L1 与 L2（默认，语义最直接）。</summary>
            WriteThrough = 0,
            /// <summary>只写 L1，由调用方自己决定何时刷到 L2。</summary>
            WriteBack = 1
        };

    private:
        /// <summary>L1 条目。</summary>
        struct Entry final
        {
            /// <summary>键。</summary>
            String Key;
            /// <summary>值。</summary>
            TValue Value;
            /// <summary>标签集合（用于按业务维度批量失效）。</summary>
            Collections::List<String> Tags;
        };

        /// <summary>L1 条目表，最近使用的在末尾。</summary>
        Collections::List<Entry> entries;
        /// <summary>L1 容量上限。</summary>
        SizeType capacity;
        /// <summary>L2 后端（可为空）。</summary>
        Backend* backend;
        /// <summary>写模式。</summary>
        WriteMode mode;
        /// <summary>统计。</summary>
        Statistics stats;

        /// <summary>查找条目下标，找不到返回 -1。</summary>
        /// <param name="key">键。</param>
        /// <returns>下标或 -1。</returns>
        [[nodiscard]] Int64 IndexOf(const String& key) const
        {
            const SizeType entriesCount = entries.Count();
            for (SizeType index = 0; index < entriesCount; ++index)
            {
                if (entries[index].Key == key)
                {
                    return static_cast<Int64>(index);
                }
            }
            return -1;
        }

        /// <summary>把条目移到表尾（标记为最近使用）。</summary>
        /// <param name="index">当前下标。</param>
        void Touch(SizeType index)
        {
            if (index + 1 == entries.Count())
            {
                return;
            }
            Entry moved = entries[index];
            entries.RemoveAt(static_cast<Int32>(index));
            entries.PushBack(std::move(moved));
        }

        /// <summary>插入或更新 L1 条目，必要时淘汰表头。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <param name="tags">标签。</param>
        void StoreL1(const String& key, const TValue& value, const Collections::List<String>& tags)
        {
            const Int64 existing = IndexOf(key);
            if (existing >= 0)
            {
                const SizeType index = static_cast<SizeType>(existing);
                entries[index].Value = value;
                entries[index].Tags = tags;
                Touch(index);
                return;
            }
            while (entries.Count() >= capacity)
            {
                entries.RemoveAt(0);
                ++stats.Evictions;
            }
            Entry entry;
            entry.Key = key;
            entry.Value = value;
            entry.Tags = tags;
            entries.PushBack(std::move(entry));
        }

    public:
        /// <summary>构造。</summary>
        /// <param name="l1Capacity">L1 容量，0 会被提升为 1。</param>
        explicit TieredCache(SizeType l1Capacity = 256)
            : capacity(l1Capacity == 0 ? 1 : l1Capacity)
            , backend(nullptr)
            , mode(WriteMode::WriteThrough)
        {}

        /// <summary>构造 <c>TieredCache</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const TieredCache&amp;</c>。</param>
        TieredCache(const TieredCache&) = delete;
        /// <summary>禁止拷贝赋值（后端指针与统计都不应被复制）。</summary>
        TieredCache& operator=(const TieredCache&) = delete;
        /// <summary>析构（不拥有 L2 后端）。</summary>
        ~TieredCache() = default;

        /// <summary>设置 L2 后端（传 nullptr 表示只用 L1）。</summary>
        /// <param name="value">后端指针，生命周期由调用方保证。</param>
        void SetBackend(Backend* value) noexcept { backend = value; }

        /// <summary>设置写模式。</summary>
        /// <param name="value">写模式。</param>
        void SetWriteMode(WriteMode value) noexcept { mode = value; }

        /// <summary>取缓存值：L1 → L2（命中即回填）→ 未命中。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">输出值。</param>
        /// <returns>任一命中时 true。</returns>
        [[nodiscard]] bool TryGet(const String& key, TValue& value)
        {
            const Int64 index = IndexOf(key);
            if (index >= 0)
            {
                const SizeType position = static_cast<SizeType>(index);
                value = entries[position].Value;
                Touch(position);
                ++stats.L1Hits;
                return true;
            }
            if (backend != nullptr && backend->TryGet(key, value))
            {
                // 回填 L1：L2 命中的键通常是热点，值得占一个 L1 位置
                StoreL1(key, value, Collections::List<String>());
                ++stats.L2Hits;
                return true;
            }
            ++stats.Misses;
            return false;
        }

        /// <summary>写入缓存。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <param name="tags">标签（L1 失效用）。</param>
        void Set(const String& key, const TValue& value,
                 const Collections::List<String>& tags = Collections::List<String>())
        {
            StoreL1(key, value, tags);
            ++stats.Writes;
            if (mode == WriteMode::WriteThrough && backend != nullptr)
            {
                backend->Set(key, value);
            }
        }

        /// <summary>删除一个键（L1 与 L2 都删）。</summary>
        /// <param name="key">键。</param>
        /// <returns>L1 中原来存在时 true。</returns>
        [[nodiscard]] bool Remove(const String& key)
        {
            const Int64 index = IndexOf(key);
            if (index >= 0)
            {
                entries.RemoveAt(static_cast<Int32>(index));
            }
            if (backend != nullptr)
            {
                backend->Remove(key);
            }
            return index >= 0;
        }

        /// <summary>清空 L1（不触碰 L2）。</summary>
        void ClearL1() noexcept { entries.Clear(); }

        /// <summary>按标签失效 L1 中所有带该标签的条目。</summary>
        /// <param name="tag">标签。</param>
        /// <returns>被移除的条目数。</returns>
        SizeType InvalidateTag(const String& tag)
        {
            SizeType removed = 0;
            for (SizeType index = entries.Count(); index > 0; --index)
            {
                const Entry& entry = entries[index - 1];
                bool matched = false;
                for (SizeType tagIndex = 0; tagIndex < entry.Tags.Count(); ++tagIndex)
                {
                    if (entry.Tags[tagIndex] == tag)
                    {
                        matched = true;
                        break;
                    }
                }
                if (matched)
                {
                    entries.RemoveAt(static_cast<Int32>(index - 1));
                    ++removed;
                }
            }
            return removed;
        }

        /// <summary>L1 当前条目数。</summary>
        /// <returns>条目数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries.Count(); }

        /// <summary>L1 容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity; }

        /// <summary>是否含指定键（只查 L1，不触发 L2）。</summary>
        /// <param name="key">键。</param>
        /// <returns>L1 中存在时 true。</returns>
        [[nodiscard]] bool Contains(const String& key) const { return IndexOf(key) >= 0; }

        /// <summary>命中统计快照。</summary>
        /// <returns>统计副本（Count 字段为当前 L1 条目数）。</returns>
        [[nodiscard]] Statistics GetStatistics() const
        {
            Statistics snapshot = stats;
            snapshot.Count = entries.Count();
            return snapshot;
        }

        /// <summary>清零统计（保留内容）。</summary>
        void ResetStatistics() noexcept { stats = Statistics(); }
    };
}  // namespace ASL::Caching
