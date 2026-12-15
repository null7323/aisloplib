#pragma once

// ============================================================================
//  ASL/Caching/CacheStrategies.h
//  独立策略缓存：LRU / LFU / TTL / Memoizer 与配置描述对象
//
//  与同目录既有类的关系
//  --------------------------------------------------------------------------
//    LruTtlCache —— 键固定为字符串、容量 + 绝对 TTL 的薄缓存；
//    MemoryCache —— 功能齐全的进程内缓存（回调、令牌、后台清理）；
//    本头         —— 模板化的策略原语，不复用也不修改上面两个类，类型名互不冲突。
//    调用方需要把 CachePolicy 的字段读到自己的配置里，本头不把策略对象塞进构造函数。
//
//  容器与复杂度
//  --------------------------------------------------------------------------
//    只用项目自有的 Collections::Dictionary / Collections::List，不用
//    std::list / std::unordered_map。Dictionary 负责按键 O(1) 均摊定位，
//    List 负责记录淘汰顺序（LRU）或插入先后（LFU 的次级判据）。
//    * LRU 的命中要搬到 MRU：List::IndexOf + RemoveAt + Insert 均为 O(n)；
//      超容量淘汰尾部为 O(1)（PopBack）+ 字典 O(1) 删除。
//    * LFU 淘汰时要扫描字典选最小频率，O(n)；其余操作 O(1) 均摊。
//    * TTL 的常规操作 O(1) 均摊；PurgeExpired 全表扫描 O(n)。
//    这些 O(n) 是有意接受的简单实现，适合中小容量缓存。
//
//  统计口径
//  --------------------------------------------------------------------------
//    Hits         —— TryGet 命中且条目有效；
//    Misses       —— TryGet 时键不存在（过期单独计数，不重复记 Miss）；
//    Evictions    —— 容量淘汰（LRU / LFU）；
//    Expirations  —— TTL 到期且被删除（读路径命中过期 或 PurgeExpired）；
//    Invalidations—— Remove 成功删除一条。
//    统计是累计值；Clear 只清空条目，不回滚计数。
//
//  其它约定
//  --------------------------------------------------------------------------
//    * 不读系统时钟：TTL 的时间一律由调用方以 nowMs 注入，便于确定性测试。
//      Set 不接收 nowMs，所以首次 TryGet / PurgeExpired 的 nowMs 被当作存活期起点，
//      据此锚定绝对到期时刻；固定与滑动过期都以这个锚点为基准；
//    * 不提供同步；跨线程使用由外层加锁；
//    * 除内存分配外不主动抛异常；TValue 需可拷贝，Memoizer 还要求可默认构造；
//    * 过期判定与 LruTtlCache 一致：expiresAtMs 非 0 且 nowMs &gt;= expiresAtMs。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../String.h"

#include <utility>

namespace ASL::Caching
{
    // ========================================================================
    //  CacheStatistics
    // ========================================================================
    /// <summary>
    /// 缓存命中 / 未命中 / 淘汰 / 过期 / 失效的累计计数，以及由此算出的命中率。
    /// 各缓存的 Stats() 返回该结构的快照。
    /// </summary>
    struct CacheStatistics
    {
        /// <summary>TryGet 命中有效条目的次数。</summary>
        UInt64 Hits = 0;
        /// <summary>TryGet 时键不存在的次数（过期不计入此项）。</summary>
        UInt64 Misses = 0;
        /// <summary>因超出容量而被淘汰的条目数。</summary>
        UInt64 Evictions = 0;
        /// <summary>因 TTL 到期而被删除的条目数。</summary>
        UInt64 Expirations = 0;
        /// <summary>Remove 成功删除的条目数。</summary>
        UInt64 Invalidations = 0;

        /// <summary>
        /// 命中率 = Hits / (Hits + Misses)；两次读取都为 0 时返回 0.0。
        /// 过期与主动失效不进入分母，以免让"键不存在"的含义变得模糊。
        /// </summary>
        /// <returns>0.0 到 1.0 之间的命中率。</returns>
        [[nodiscard]] double HitRate() const noexcept
        {
            const UInt64 total = Hits + Misses;
            if (total == 0)
            {
                return 0.0;
            }
            return static_cast<double>(Hits) / static_cast<double>(total);
        }

