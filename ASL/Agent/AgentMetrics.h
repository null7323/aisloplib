#pragma once

/// <summary>
/// ASL/Agent/AgentMetrics.h —— Agent 运行记录的纯数据统计（header-only）。
/// </summary>
/// <remarks>
/// AgentRunRecord 描述一次运行的精简数值指标；AgentMetrics 跨多次运行聚合这些指标，
/// 便于调优与展示。本模块不取时钟、不发网络、不持有客户端：DurationMs 由调用方传入，
/// 因此全部逻辑都能离线测试。仅依赖 Core/Types.h、Collections/List.h 与 AgentLoop.h。
/// </remarks>

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "AgentLoop.h"

namespace ASL::Agent
{
    /// <summary>
    /// 一次运行的精简指标记录。只保留可聚合的数值字段，不含消息轨迹与错误文本，
    /// 因此拷贝廉价，适合长期累积与只读展示。
    /// </summary>
    struct AgentRunRecord final
    {
        /// <summary>实际执行的 chat 轮数。</summary>
        UInt32 Turns = 0;

        /// <summary>尝试执行的工具调用次数（含失败与抛异常的调用）。</summary>
        SizeType ToolCalls = 0;

        /// <summary>输入 token 数（未知计 0）。</summary>
        Int64 PromptTokens = 0;

        /// <summary>输出 token 数（未知计 0）。</summary>
        Int64 CompletionTokens = 0;

        /// <summary>运行时长（毫秒，由调用方传入，本模块不取时钟）。</summary>
        Int64 DurationMs = 0;

        /// <summary>是否异常终止。</summary>
        bool Failed = false;

        /// <summary>是否因达到最大轮数而终止。</summary>
        bool ReachedMaxTurns = false;

        /// <summary>本次运行的总 token 数（输入 + 输出）。</summary>
        /// <returns>输入与输出 token 之和。</returns>
        [[nodiscard]] Int64 TotalTokens() const noexcept
        {
            return PromptTokens + CompletionTokens;
        }
    };

    /// <summary>
    /// 跨运行的纯数据聚合器。Record 写入，各 Total / Average 读取，Runs() 暴露只读轨迹。
    /// 所有合计值在 Record 时增量维护，Reset 归零后对象可继续使用。
    /// </summary>
    class AgentMetrics final
    {
    public:
        /// <summary>
        /// 从一次 AgentResult 搬运字段生成记录；负的 token 计 0，其余字段原样搬运。
        /// </summary>
        /// <param name="result">一次运行的完整结果。</param>
        /// <param name="durationMs">运行时长（毫秒，由调用方传入）。</param>
        void Record(const AgentResult& result, Int64 durationMs)
        {
            AgentRunRecord record;
            record.Turns = result.Turns;
            record.ToolCalls = result.ToolCallCount;
            record.PromptTokens = result.PromptTokens > 0 ? result.PromptTokens : 0;
            record.CompletionTokens = result.CompletionTokens > 0 ? result.CompletionTokens : 0;
            record.DurationMs = durationMs;
            record.Failed = result.Failed;
            record.ReachedMaxTurns = result.ReachedMaxTurns;
            Record(record);
        }

        /// <summary>
        /// 直接追加一条现成的运行记录，字段按原样保存并计入聚合。
        /// </summary>
        /// <param name="record">待追加的运行记录。</param>
        void Record(const AgentRunRecord& record)
        {
            runs_.Add(record);
            totalTurns_ += static_cast<Int64>(record.Turns);
            totalToolCalls_ += static_cast<Int64>(record.ToolCalls);
            totalPromptTokens_ += record.PromptTokens;
            totalCompletionTokens_ += record.CompletionTokens;
            totalDurationMs_ += record.DurationMs;
            if (record.Failed)
            {
                ++failedRuns_;
            }
            if (record.ReachedMaxTurns)
            {
                ++maxTurnRuns_;
            }
        }

        /// <summary>已记录的运行次数。</summary>
        /// <returns>运行记录条数。</returns>
        [[nodiscard]] SizeType RunCount() const noexcept
        {
            return runs_.Count();
        }

        /// <summary>累计输入 token 数。</summary>
        /// <returns>所有运行的输入 token 之和。</returns>
        [[nodiscard]] Int64 TotalPromptTokens() const noexcept
        {
            return totalPromptTokens_;
        }

