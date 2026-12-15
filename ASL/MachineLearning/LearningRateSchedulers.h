#pragma once

// ============================================================================
//  ASL/MachineLearning/LearningRateSchedulers.h
//  学习率调度：常量 / 阶梯 / 指数 / 余弦 / 线性预热 / 预热+余弦
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  GradientOptimizers 只接受外部传入的当前学习率，训练循环必须自己算调度。
//  常用调度就这么几种，但「step 是从 0 还是 1 开始」「余弦的分母是总步数还是
//  当前 epoch」「预热期间是否从 0 起」各家不同。本模块把这些固定为确定公式，
//  用独立 oracle 逐点验证。
//
//  规则
//  * Constant：base；
//  * Step：base · gamma^(step/stepSize)（整除）；
//  * Exponential：max(minRate, base·gamma^step)；
//  * Cosine：minRate + (base−minRate)(1+cos(π·min(step,total)/total))/2，total=1000；
//  * LinearWarmup：前 warmup 步从 base/warmup 线性升到 base，之后恒定；
//  * CosineWithWarmup：预热后按剩余步数走余弦。
//
//  边界
//  --------------------------------------------------------------------------
//  stepSize 为 0 时按 1；total 固定 1000；gamma <= 0 按 0.5。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>

namespace ASL::MachineLearning
{
    /// <summary>调度类型。</summary>
    enum class ScheduleKind : UInt8
    {
        /// <summary>常量。</summary>
        Constant = 0,
        /// <summary>阶梯衰减。</summary>
        Step = 1,
        /// <summary>指数衰减。</summary>
        Exponential = 2,
        /// <summary>余弦衰减。</summary>
        Cosine = 3,
        /// <summary>线性预热。</summary>
        LinearWarmup = 4,
        /// <summary>预热 + 余弦。</summary>
        CosineWithWarmup = 5
    };

    /// <summary>学习率调度器。</summary>
    class LearningRateSchedulers final
    {
    public:
        /// <summary>余弦总步数。</summary>
        static constexpr UInt64 TotalSteps = 1000;

        /// <summary>构造 <c>LearningRateSchedulers</c>：按参数初始化实例。</summary>
        LearningRateSchedulers() = delete;

        /// <summary>返回第 step 步的学习率。</summary>
        [[nodiscard]] static Float64 Get(ScheduleKind kind, UInt64 step, Float64 base,
                                          Float64 minimum, UInt32 stepSize,
                                          Float64 gamma, UInt64 warmup) noexcept
        {
            const Float64 effectiveGamma = (gamma > 0.0) ? gamma : 0.5;
            const UInt64 effectiveStepSize = (stepSize == 0) ? 1 : stepSize;
            const Float64 pi = 3.14159265358979323846;
            switch (kind)
            {
            case ScheduleKind::Step:
                return base * std::pow(effectiveGamma,
                    static_cast<Float64>(step / effectiveStepSize));
            case ScheduleKind::Exponential:
            {
                const Float64 value = base * std::pow(effectiveGamma,
                                                       static_cast<Float64>(step));
                return (value > minimum) ? value : minimum;
            }
            case ScheduleKind::Cosine:
            {
                const UInt64 position = (step < TotalSteps) ? step : TotalSteps;
                const Float64 progress = static_cast<Float64>(position)
                    / static_cast<Float64>(TotalSteps);
                return minimum + 0.5 * (base - minimum)
                    * (1.0 + std::cos(pi * progress));
            }
            case ScheduleKind::LinearWarmup:
                if (warmup != 0 && step < warmup)
                {
                    return base * static_cast<Float64>(step + 1)
                        / static_cast<Float64>(warmup);
                }
                return base;
            case ScheduleKind::CosineWithWarmup:
                if (warmup != 0 && step < warmup)
                {
                    return base * static_cast<Float64>(step + 1)
                        / static_cast<Float64>(warmup);
                }
                {
                    const UInt64 position = (step - warmup < TotalSteps)
                        ? (step - warmup) : TotalSteps;
                    const Float64 progress = static_cast<Float64>(position)
                        / static_cast<Float64>(TotalSteps);
                    return minimum + 0.5 * (base - minimum)
                        * (1.0 + std::cos(pi * progress));
                }
            default:
                return base;
            }
        }
    };
}  // namespace ASL::MachineLearning
