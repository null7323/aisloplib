#pragma once

// ============================================================================
//  Extension/HealthCheck.h
//  HealthCheckRegistry —— 健康检查注册 / 执行 / 聚合（ASP.NET HealthChecks 风格）
//
//  语义
//  --------------------------------------------------------------------------
//    * 检查是返回 HealthStatus 或 HealthCheckResult 的无参回调，注册时命名；
//      重名注册返回 false（不覆盖），避免悄悄替换掉生产检查；
//    * 聚合状态取所有条目中**最差**的一个：Unhealthy &gt; Degraded &gt; Healthy；
//    * 单个检查抛异常时不会被吞掉整个报告：该条记为 Unhealthy 并附说明；
//    * 不含时钟、超时、线程与 I/O：需要超时/并发请在外层包装检查回调，
//      本模块只负责注册表与结果聚合，行为完全确定。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Delegate.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <functional>
#include <utility>
#include <vector>

namespace ASL::Diagnostics
{
    /// <summary>健康状态（数值越大越差）。</summary>
    enum class HealthStatus : UInt8
    {
        /// <summary>健康。</summary>
        Healthy = 0,
        /// <summary>降级但仍可用。</summary>
        Degraded = 1,
        /// <summary>不健康。</summary>
        Unhealthy = 2
    };

    /// <summary>单项检查结果。</summary>
    struct HealthCheckResult
    {
        /// <summary>检查名。</summary>
        String Name;
        /// <summary>状态。</summary>
        HealthStatus Status = HealthStatus::Healthy;
        /// <summary>附加说明。</summary>
        String Description;
    };

    /// <summary>整份健康报告。</summary>
    struct HealthReport
    {
        /// <summary>全部检查条目。</summary>
        Collections::List<HealthCheckResult> Entries;
        /// <summary>最差状态。</summary>
        HealthStatus Overall = HealthStatus::Healthy;
        /// <summary>健康条目数。</summary>
        SizeType HealthyCount = 0;
        /// <summary>降级条目数。</summary>
        SizeType DegradedCount = 0;
        /// <summary>不健康条目数。</summary>
        SizeType UnhealthyCount = 0;
    };

    /// <summary>健康检查注册表。</summary>
    class HealthCheckRegistry final
    {
    private:
        /// <summary>内部条目。</summary>
        struct Entry
        {
            /// <summary>检查名。</summary>
            String Name;
            /// <summary>检查回调。</summary>
            Delegate<HealthCheckResult()> Check;
        };

        /// <summary>已注册检查。</summary>
        std::vector<Entry> entries_;

        /// <summary>按名字查找条目下标。</summary>
        /// <param name="name">检查名。</param>
        /// <returns>下标；未找到返回 Count()。</returns>
        [[nodiscard]] SizeType Find(const String& name) const noexcept
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Name == name) { return i; }
            }
            return entries_.size();
        }

        /// <summary>把单项结果并入报告。</summary>
        /// <param name="report">报告。</param>
        /// <param name="result">单项结果。</param>
        static void Accumulate(HealthReport& report, const HealthCheckResult& result)
        {
            report.Entries.Add(result);
            switch (result.Status)
            {
                case HealthStatus::Degraded: ++report.DegradedCount; break;
                case HealthStatus::Unhealthy: ++report.UnhealthyCount; break;
                case HealthStatus::Healthy:
                default: ++report.HealthyCount; break;
            }
            if (static_cast<UInt8>(result.Status) > static_cast<UInt8>(report.Overall))
            {
                report.Overall = result.Status;
            }
        }

    public:
        /// <summary>构造空注册表。</summary>
        HealthCheckRegistry() = default;

        /// <summary>构造一条检查结果（供自定义回调使用）。</summary>
        /// <param name="name">检查名。</param>
        /// <param name="status">状态。</param>
        /// <param name="description">说明。</param>
        /// <returns>结果对象。</returns>
        [[nodiscard]] static HealthCheckResult MakeResult(
            const String& name, HealthStatus status,
            const String& description = String())
        {
            HealthCheckResult result;
            result.Name = name;
            result.Status = status;
            result.Description = description;
            return result;
        }

        /// <summary>注册一个只返回状态的检查。</summary>
        /// <param name="name">检查名。</param>
        /// <param name="check">检查回调。</param>
        /// <returns>重名或空回调时 false。</returns>
        bool Register(const String& name, Delegate<HealthStatus()> check)
        {
            if (!check || Find(name) != entries_.size()) { return false; }
            const String storedName = name;
            return RegisterDetailed(storedName,
                [storedName, check]()
                {
                    return MakeResult(storedName, check());
                });
        }

        /// <summary>注册一个返回完整结果的检查。</summary>
        /// <param name="name">检查名。</param>
        /// <param name="check">检查回调。</param>
        /// <returns>重名或空回调时 false。</returns>
        bool RegisterDetailed(const String& name,
                              Delegate<HealthCheckResult()> check)
        {
            if (!check || Find(name) != entries_.size()) { return false; }
            Entry entry;
            entry.Name = name;
            entry.Check = std::move(check);
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>注销检查。</summary>
        /// <param name="name">检查名。</param>
        /// <returns>确实移除时 true。</returns>
        bool Unregister(const String& name)
        {
            const SizeType index = Find(name);
            if (index == entries_.size()) { return false; }
            entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(index));
            return true;
        }

        /// <summary>已注册检查数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>全部检查名（按注册顺序）。</summary>
        /// <returns>名字列表。</returns>
        [[nodiscard]] Collections::List<String> Names() const
        {
            Collections::List<String> result;
            for (const Entry& entry : entries_) { result.Add(entry.Name); }
            return result;
        }

        /// <summary>执行单个检查。</summary>
        /// <param name="name">检查名。</param>
        /// <param name="result">结果输出。</param>
        /// <returns>找到该检查时 true。</returns>
        [[nodiscard]] bool Run(const String& name, HealthCheckResult& result) const
        {
            const SizeType index = Find(name);
            if (index == entries_.size()) { return false; }
            try
            {
                result = entries_[index].Check();
            }
            catch (...)
            {
                result = MakeResult(name, HealthStatus::Unhealthy,
                                    String("check threw an exception"));
            }
            if (result.Name.IsEmpty()) { result.Name = name; }
            return true;
        }

        /// <summary>执行全部检查并聚合。</summary>
        /// <returns>健康报告。</returns>
        [[nodiscard]] HealthReport RunAll() const
        {
            HealthReport report;
            for (const Entry& entry : entries_)
            {
                HealthCheckResult result;
                try
                {
                    result = entry.Check();
                }
                catch (...)
                {
                    result = MakeResult(entry.Name, HealthStatus::Unhealthy,
                                        String("check threw an exception"));
                }
                if (result.Name.IsEmpty()) { result.Name = entry.Name; }
                Accumulate(report, result);
            }
            return report;
        }

        /// <summary>清空注册表。</summary>
        void Clear() noexcept { entries_.clear(); }
    };
}
