// ASL/Algorithms/VarianceOnePassFast.h
// 一趟扫描求方差
#ifndef ASL_ALGORITHMS_VARIANCEONEPASSFAST_H
#define ASL_ALGORITHMS_VARIANCEONEPASSFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>一趟扫描（Welford）求均值与方差。</summary>
    /// <remarks>
    /// 先求和再算 Σ(x-均值)² 的两趟算法在数据量大、均值远大于波动时
    /// 会出现灾难性抵消；Welford 递推每步只维护均值与离差平方和，
    /// 全程非负累加，误差随元素个数线性增长而不是平方增长。
    /// </remarks>
    class VarianceOnePassFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VarianceOnePassFast() = delete;
        /// <summary>求算术平均值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>均值；空数组返回 0。</returns>
        [[nodiscard]] static Float64 Mean(const Float64* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0.0; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index) { total += values[index]; }
            return total / static_cast<Float64>(count);
        }
        /// <summary>同时求均值与总体方差（除以 n）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="mean">输出均值。</param>
        /// <param name="variance">输出总体方差。</param>
        /// <returns>元素个数；空数组时两个输出均为 0。</returns>
        static SizeType MeanVariance(const Float64* values, SizeType count, Float64& mean,
                                     Float64& variance) noexcept
        {
            if (values == nullptr || count == 0)
            {
                mean = 0.0;
                variance = 0.0;
                return 0;
            }
            Float64 runningMean = 0.0;
            Float64 runningSquare = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 delta = values[index] - runningMean;
                runningMean += delta / static_cast<Float64>(index + 1);
                runningSquare += delta * (values[index] - runningMean);
            }
            mean = runningMean;
            variance = runningSquare / static_cast<Float64>(count);
            return count;
        }
        /// <summary>求样本方差（除以 n-1）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>样本方差；元素少于两个返回 0。</returns>
        [[nodiscard]] static Float64 SampleVariance(const Float64* values, SizeType count) noexcept
        {
            if (count < 2) { return 0.0; }
            Float64 mean = 0.0;
            Float64 variance = 0.0;
            (void)MeanVariance(values, count, mean, variance);
            return variance * static_cast<Float64>(count) / static_cast<Float64>(count - 1);
        }
        /// <summary>求总体标准差。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>标准差。</returns>
        [[nodiscard]] static Float64 StandardDeviation(const Float64* values, SizeType count) noexcept
        {
            Float64 mean = 0.0;
            Float64 variance = 0.0;
            (void)MeanVariance(values, count, mean, variance);
            return std::sqrt(variance);
        }
    };
}
#endif  // ASL_ALGORITHMS_VARIANCEONEPASSFAST_H
