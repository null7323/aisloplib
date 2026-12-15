#pragma once

// ============================================================================
//  ASL/SignalProcessing/Resampling.h
//  采样率转换与任意倍率重采样（最近邻 / 线性 / Catmull-Rom 三次）
//
//  约定
//  --------------------------------------------------------------------------
//    * 端点对齐：输出第 i 个点映射到 i*(n-1)/(m-1)，因此首尾样本保持不变；
//    * 边界采用复制策略，不产生镜像或零填充导致的边缘衰减；
//    * SampleRateConvert 用有理数比计算输出长度，避免浮点累积漂移。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"

#include <cmath>

namespace ASL::SignalProcessing
{
    /// <summary>重采样插值核。</summary>
    enum class ResampleKernel : UInt8
    {
        /// <summary>最近邻。</summary>
        Nearest = 0,
        /// <summary>线性插值。</summary>
        Linear = 1,
        /// <summary>Catmull-Rom 三次插值。</summary>
        Cubic = 2,
    };

    /// <summary>重采样。</summary>
    class Resampling final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        Resampling() = delete;

        /// <summary>在任意（可为小数）位置取样。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="position">位置，取值超出范围时按边界复制。</param>
        /// <param name="kernel">插值核。</param>
        /// <returns>插值结果；空输入返回 0。</returns>
        [[nodiscard]] static Float64 SampleAt(const Collections::List<Float64>& input,
                                              Float64 position,
                                              ResampleKernel kernel = ResampleKernel::Linear)
        {
            const SizeType count = input.Count();
            if (count == 0)
            {
                return 0.0;
            }
            if (count == 1 || position <= 0.0)
            {
                return input[0];
            }
            if (position >= static_cast<Float64>(count - 1))
            {
                return input[count - 1];
            }
            if (kernel == ResampleKernel::Nearest)
            {
                return input[static_cast<SizeType>(std::floor(position + 0.5))];
            }
            const SizeType base = static_cast<SizeType>(std::floor(position));
            const Float64 fraction = position - static_cast<Float64>(base);
            if (kernel == ResampleKernel::Linear)
            {
                return input[base] * (1.0 - fraction) + input[base + 1] * fraction;
            }
            const Float64 p0 = input[base > 0 ? base - 1 : 0];
            const Float64 p1 = input[base];
            const Float64 p2 = input[base + 1];
            const Float64 p3 = input[base + 2 < count ? base + 2 : count - 1];
            const Float64 squared = fraction * fraction;
            const Float64 cubed = squared * fraction;
            return 0.5 * ((2.0 * p1) + (-p0 + p2) * fraction +
                         (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * squared +
                         (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * cubed);
        }

        /// <summary>把信号重采样到指定长度。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="outputCount">输出点数。</param>
        /// <param name="kernel">插值核。</param>
        /// <returns>重采样结果。</returns>
        [[nodiscard]] static Collections::List<Float64> Resample(
            const Collections::List<Float64>& input, SizeType outputCount,
            ResampleKernel kernel = ResampleKernel::Linear)
        {
            Collections::List<Float64> result;
            result.Resize(outputCount, 0.0);
            if (outputCount == 0 || input.IsEmpty())
            {
                return result;
            }
            if (outputCount == 1)
            {
                result[0] = input[(input.Count() - 1) / 2];
                return result;
            }
            const Float64 scale = static_cast<Float64>(input.Count() - 1) /
                                  static_cast<Float64>(outputCount - 1);
            for (SizeType index = 0; index < outputCount; ++index)
            {
                result[index] = SampleAt(input, static_cast<Float64>(index) * scale, kernel);
            }
            return result;
        }

        /// <summary>按整数采样率比转换（有理数比，自动计算输出长度）。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="fromRate">原采样率。</param>
        /// <param name="toRate">目标采样率。</param>
        /// <param name="kernel">插值核。</param>
        /// <returns>转换结果；采样率非法时返回空列表。</returns>
        [[nodiscard]] static Collections::List<Float64> SampleRateConvert(
            const Collections::List<Float64>& input, UInt32 fromRate, UInt32 toRate,
            ResampleKernel kernel = ResampleKernel::Linear)
        {
            Collections::List<Float64> result;
            if (fromRate == 0 || toRate == 0 || input.IsEmpty())
            {
                return result;
            }
            const UInt64 scaled = static_cast<UInt64>(input.Count()) * toRate;
            const UInt64 outputCount = (scaled + fromRate - 1) / fromRate;
            if (outputCount == 0)
            {
                return result;
            }
            // 采样率转换用「时间轴映射」而不是端点对齐：第 i 个输出对应
            // 输入时间 i*fromRate/toRate，这样时长严格保持 count/fromRate 秒。
            result.Resize(static_cast<SizeType>(outputCount), 0.0);
            const Float64 step = static_cast<Float64>(fromRate) / static_cast<Float64>(toRate);
            for (SizeType index = 0; index < result.Count(); ++index)
            {
                result[index] = SampleAt(input, static_cast<Float64>(index) * step, kernel);
            }
            return result;
        }
    };
}  // namespace ASL::SignalProcessing
