#pragma once

// ============================================================================
//  ASL/Net/DnsCache.h
//  DNS 解析结果的进程内缓存（host -> 地址列表）
//
//  设计要点
//  --------------------------------------------------------------------------
//    * host 大小写不敏感：哈希与相等判定都走
//      ASL::StringComparer::OrdinalIgnoreCase（ASCII 大小写折叠），与 DNS
//      域名本身的大小写不敏感语义一致；
//    * 绝对过期：ExpiresAtMs = Put 时刻 + TTL；nowMs >= ExpiresAtMs 即过期，
//      TTL <= 0 时令 ExpiresAtMs = nowMs，表示立即过期；
//    * 惰性过期：TryGet / Contains 遇到过期项只返回 false，不修改容器；
//      过期项由 PurgeExpired 显式清理，Count 包含尚未清理的过期项；
//    * 空地址列表会被正常缓存，表示"已查询过但没有可用地址"（NXDOMAIN），
//      后续查询命中缓存而不是反复发起解析；
//    * header-only、自包含：只依赖 ASL 基础头，可单独 include。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/StringComparison.h"
#include "../Core/Types.h"
#include "../String.h"

#include <limits>
#include <utility>

namespace ASL::Net
{
    /// <summary>DNS 缓存中的一条记录：地址列表加上绝对过期时刻</summary>
    struct DnsCacheEntry final
    {
        /// <summary>解析出的地址列表；为空表示 NXDOMAIN（已查询但域名没有可用地址）</summary>
        Collections::List<String> Addresses;

        /// <summary>绝对过期时刻（毫秒，与 Put 的 nowMs 同一时间基准）；nowMs &gt;= 本值时条目已过期</summary>
        Int64 ExpiresAtMs = 0;
    };

    namespace Implementation
    {
        /// <summary>host 哈希策略：按 OrdinalIgnoreCase 折叠 ASCII 大小写，与 DnsHostEqual 配套</summary>
        struct DnsHostHash final
        {
            /// <summary>计算 host 的大小写不敏感哈希值</summary>
            /// <param name="host">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] UInt64 operator()(const String& host) const noexcept
            {
                return static_cast<UInt64>(StringComparer::OrdinalIgnoreCase().GetHashCode(host));
            }
        };

        /// <summary>host 相等策略：OrdinalIgnoreCase（ASCII 大小写折叠）</summary>
        struct DnsHostEqual final
        {
            /// <summary>判断两个 host 是否大小写不敏感地相等</summary>
            /// <param name="left">其类型与用途由方法签名决定。</param>
            /// <param name="right">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] bool operator()(const String& left, const String& right) const noexcept
            {
                return StringComparer::OrdinalIgnoreCase().Equals(left, right);
            }
        };
    }  // namespace Implementation

    /// <summary>DNS 解析结果的缓存容器；非线程安全，多线程使用需外部同步</summary>
    class DnsCache final
    {
    private:
        /// <summary>字段 <c>DefaultTtlValueMs</c>：默认生存时间 60000ms</summary>
        static constexpr Int64 DefaultTtlValueMs = 60000;

        /// <summary>字段 <c>entries</c>：host 到缓存记录的映射（大小写不敏感）</summary>
        Collections::Dictionary<String, DnsCacheEntry,
                                 Implementation::DnsHostHash,
                                 Implementation::DnsHostEqual> entries;

        /// <summary>字段 <c>ttlMs</c>：本缓存的生存时间</summary>
        Int64 ttlMs = DefaultTtlValueMs;

        /// <summary>计算过期时刻：TTL&lt;=0 时直接返回 nowMs；否则用饱和加法避免 Int64 溢出</summary>
        /// <param name="nowMs">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 ComputeExpiresAt(Int64 nowMs) const noexcept
        {
            if (ttlMs <= 0)
            {
                return nowMs;
            }
            constexpr Int64 maxValue = (std::numeric_limits<Int64>::max)();
            if (nowMs > maxValue - ttlMs)
            {
                return maxValue;
            }
            return nowMs + ttlMs;
        }

    public:
        /// <summary>以默认 TTL（60000ms）构造空缓存</summary>
        DnsCache() noexcept = default;

        /// <summary>以指定 TTL 构造空缓存</summary>
        /// <remarks>TTL &lt;= 0 表示条目立即过期；正数 TTL 按饱和加法计算过期时刻。</remarks>
        /// <param name="ttlValueMs">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DnsCache(Int64 ttlValueMs) noexcept
            : ttlMs(ttlValueMs)
        {}

