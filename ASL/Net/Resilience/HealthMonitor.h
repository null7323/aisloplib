#pragma once

// ============================================================================
//  ASL/Net/Resilience/HealthMonitor.h
//  端点健康监视：连续失败自动摘除，连续成功自动恢复
//
//  分工说明
//  --------------------------------------------------------------------------
//  Timers / Threading 里的 CircuitBreaker 是"单个远端的调用闸门"；
//  HealthMonitor 是"端点集合的可用性视图"（决定哪些端点继续参与流量分配）。
//  典型组合：HealthMonitor 摘除坏端点 -> 客户端只在健康集合中选择目标。
//
//  非线程安全：多线程使用需外部同步。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"

namespace ASL::Net::Resilience
{
    /// <summary>单个端点的健康档案。</summary>
    struct EndpointHealth final
    {
        /// <summary>端点标识（如 "10.0.0.1:8080"）。</summary>
        String endpoint;
        /// <summary>当前连续失败次数。</summary>
        UInt32 consecutiveFailures = 0;
        /// <summary>当前连续成功次数（恢复计数）。</summary>
        UInt32 consecutiveSuccesses = 0;
        /// <summary>当前是否参与流量分配。</summary>
        bool healthy = true;
        /// <summary>累计成功次数。</summary>
        UInt64 totalSuccesses = 0;
        /// <summary>累计失败次数。</summary>
        UInt64 totalFailures = 0;
    };

    /// <summary>端点健康监视器：按连续成败自动摘除与恢复端点。</summary>
    class HealthMonitor final
    {
    public:
        /// <summary>以默认参数构造：连续失败 3 次摘除，连续成功 2 次恢复。</summary>
        HealthMonitor() noexcept = default;

        /// <summary>构造健康监视器。</summary>
        /// <param name="failureThreshold">连续失败摘除阈值（至少 1）。</param>
        /// <param name="recoveryThreshold">连续成功恢复阈值（至少 1）。</param>
        HealthMonitor(UInt32 failureThreshold, UInt32 recoveryThreshold) noexcept
            : failureThreshold_(failureThreshold < 1u ? 1u : failureThreshold)
            , recoveryThreshold_(recoveryThreshold < 1u ? 1u : recoveryThreshold)
        {}

        /// <summary>登记一个端点（重复登记忽略）。</summary>
        /// <param name="endpoint">端点标识。</param>
        /// <returns>登记成功返回 true；已存在返回 false。</returns>
        bool Register(const String& endpoint)
        {
            if (endpoint.IsEmpty() || FindIndex(endpoint) != InvalidIndex)
            {
                return false;
            }
            EndpointHealth health;
            health.endpoint = endpoint;
            entries_.Add(std::move(health));
            return true;
        }

        /// <summary>注销一个端点。</summary>
        /// <param name="endpoint">端点标识。</param>
        /// <returns>存在并移除返回 true。</returns>
        bool Unregister(const String& endpoint)
        {
            const SizeType index = FindIndex(endpoint);
            if (index == InvalidIndex)
            {
                return false;
            }
            entries_.RemoveAt(index);
            return true;
        }

        /// <summary>记录一次成功；恢复计数达到阈值时自动上线。</summary>
        /// <param name="endpoint">端点标识；未登记时自动登记。</param>
        void RecordSuccess(const String& endpoint)
        {
            EndpointHealth* entry = FindOrCreate(endpoint);
            ++entry->totalSuccesses;
            entry->consecutiveFailures = 0;
            ++entry->consecutiveSuccesses;
            if (!entry->healthy && entry->consecutiveSuccesses >= recoveryThreshold_)
            {
                entry->healthy = true;
                entry->consecutiveSuccesses = 0;
            }
        }

        /// <summary>记录一次失败；失败计数达到阈值时自动摘除。</summary>
        /// <param name="endpoint">端点标识；未登记时自动登记。</param>
        void RecordFailure(const String& endpoint)
        {
            EndpointHealth* entry = FindOrCreate(endpoint);
            ++entry->totalFailures;
            entry->consecutiveSuccesses = 0;
            ++entry->consecutiveFailures;
            if (entry->healthy && entry->consecutiveFailures >= failureThreshold_)
            {
                entry->healthy = false;
                entry->consecutiveFailures = 0;
            }
        }

        /// <summary>判断端点当前是否健康（未登记视为健康）。</summary>
        /// <param name="endpoint">端点标识。</param>
        /// <returns>参与流量分配返回 true。</returns>
        [[nodiscard]] bool IsHealthy(const String& endpoint) const noexcept
        {
            const SizeType index = FindIndex(endpoint);
            return index == InvalidIndex || entries_[index].healthy;
        }

        /// <summary>导出当前健康的端点列表。</summary>
        /// <returns>健康端点标识列表。</returns>
        [[nodiscard]] Collections::List<String> HealthyEndpoints() const
        {
            Collections::List<String> result;
            for (const EndpointHealth& entry : entries_)
            {
                if (entry.healthy)
                {
                    result.Add(entry.endpoint);
                }
            }
            return result;
        }

        /// <summary>取得某端点的健康档案。</summary>
        /// <param name="endpoint">端点标识。</param>
        /// <returns>档案指针；未登记返回 nullptr。</returns>
        [[nodiscard]] const EndpointHealth* Describe(const String& endpoint) const noexcept
        {
            const SizeType index = FindIndex(endpoint);
            return index == InvalidIndex ? nullptr : &entries_[index];
        }

        /// <summary>取得已登记端点数。</summary>
        /// <returns>端点数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.Count(); }

        /// <summary>复位全部端点为健康并清零计数。</summary>
        void Reset() noexcept
        {
            for (EndpointHealth& entry : entries_)
            {
                entry.consecutiveFailures = 0;
                entry.consecutiveSuccesses = 0;
                entry.healthy = true;
            }
        }

    private:
        /// <summary>按标识查找端点下标。</summary>
        /// <param name="endpoint">端点标识。</param>
        /// <returns>下标；不存在返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType FindIndex(const String& endpoint) const noexcept
        {
            for (SizeType i = 0; i < entries_.Count(); ++i)
            {
                if (entries_[i].endpoint == endpoint)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

        /// <summary>查找或自动登记端点。</summary>
        /// <param name="endpoint">端点标识。</param>
        /// <returns>端点档案指针。</returns>
        [[nodiscard]] EndpointHealth* FindOrCreate(const String& endpoint)
        {
            const SizeType index = FindIndex(endpoint);
            if (index != InvalidIndex)
            {
                return &entries_[index];
            }
            EndpointHealth health;
            health.endpoint = endpoint;
            entries_.Add(std::move(health));
            return &entries_[entries_.Count() - 1u];
        }

        /// <summary>端点档案列表（保持登记顺序）。</summary>
        Collections::List<EndpointHealth> entries_;
        /// <summary>连续失败摘除阈值。</summary>
        UInt32 failureThreshold_ = 3u;
        /// <summary>连续成功恢复阈值。</summary>
        UInt32 recoveryThreshold_ = 2u;
    };
}  // namespace ASL::Net::Resilience
