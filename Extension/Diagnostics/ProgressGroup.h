#pragma once

// ============================================================================
//  Extension/ProgressGroup.h
//  多任务加权进度（子任务聚合）
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    ProgressReporter 只描述**单个**任务的完成量 / 总量；真实流程往往是
//    「下载 30%、解析 50%、写库 20%」这种由多个子任务加权组成的总进度。
//    手写聚合最容易错在：权重为 0 或负数导致除零、子任务进度回退把总进度
//    拉回去、以及把「已完成任务数」按权重而不是按完成状态统计。
//
//  规则
//  --------------------------------------------------------------------------
//    * 每个任务有正权重（缺省 1）与 0 到 1 的完成比例；
//    * 总进度 = Σ(权重 × 任务比例) / Σ权重；
//    * 任务比例只允许单调不减，回退或越界返回 false 且不改状态；
//    * CompletedTaskCount 按比例是否达到 1 统计，与权重无关；
//    * 不读系统时钟，纯计算，结果可重现。
//
//  命名空间按功能命名为 ASL::Diagnostics，不带 Extension 层。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace ASL::Diagnostics
{
    /// <summary>加权任务进度聚合。</summary>
    class ProgressGroup final
    {
    public:
        /// <summary>无效任务下标。</summary>
        static constexpr SizeType InvalidIndex = static_cast<SizeType>(-1);

    private:
        /// <summary>单个子任务。</summary>
        struct Task
        {
            /// <summary>任务名（可为空）。</summary>
            std::string Name;
            /// <summary>权重，恒为正。</summary>
            Float64 Weight = 1.0;
            /// <summary>完成比例，0 到 1。</summary>
            Float64 Fraction = 0.0;
        };

        /// <summary>全部子任务。</summary>
        std::vector<Task> tasks_;
        /// <summary>权重总和。</summary>
        Float64 totalWeight_ = 0.0;

        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

    public:
        /// <summary>构造空分组。</summary>
        ProgressGroup() = default;

        /// <summary>添加子任务。</summary>
        /// <param name="weight">权重，必须为正且有限。</param>
        /// <param name="name">任务名，可为空。</param>
        /// <returns>任务下标；参数非法时返回 InvalidIndex。</returns>
        SizeType AddTask(Float64 weight, const String& name = String())
        {
            if (!std::isfinite(weight) || weight <= 0.0) { return InvalidIndex; }
            Task task;
            task.Name = ToStd(name);
            task.Weight = weight;
            tasks_.push_back(std::move(task));
            totalWeight_ += weight;
            return static_cast<SizeType>(tasks_.size() - 1);
        }

        /// <summary>上报子任务进度（只允许单调不减）。</summary>
        /// <param name="index">任务下标。</param>
        /// <param name="fraction">完成比例，0 到 1。</param>
        /// <returns>参数合法且未回退时 true。</returns>
        bool ReportTask(SizeType index, Float64 fraction)
        {
            if (index >= tasks_.size() || !std::isfinite(fraction) || fraction < 0.0 ||
                fraction > 1.0 || fraction < tasks_[index].Fraction)
            {
                return false;
            }
            tasks_[index].Fraction = fraction;
            return true;
        }

        /// <summary>把子任务标记为完成。</summary>
        /// <param name="index">任务下标。</param>
        /// <returns>下标合法时 true。</returns>
        bool CompleteTask(SizeType index) { return ReportTask(index, 1.0); }

        /// <summary>把子任务重置为 0。</summary>
        /// <param name="index">任务下标。</param>
        /// <returns>下标合法时 true。</returns>
        bool ResetTask(SizeType index)
        {
            if (index >= tasks_.size()) { return false; }
            tasks_[index].Fraction = 0.0;
            return true;
        }

        /// <summary>重置全部任务比例（保留任务与权重）。</summary>
        void Reset() noexcept
        {
            for (Task& task : tasks_) { task.Fraction = 0.0; }
        }

        /// <summary>加权总进度（0 到 1）。</summary>
        /// <returns>总进度；无任务时为 0。</returns>
        [[nodiscard]] Float64 Fraction() const
        {
            if (totalWeight_ <= 0.0) { return 0.0; }
            Float64 weighted = 0.0;
            for (const Task& task : tasks_) { weighted += task.Weight * task.Fraction; }
            return weighted / totalWeight_;
        }

        /// <summary>某个任务的完成比例。</summary>
        /// <param name="index">任务下标。</param>
        /// <returns>比例；越界时为 0。</returns>
        [[nodiscard]] Float64 TaskFraction(SizeType index) const
        {
            return index < tasks_.size() ? tasks_[index].Fraction : 0.0;
        }

        /// <summary>某个任务的权重。</summary>
        /// <param name="index">任务下标。</param>
        /// <returns>权重；越界时为 0。</returns>
        [[nodiscard]] Float64 TaskWeight(SizeType index) const
        {
            return index < tasks_.size() ? tasks_[index].Weight : 0.0;
        }

        /// <summary>某个任务的名字。</summary>
        /// <param name="index">任务下标。</param>
        /// <returns>名字；越界时为空。</returns>
        [[nodiscard]] String TaskName(SizeType index) const
        {
            return index < tasks_.size() ? MakeString(tasks_[index].Name) : String();
        }

        /// <summary>任务数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType TaskCount() const noexcept
        {
            return static_cast<SizeType>(tasks_.size());
        }

        /// <summary>已完成任务数（比例达到 1）。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType CompletedTaskCount() const
        {
            SizeType completed = 0;
            for (const Task& task : tasks_)
            {
                if (task.Fraction >= 1.0) { ++completed; }
            }
            return completed;
        }

        /// <summary>权重总和。</summary>
        /// <returns>总和。</returns>
        [[nodiscard]] Float64 TotalWeight() const noexcept { return totalWeight_; }

        /// <summary>格式化总进度。</summary>
        /// <returns>形如 "50.0% (1/3 完成)" 的文本。</returns>
        [[nodiscard]] String Format() const
        {
            char buffer[128];
            std::snprintf(buffer, sizeof(buffer), "%.1f%% (%llu/%llu 完成)",
                          Fraction() * 100.0,
                          static_cast<unsigned long long>(CompletedTaskCount()),
                          static_cast<unsigned long long>(TaskCount()));
            return String(buffer);
        }
    };
}  // namespace ASL::Diagnostics