        /// <summary>累计输出 token 数。</summary>
        /// <returns>所有运行的输出 token 之和。</returns>
        [[nodiscard]] Int64 TotalCompletionTokens() const noexcept
        {
            return totalCompletionTokens_;
        }

        /// <summary>累计总 token 数（输入 + 输出）。</summary>
        /// <returns>所有运行的输入与输出 token 之和。</returns>
        [[nodiscard]] Int64 TotalTokens() const noexcept
        {
            return totalPromptTokens_ + totalCompletionTokens_;
        }

        /// <summary>累计运行时长（毫秒）。</summary>
        /// <returns>所有运行的时长之和。</returns>
        [[nodiscard]] Int64 TotalDurationMs() const noexcept
        {
            return totalDurationMs_;
        }

        /// <summary>失败运行次数（Failed 为 true 的记录数）。</summary>
        /// <returns>失败运行次数。</returns>
        [[nodiscard]] SizeType FailedRuns() const noexcept
        {
            return failedRuns_;
        }

        /// <summary>到达最大轮数的运行次数（ReachedMaxTurns 为 true 的记录数）。</summary>
        /// <returns>到达最大轮数的运行次数。</returns>
        [[nodiscard]] SizeType MaxTurnRuns() const noexcept
        {
            return maxTurnRuns_;
        }

        /// <summary>平均轮数；无运行时返回 0。</summary>
        /// <returns>每次运行的平均轮数。</returns>
        [[nodiscard]] double AverageTurns() const noexcept
        {
            const SizeType count = runs_.Count();
            return count == 0 ? 0.0 : static_cast<double>(totalTurns_) / static_cast<double>(count);
        }

        /// <summary>平均运行时长（毫秒）；无运行时返回 0。</summary>
        /// <returns>每次运行的平均时长。</returns>
        [[nodiscard]] double AverageDurationMs() const noexcept
        {
            const SizeType count = runs_.Count();
            return count == 0 ? 0.0 : static_cast<double>(totalDurationMs_) / static_cast<double>(count);
        }

        /// <summary>平均工具调用次数；无运行时返回 0。</summary>
        /// <returns>每次运行的平均工具调用次数。</returns>
        [[nodiscard]] double AverageToolCalls() const noexcept
        {
            const SizeType count = runs_.Count();
            return count == 0 ? 0.0 : static_cast<double>(totalToolCalls_) / static_cast<double>(count);
        }

        /// <summary>
        /// 最后一条运行记录；无运行时返回一个全 0 的静态记录（保证引用始终有效）。
        /// </summary>
        /// <returns>最后一条记录的常量引用。</returns>
        [[nodiscard]] const AgentRunRecord& LastRun() const noexcept
        {
            if (runs_.IsEmpty())
            {
                static const AgentRunRecord emptyRecord;
                return emptyRecord;
            }
            return runs_.Back();
        }

        /// <summary>全部运行记录的只读视图，不做额外拷贝。</summary>
        /// <returns>记录列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<AgentRunRecord>& Runs() const noexcept
        {
            return runs_;
        }

        /// <summary>清空全部记录与合计值；对象随后可继续 Record。</summary>
        void Reset() noexcept
        {
            runs_.Clear();
            totalTurns_ = 0;
            totalToolCalls_ = 0;
            totalPromptTokens_ = 0;
            totalCompletionTokens_ = 0;
            totalDurationMs_ = 0;
            failedRuns_ = 0;
            maxTurnRuns_ = 0;
        }

    private:
        /// <summary>运行记录列表（唯一容器，Runs() 直接返回其常量引用）。</summary>
        Collections::List<AgentRunRecord> runs_;

        /// <summary>轮数合计，用于 AverageTurns。</summary>
        Int64 totalTurns_ = 0;
        /// <summary>工具调用次数合计，用于 AverageToolCalls。</summary>
        Int64 totalToolCalls_ = 0;
        /// <summary>输入 token 合计。</summary>
        Int64 totalPromptTokens_ = 0;
        /// <summary>输出 token 合计。</summary>
        Int64 totalCompletionTokens_ = 0;
        /// <summary>时长合计（毫秒）。</summary>
        Int64 totalDurationMs_ = 0;
        /// <summary>失败运行次数。</summary>
        SizeType failedRuns_ = 0;
        /// <summary>到达最大轮数的运行次数。</summary>
        SizeType maxTurnRuns_ = 0;
    };
}  // namespace ASL::Agent