        /// <summary>写入或覆盖一个 host 的解析结果</summary>
        /// <remarks>空地址列表也会被缓存：它表示"已查询过但没有可用地址"（NXDOMAIN）语义，后续查询会命中缓存而非重新解析。host 按 OrdinalIgnoreCase 作为键，因此 "WWW.Example.COM" 与 "www.example.com" 是同一条记录。</remarks>
        /// <param name="host">其类型与用途由方法签名决定。</param>
        /// <param name="addresses">其类型与用途由方法签名决定。</param>
        /// <param name="nowMs">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Put(StringView host, const Collections::List<String>& addresses, Int64 nowMs)
        {
            DnsCacheEntry entry;
            entry.Addresses = addresses;
            entry.ExpiresAtMs = ComputeExpiresAt(nowMs);
            (void)entries.InsertOrAssign(String(host), std::move(entry));
        }

        /// <summary>写入或覆盖一个 host 的解析结果（地址列表按移动语义接管）</summary>
        /// <remarks>与 <see cref="Put"/> 语义一致，但不再复制地址列表：调用方
        /// 不再使用 addresses 时优先用本重载，可少一次全列表深拷贝。host 大小写不敏感。</remarks>
        /// <param name="host">要写入的主机名。</param>
        /// <param name="addresses">解析出的地址列表（内容被移动接管）。</param>
        /// <param name="nowMs">当前时刻（毫秒，与 TryGet 的 nowMs 同一时间基准）。</param>
        void Put(StringView host, Collections::List<String>&& addresses, Int64 nowMs)
        {
            DnsCacheEntry entry;
            entry.Addresses = std::move(addresses);
            entry.ExpiresAtMs = ComputeExpiresAt(nowMs);
            (void)entries.InsertOrAssign(String(host), std::move(entry));
        }

        /// <summary>尝试读取未过期的解析结果；过期项返回 false，但不会从缓存中移除</summary>
        /// <remarks>未命中（不存在或已过期）时不修改 addresses；命中时其内容被整体覆盖。host 大小写不敏感。</remarks>
        /// <param name="host">其类型与用途由方法签名决定。</param>
        /// <param name="addresses">其类型与用途由方法签名决定。</param>
        /// <param name="nowMs">其类型与用途由方法签名决定。</param>
        /// <returns>存在且未过期返回 true，否则返回 false。</returns>
        [[nodiscard]] bool TryGet(StringView host, Collections::List<String>& addresses, Int64 nowMs) const
        {
            const DnsCacheEntry* entry = entries.TryGetValue(String(host));
            if (entry == nullptr || nowMs >= entry->ExpiresAtMs)
            {
                return false;
            }
            addresses = entry->Addresses;
            return true;
        }

        /// <summary>缓存中是否存在该 host 的未过期记录；不修改缓存内容</summary>
        /// <param name="host">其类型与用途由方法签名决定。</param>
        /// <param name="nowMs">其类型与用途由方法签名决定。</param>
        /// <returns>存在且未过期返回 true，否则返回 false。</returns>
        [[nodiscard]] bool Contains(StringView host, Int64 nowMs) const
        {
            const DnsCacheEntry* entry = entries.TryGetValue(String(host));
            return entry != nullptr && nowMs < entry->ExpiresAtMs;
        }

        /// <summary>尝试只读访问未过期的解析结果（零拷贝）</summary>
        /// <remarks>命中返回缓存内地址列表的常量指针（下一次 Put/PurgeExpired/Clear
        /// 之前有效）；未命中或已过期返回 nullptr。适合只读消费场景，可免去
        /// <see cref="TryGet"/> 的整列表深拷贝。host 大小写不敏感。</remarks>
        /// <param name="host">要查询的主机名。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>地址列表指针；未命中返回 nullptr。</returns>
        [[nodiscard]] const Collections::List<String>* TryGetRef(StringView host,
                                                                 Int64 nowMs) const
        {
            const DnsCacheEntry* entry = entries.TryGetValue(String(host));
            if (entry == nullptr || nowMs >= entry->ExpiresAtMs)
            {
                return nullptr;
            }
            return &entry->Addresses;
        }

        /// <summary>缓存条目数，包含尚未被 PurgeExpired 清理的过期项</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries.Count();
        }

        /// <summary>清理所有已过期条目（nowMs &gt;= ExpiresAtMs）</summary>
        /// <param name="nowMs">其类型与用途由方法签名决定。</param>
        /// <returns>实际移除的条目数。</returns>
        SizeType PurgeExpired(Int64 nowMs)
        {
            // 先把待删的 host 收集出来，避免遍历过程中 Erase 使迭代器失效。
            Collections::List<String> expiredHosts;
            for (auto it = entries.Begin(); it != entries.End(); ++it)
            {
                if (nowMs >= it->Second.ExpiresAtMs)
                {
                    expiredHosts.Add(it->First);
                }
            }

            SizeType removed = 0;
            for (SizeType i = 0; i < expiredHosts.Count(); ++i)
            {
                removed += entries.Erase(expiredHosts[i]);
            }
            return removed;
        }

        /// <summary>清空全部条目（含未过期条目）</summary>
        void Clear() noexcept
        {
            entries.Clear();
        }
    };
}  // namespace ASL::Net