        /// <summary>把全部计数与命中率拼成可读文本，便于日志与测试断言。</summary>
        /// <returns>形如 "CacheStatistics{Hits=.. Misses=.. Evictions=.. Expirations=.. Invalidations=.. HitRate=..}" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder builder;
            builder.Append("CacheStatistics{Hits=")
                   .Append(Hits)
                   .Append(" Misses=")
                   .Append(Misses)
                   .Append(" Evictions=")
                   .Append(Evictions)
                   .Append(" Expirations=")
                   .Append(Expirations)
                   .Append(" Invalidations=")
                   .Append(Invalidations)
                   .Append(" HitRate=")
                   .Append(HitRate())
                   .Append("}");
            return builder.ToStringMove();
        }
    };

    // ========================================================================
    //  LruCache
    // ========================================================================
    /// <summary>
    /// 定容量的最近最少使用缓存。命中把条目搬到 MRU 端，超容量时淘汰 LRU 端。
    /// 内部用 Dictionary 定位、List 记录顺序，容量上限构造后不再改变。
    /// </summary>
    /// <typeparam name="TKey">键类型，需可拷贝且支持 operator== 与 ASL::Hash。</typeparam>
    /// <typeparam name="TValue">值类型，需可拷贝。</typeparam>
    template <typename TKey, typename TValue>
    class LruCache final
    {
    private:
        /// <summary>键到值的索引；命中判定不依赖顺序表。</summary>
        Collections::Dictionary<TKey, TValue> values;
        /// <summary>使用顺序：首元素为 MRU，末元素为 LRU。</summary>
        Collections::List<TKey> order;
        /// <summary>最大条目数；0 表示禁止写入。</summary>
        SizeType capacity;
        /// <summary>累计统计快照。</summary>
        CacheStatistics stats;

        /// <summary>把已存在的键搬到 MRU 端；键不在表中或已在 MRU 端时不做任何事。</summary>
        /// <param name="key">需要刷新位置的键。</param>
        /// <remarks>List::IndexOf / RemoveAt / Insert 均为 O(n)。</remarks>
        void Touch(const TKey& key)
        {
            const Int32 index = order.IndexOf(key);
            if (index <= 0)
            {
                return;
            }
            const TKey moved = order[static_cast<SizeType>(index)];
            order.RemoveAt(index);
            order.Insert(0, moved);
        }

    public:
        /// <summary>构造 LRU 缓存。</summary>
        /// <param name="capacity">最大条目数；传 0 时 Put 全部丢弃，读永远未命中。</param>
        explicit LruCache(SizeType capacity)
            : capacity(capacity)
        {
        }

        /// <summary>尝试读取并把命中项移到 MRU 端。</summary>
        /// <param name="key">要查找的键。</param>
        /// <param name="out">命中时写入值的引用；未命中时保持原样。</param>
        /// <returns>键存在返回 true 并计一次 Hits；否则返回 false 并计一次 Misses。</returns>
        [[nodiscard]] bool TryGet(const TKey& key, TValue& out)
        {
            TValue* found = values.TryGetValue(key);
            if (found == nullptr)
            {
                ++stats.Misses;
                return false;
            }
            out = *found;
            ++stats.Hits;
            Touch(key);
            return true;
        }

        /// <summary>写入或更新条目；已存在时只改值并刷新 MRU 位置，频率语义不涉及本类。</summary>
        /// <param name="key">要写入的键。</param>
        /// <param name="value">要写入的值（拷贝）。</param>
        /// <remarks>超容量时淘汰 order 末端的键并计一次 Evictions；capacity 为 0 时直接返回。</remarks>
        void Put(const TKey& key, const TValue& value)
        {
            if (capacity == 0)
            {
                return;
            }

            if (values.Contains(key))
            {
                values.SetItem(key, value);
                Touch(key);
                return;
            }

            if (values.Count() >= capacity)
            {
                const TKey victim = order.Back();
                values.Erase(victim);
                order.PopBack();
                ++stats.Evictions;
            }

            values.Insert(key, value);
            order.Insert(0, key);
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">要删除的键。</param>
        /// <returns>确实删除了一条返回 true 并计一次 Invalidations；否则返回 false。</returns>
        bool Remove(const TKey& key)
        {
            if (values.Erase(key) == 0)
            {
                return false;
            }
            order.Remove(key);
            ++stats.Invalidations;
            return true;
        }

        /// <summary>清空全部条目；容量与累计统计保持不变。</summary>
        void Clear()
        {
            values.Clear();
            order.Clear();
        }

        /// <summary>返回当前条目数。</summary>
        /// <returns>缓存中的键数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return values.Count();
        }

        /// <summary>判断键是否存在；不刷新 MRU 位置，也不影响统计。</summary>
        /// <param name="key">要查询的键。</param>
        /// <returns>存在返回 true，否则返回 false。</returns>
        [[nodiscard]] bool Contains(const TKey& key) const
        {
            return values.Contains(key);
        }

        /// <summary>取累计统计的快照。</summary>
        /// <returns>统计结构的副本。</returns>
        [[nodiscard]] CacheStatistics Stats() const noexcept
        {
            return stats;
        }
    };

    // ========================================================================
    //  LfuCache
    // ========================================================================
    /// <summary>
    /// 定容量的最不经常使用缓存。每次命中把频率加一；淘汰时选频率最低者，
    /// 频率相同选最早插入者。内部用 Dictionary 存元数据、自增序号记录插入先后。
    /// </summary>
    /// <typeparam name="TKey">键类型，需可拷贝且支持 operator== 与 ASL::Hash。</typeparam>
    /// <typeparam name="TValue">值类型，需可拷贝。</typeparam>
    template <typename TKey, typename TValue>
    class LfuCache final
    {
    private:
        /// <summary>单条记录：值、访问频率与插入序号。</summary>
        struct Entry
        {
            /// <summary>缓存的值。</summary>
            TValue value;
            /// <summary>命中次数；新插入条目从 1 开始。</summary>
            UInt64 frequency;
            /// <summary>单调递增的插入序号，用于频率相同时的比较。</summary>
            UInt64 sequence;
        };

        /// <summary>键到元数据的索引。</summary>
        Collections::Dictionary<TKey, Entry> values;
        /// <summary>最大条目数；0 表示禁止写入。</summary>
        SizeType capacity;
        /// <summary>已分配的插入序号；每插入一个新键自增一次。</summary>
        UInt64 nextSequence;
        /// <summary>累计统计快照。</summary>
        CacheStatistics stats;

        /// <summary>扫描全表选出淘汰目标：频率最低优先，相同频率则插入序号最小（最早插入）优先。</summary>
        /// <returns>待淘汰记录的地址；表为空时返回 nullptr。</returns>
        /// <remarks>全表扫描为 O(n)；返回的指针只在下一次修改字典前有效。</remarks>
        [[nodiscard]] const Entry* SelectVictim(const TKey*& victimKey) const noexcept
        {
            const Entry* best = nullptr;
            for (const auto& pair : values)
            {
                const Entry& candidate = pair.Second;
                if (best == nullptr ||
                    candidate.frequency < best->frequency ||
                    (candidate.frequency == best->frequency && candidate.sequence < best->sequence))
                {
                    best = &candidate;
                    victimKey = &pair.First;
                }
            }
            return best;
        }

    public:
        /// <summary>构造 LFU 缓存。</summary>
        /// <param name="capacity">最大条目数；传 0 时 Put 全部丢弃，读永远未命中。</param>
        explicit LfuCache(SizeType capacity)
            : capacity(capacity)
            , nextSequence(0)
        {
        }

        /// <summary>读取值并使该条目的访问频率加一。</summary>
        /// <param name="key">要查找的键。</param>
        /// <param name="out">命中时写入值的引用；未命中时保持原样。</param>
        /// <returns>键存在返回 true 并计一次 Hits；否则返回 false 并计一次 Misses。</returns>
        [[nodiscard]] bool TryGet(const TKey& key, TValue& out)
        {
            Entry* found = values.TryGetValue(key);
            if (found == nullptr)
            {
                ++stats.Misses;
                return false;
            }
            out = found->value;
            ++found->frequency;
            ++stats.Hits;
            return true;
        }

        /// <summary>写入或更新条目；更新已有键时保留其频率与插入序号。</summary>
        /// <param name="key">要写入的键。</param>
        /// <param name="value">要写入的值（拷贝）。</param>
        /// <remarks>超容量时调用 SelectVictim 淘汰并计一次 Evictions；capacity 为 0 时直接返回。</remarks>
        void Put(const TKey& key, const TValue& value)
        {
            if (capacity == 0)
            {
                return;
            }

            Entry* existing = values.TryGetValue(key);
            if (existing != nullptr)
            {
                existing->value = value;
                return;
            }

            if (values.Count() >= capacity)
            {
                const TKey* victimKey = nullptr;
                if (SelectVictim(victimKey) != nullptr && victimKey != nullptr)
                {
                    values.Erase(*victimKey);
                    ++stats.Evictions;
                }
            }

            values.Insert(key, Entry{value, 1, ++nextSequence});
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">要删除的键。</param>
        /// <returns>确实删除了一条返回 true 并计一次 Invalidations；否则返回 false。</returns>
        bool Remove(const TKey& key)
        {
            if (values.Erase(key) == 0)
            {
                return false;
            }
            ++stats.Invalidations;
            return true;
        }

        /// <summary>清空全部条目；容量、序号与累计统计保持不变。</summary>
        void Clear()
        {
            values.Clear();
        }

        /// <summary>返回当前条目数。</summary>
        /// <returns>缓存中的键数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return values.Count();
        }

        /// <summary>判断键是否存在；不增加频率，也不影响统计。</summary>
        /// <param name="key">要查询的键。</param>
        /// <returns>存在返回 true，否则返回 false。</returns>
        [[nodiscard]] bool Contains(const TKey& key) const
        {
            return values.Contains(key);
        }

        /// <summary>取累计统计的快照。</summary>
        /// <returns>统计结构的副本。</returns>
        [[nodiscard]] CacheStatistics Stats() const noexcept
        {
            return stats;
        }
    };

    // ========================================================================
    //  TtlCache
    // ========================================================================
    /// <summary>
    /// 不设容量上限、按调用方注入的时刻判定过期的缓存。支持固定过期与滑动过期，
    /// 过期条目在读取路径上立即删除并计入 Expirations；也可显式批量 PurgeExpired。
    /// </summary>
    /// <typeparam name="TKey">键类型，需可拷贝且支持 operator== 与 ASL::Hash。</typeparam>
    /// <typeparam name="TValue">值类型，需可拷贝。</typeparam>
    template <typename TKey, typename TValue>
    class TtlCache final
    {
    private:
        /// <summary>单条记录：值、绝对到期时刻、TTL 与是否滑动过期。</summary>
        struct Entry
        {
            /// <summary>缓存的值。</summary>
            TValue value;
            /// <summary>绝对到期时刻（毫秒）；0 表示永不过期。</summary>
            Int64 expiresAtMs;
            /// <summary>设置时的 TTL（毫秒）；&lt;= 0 表示永不过期。</summary>
            Int64 ttlMs;
            /// <summary>命中时是否把到期时刻推迟到 nowMs + ttlMs。</summary>
            bool sliding;
        };

        /// <summary>键到记录的索引。</summary>
        Collections::Dictionary<TKey, Entry> entries;
        /// <summary>累计统计快照。</summary>
        CacheStatistics stats;

        /// <summary>计算到期时刻并对加法做饱和处理，避免 nowMs + ttlMs 溢出。</summary>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <param name="ttlMs">存活期（毫秒）。</param>
        /// <returns>绝对到期时刻；ttlMs &lt;= 0 时返回 0 表示永不过期。</returns>
        [[nodiscard]] static Int64 ResolveDeadline(Int64 nowMs, Int64 ttlMs) noexcept
        {
            if (ttlMs <= 0)
            {
                return 0;
            }
            const Int64 maximum = NumericLimits::MaxValue<Int64>();
            if (nowMs > maximum - ttlMs)
            {
                return maximum;
            }
            return nowMs + ttlMs;
        }

        /// <summary>判断记录是否已到期。</summary>
        /// <param name="entry">待判定的记录。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>到期返回 true；永不过期的记录总是返回 false。</returns>
        [[nodiscard]] static bool IsExpired(const Entry& entry, Int64 nowMs) noexcept
        {
            return entry.expiresAtMs != 0 && nowMs >= entry.expiresAtMs;
        }

    public:
        /// <summary>写入或覆盖一条带 TTL 的记录；同名键覆盖时不重置其它键的状态。</summary>
        /// <param name="key">要写入的键。</param>
        /// <param name="value">要写入的值（拷贝）。</param>
        /// <param name="ttlMs">存活期（毫秒）；&lt;= 0 表示永不过期。</param>
        /// <param name="sliding">为 true 时每次命中把到期时刻推迟到 nowMs + ttlMs。</param>
        /// <remarks>本方法不接收 nowMs：首次 TryGet 或 PurgeExpired 的 nowMs 会被当作起点，
        /// 按 ttlMs 锚定绝对到期时刻；ttlMs &lt;= 0 时条目永不过期。</remarks>
        void Set(const TKey& key, const TValue& value, Int64 ttlMs, bool sliding = false)
        {
            entries.InsertOrAssign(key, Entry{value, 0, ttlMs, sliding && ttlMs > 0});
        }

        /// <summary>读取值；若记录已到期则立即删除并计一次 Expirations。</summary>
        /// <param name="key">要查找的键。</param>
        /// <param name="out">命中时写入值的引用；未命中或过期时保持原样。</param>
        /// <param name="nowMs">由调用方注入的当前时刻（毫秒）。</param>
        /// <returns>命中且未过期返回 true 并计一次 Hits；键不存在计 Misses，过期只计 Expirations，两者都返回 false。</returns>
        [[nodiscard]] bool TryGet(const TKey& key, TValue& out, Int64 nowMs)
        {
            Entry* found = entries.TryGetValue(key);
            if (found == nullptr)
            {
                ++stats.Misses;
                return false;
            }

            // 首次读取才把绝对到期时刻落定：Set 不接收 nowMs，避免两套时间基准混用。
            if (found->expiresAtMs == 0 && found->ttlMs > 0)
            {
                found->expiresAtMs = ResolveDeadline(nowMs, found->ttlMs);
            }

            if (IsExpired(*found, nowMs))
            {
                entries.Erase(key);
                ++stats.Expirations;
                return false;
            }

            out = found->value;
            ++stats.Hits;
            if (found->sliding)
            {
                found->expiresAtMs = ResolveDeadline(nowMs, found->ttlMs);
            }
            return true;
        }

        /// <summary>扫描全表删除所有到期记录，每条各计一次 Expirations。</summary>
        /// <param name="nowMs">由调用方注入的当前时刻（毫秒）。</param>
        /// <remarks>先收集键再删除，避免遍历中修改字典导致迭代器失效；全表扫描为 O(n)。</remarks>
        void PurgeExpired(Int64 nowMs)
        {
            Collections::List<TKey> expired;
            for (auto& pair : entries)
            {
                Entry& entry = pair.Second;
                // 与 TryGet 同一套锚定规则：未读取过的条目以本次 nowMs 为起点。
                if (entry.expiresAtMs == 0 && entry.ttlMs > 0)
                {
                    entry.expiresAtMs = ResolveDeadline(nowMs, entry.ttlMs);
                }
                if (entry.expiresAtMs != 0 && nowMs >= entry.expiresAtMs)
                {
                    expired.PushBack(pair.First);
                }
            }
            for (const TKey& key : expired)
            {
                entries.Erase(key);
                ++stats.Expirations;
            }
        }

        /// <summary>删除指定键，无论其是否到期。</summary>
        /// <param name="key">要删除的键。</param>
        /// <returns>确实删除了一条返回 true 并计一次 Invalidations；否则返回 false。</returns>
        bool Remove(const TKey& key)
        {
            if (entries.Erase(key) == 0)
            {
                return false;
            }
            ++stats.Invalidations;
            return true;
        }

        /// <summary>清空全部记录；累计统计保持不变。</summary>
        void Clear()
        {
            entries.Clear();
        }

        /// <summary>返回当前记录数（含尚未清理的到期记录）。</summary>
        /// <returns>缓存中的键数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries.Count();
        }

        /// <summary>取累计统计的快照。</summary>
        /// <returns>统计结构的副本。</returns>
        [[nodiscard]] CacheStatistics Stats() const noexcept
        {
            return stats;
        }
    };

    // ========================================================================
    //  Memoizer
    // ========================================================================
    /// <summary>
    /// 记忆化包装器：命中直接返回缓存值，未命中调用注入的计算委托并把结果写入内部 LRU。
    /// 计算函数只由调用方提供，本类不负责其失败语义；空委托时返回 TValue 默认值。
    /// </summary>
    /// <typeparam name="TKey">键类型，需可拷贝且支持 operator== 与 ASL::Hash。</typeparam>
    /// <typeparam name="TValue">值类型，需可拷贝且可默认构造。</typeparam>
    template <typename TKey, typename TValue>
    class Memoizer final
    {
    private:
        /// <summary>未命中时调用的计算函数。</summary>
        Delegate<TValue(const TKey&)> compute;
        /// <summary>真正存放结果的 LRU 缓存。</summary>
        LruCache<TKey, TValue> cache;

    public:
        /// <summary>构造记忆化包装器。</summary>
        /// <param name="compute">未命中时调用的计算委托。</param>
        /// <param name="capacity">内部 LRU 的容量；0 表示每次都重新计算。</param>
        explicit Memoizer(Delegate<TValue(const TKey&)> compute, SizeType capacity = 128)
            : compute(std::move(compute))
            , cache(capacity)
        {
        }

        /// <summary>取值：命中返回缓存副本，未命中调用计算函数并写入缓存。</summary>
        /// <param name="key">要取值的键。</param>
        /// <returns>对应的值；计算委托为空时返回 TValue 默认值。</returns>
        [[nodiscard]] TValue Get(const TKey& key)
        {
            TValue value{};
            if (cache.TryGet(key, value))
            {
                return value;
            }
            if (compute)
            {
                value = compute(key);
                cache.Put(key, value);
            }
            return value;
        }

        /// <summary>返回当前缓存条目数。</summary>
        /// <returns>已记住的键数量。</returns>
        [[nodiscard]] SizeType CachedCount() const noexcept
        {
            return cache.Count();
        }

        /// <summary>取内部 LRU 的累计统计快照。</summary>
        /// <returns>统计结构的副本。</returns>
        [[nodiscard]] CacheStatistics Stats() const
        {
            return cache.Stats();
        }

        /// <summary>清空已记住的全部结果，不影响计算委托与统计。</summary>
        void Clear()
        {
            cache.Clear();
        }
    };

    // ========================================================================
    //  CachePolicy
    // ========================================================================
    /// <summary>
    /// 纯配置描述对象：以链式调用收集容量、TTL、滑动过期与最大权重，
    /// 只提供只读访问器，由调用方自行把字段套用到具体缓存，不参与缓存构造。
    /// </summary>
    class CachePolicy final
    {
    private:
        /// <summary>期望容量；0 表示未设置。</summary>
        SizeType capacity = 0;
        /// <summary>期望 TTL（毫秒）；&lt;= 0 表示不过期。</summary>
        Int64 ttlMs = 0;
        /// <summary>是否启用滑动过期。</summary>
        bool sliding = false;
        /// <summary>最大权重；0 表示未设置。</summary>
        UInt64 maxWeight = 0;

    public:
        /// <summary>设置期望容量。</summary>
        /// <param name="value">最大条目数；0 表示未设置。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        CachePolicy& WithCapacity(SizeType value) noexcept
        {
            capacity = value;
            return *this;
        }

        /// <summary>设置存活期。</summary>
        /// <param name="ms">TTL 毫秒数；&lt;= 0 表示不过期。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        CachePolicy& WithTtl(Int64 ms) noexcept
        {
            ttlMs = ms;
            return *this;
        }

        /// <summary>设置是否启用滑动过期。</summary>
        /// <param name="value">true 表示每次命中刷新到期时刻。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        CachePolicy& WithSlidingExpiration(bool value) noexcept
        {
            sliding = value;
            return *this;
        }

        /// <summary>设置最大权重。</summary>
        /// <param name="value">权重上限；0 表示未设置。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        CachePolicy& WithMaxWeight(UInt64 value) noexcept
        {
            maxWeight = value;
            return *this;
        }

        /// <summary>读取期望容量。</summary>
        /// <returns>条目数上限；未设置为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacity;
        }

        /// <summary>读取存活期。</summary>
        /// <returns>TTL 毫秒数；&lt;= 0 表示不过期。</returns>
        [[nodiscard]] Int64 TtlMs() const noexcept
        {
            return ttlMs;
        }

        /// <summary>读取滑动过期开关。</summary>
        /// <returns>启用返回 true，否则返回 false。</returns>
        [[nodiscard]] bool Sliding() const noexcept
        {
            return sliding;
        }

        /// <summary>读取最大权重。</summary>
        /// <returns>权重上限；未设置为 0。</returns>
        [[nodiscard]] UInt64 MaxWeight() const noexcept
        {
            return maxWeight;
        }

        /// <summary>把全部配置字段拼成可读文本。</summary>
        /// <returns>形如 "CachePolicy{Capacity=.. TtlMs=.. Sliding=.. MaxWeight=..}" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder builder;
            builder.Append("CachePolicy{Capacity=")
                   .Append(static_cast<UInt64>(capacity))
                   .Append(" TtlMs=")
                   .Append(ttlMs)
                   .Append(" Sliding=")
                   .Append(sliding ? "true" : "false")
                   .Append(" MaxWeight=")
                   .Append(maxWeight)
                   .Append("}");
            return builder.ToStringMove();
        }
    };
}  // namespace ASL::Caching
