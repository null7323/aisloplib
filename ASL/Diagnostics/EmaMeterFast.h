// ============================================================================
//  ASL/Diagnostics/EmaMeterFast.h
//  指数滑动平均（EWMA）计量器：首样本对齐、固定增量公式与参数钳制
// ============================================================================
#ifndef ASL_DIAGNOSTICS_EMAMETERFAST_H
#define ASL_DIAGNOSTICS_EMAMETERFAST_H

#include "../Core/Types.h"

namespace ASL::Diagnostics
{
    /// <summary>指数滑动平均计量器（非线程安全，适合单线程统计热点）。</summary>
    class EmaMeterFast final
    {
    public:
        /// <summary>用平滑系数构造计量器。</summary>
        /// <param name="alpha">平滑系数（0..1，越大约束越弱；越界被钳制）。</param>
        explicit EmaMeterFast(Float64 alpha = 0.2) noexcept
            : alpha_(ClampAlpha(alpha))
        {
        }

        /// <summary>清空计数与均值，回到未采样状态。</summary>
        void Reset() noexcept
        {
            value_ = 0.0;
            count_ = 0;
            samples_ = 0;
        }

        /// <summary>加入一个样本；首个样本直接作为初值。</summary>
        /// <param name="sample">样本值。</param>
        void Update(Float64 sample) noexcept
        {
            if (count_ == 0)
            {
                value_ = sample;
                count_ = 1;
            }
            else
            {
                value_ += alpha_ * (sample - value_);
            }
            ++samples_;
        }

        /// <summary>是否已采样至少一次。</summary>
        /// <returns>已采样返回 true。</returns>
        [[nodiscard]] bool IsPrimed() const noexcept { return count_ != 0; }

        /// <summary>当前指数平均。</summary>
        /// <returns>均值；未采样时为 0。</returns>
        [[nodiscard]] Float64 Value() const noexcept { return value_; }

        /// <summary>累计样本数。</summary>
        /// <returns>样本总数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return samples_; }

        /// <summary>当前平滑系数。</summary>
        /// <returns>0..1 之间的系数。</returns>
        [[nodiscard]] Float64 Alpha() const noexcept { return alpha_; }

        /// <summary>修改平滑系数。</summary>
        /// <param name="alpha">新系数，越界被钳制到 0..1。</param>
        void SetAlpha(Float64 alpha) noexcept { alpha_ = ClampAlpha(alpha); }

        /// <summary>纯函数形式推进一次均值。</summary>
        /// <param name="current">当前均值。</param>
        /// <param name="sample">新样本。</param>
        /// <param name="alpha">平滑系数（越界被钳制）。</param>
        /// <returns>更新后的均值。</returns>
        [[nodiscard]] static Float64 Step(Float64 current, Float64 sample,
                                          Float64 alpha) noexcept
        {
            const Float64 clamped = ClampAlpha(alpha);
            return current + clamped * (sample - current);
        }

    private:
        /// <summary>把系数钳制到 0..1；NaN 视为 0。</summary>
        /// <param name="value">输入系数。</param>
        /// <returns>钳制结果。</returns>
        [[nodiscard]] static Float64 ClampAlpha(Float64 value) noexcept
        {
            if (!(value >= 0.0)) { return 0.0; }
            if (value > 1.0) { return 1.0; }
            return value;
        }

        Float64 alpha_ = 0.2;
        Float64 value_ = 0.0;
        SizeType count_ = 0;
        SizeType samples_ = 0;
    };
}  // namespace ASL::Diagnostics

#endif  // ASL_DIAGNOSTICS_EMAMETERFAST_H
