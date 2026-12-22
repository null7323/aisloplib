// ASL/Algorithms/CrossCorrelationFast.h
// 互相关与最佳滞后
#ifndef ASL_ALGORITHMS_CROSSCORRELATIONFAST_H
#define ASL_ALGORITHMS_CROSSCORRELATIONFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>互相关、自相关与最佳滞后搜索。</summary>
    /// <remarks>
    /// 互相关把一组信号整体平移若干样本后与另一组做内积，
    /// 峰值位置即两段信号的相对延迟；这里先算平方和做归一化，
    /// 因此可以比较不同滞后下的相似度，而不是单纯偏向能量大的位置。
    /// </remarks>
    class CrossCorrelationFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CrossCorrelationFast() = delete;
        /// <summary>求指定滞后下的互相关。</summary>
        /// <param name="left">信号一。</param>
        /// <param name="right">信号二。</param>
        /// <param name="count">较长信号的有效长度。</param>
        /// <param name="lag">滞后样本数。</param>
        /// <returns>Σ left[i] * right[i + lag]，越界部分按 0 处理。</returns>
        [[nodiscard]] static Float64 Correlate(const Float64* left, const Float64* right,
                                               SizeType count, SizeType lag) noexcept
        {
            if (left == nullptr || right == nullptr || lag >= count) { return 0.0; }
            Float64 total = 0.0;
            for (SizeType index = 0; index + lag < count; ++index)
            {
                total += left[index] * right[index + lag];
            }
            return total;
        }
        /// <summary>求自相关。</summary>
        /// <param name="values">信号。</param>
        /// <param name="count">样本数。</param>
        /// <param name="lag">滞后样本数。</param>
        /// <returns>Σ values[i] * values[i + lag]。</returns>
        [[nodiscard]] static Float64 AutoCorrelate(const Float64* values, SizeType count,
                                                   SizeType lag) noexcept
        {
            return Correlate(values, values, count, lag);
        }
        /// <summary>求归一化互相关系数（余弦相似度）。</summary>
        /// <param name="left">信号一。</param>
        /// <param name="right">信号二。</param>
        /// <param name="count">有效长度。</param>
        /// <param name="lag">滞后样本数。</param>
        /// <returns>[-1, 1] 内的系数；任一侧能量为 0 返回 0。</returns>
        [[nodiscard]] static Float64 NormalizedCorrelation(const Float64* left,
                                                           const Float64* right, SizeType count,
                                                           SizeType lag) noexcept
        {
            if (left == nullptr || right == nullptr || lag >= count) { return 0.0; }
            Float64 dot = 0.0;
            Float64 leftEnergy = 0.0;
            Float64 rightEnergy = 0.0;
            for (SizeType index = 0; index + lag < count; ++index)
            {
                const Float64 a = left[index];
                const Float64 b = right[index + lag];
                dot += a * b;
                leftEnergy += a * a;
                rightEnergy += b * b;
            }
            if (leftEnergy <= 0.0 || rightEnergy <= 0.0) { return 0.0; }
            return dot / std::sqrt(leftEnergy * rightEnergy);
        }
        /// <summary>在给定滞后范围内寻找归一化互相关最大的滞后。</summary>
        /// <param name="left">信号一。</param>
        /// <param name="right">信号二。</param>
        /// <param name="count">有效长度。</param>
        /// <param name="maxLag">最大滞后（含）。</param>
        /// <returns>最佳滞后；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType BestLag(const Float64* left, const Float64* right,
                                              SizeType count, SizeType maxLag) noexcept
        {
            if (left == nullptr || right == nullptr || count < 2) { return 0; }
            SizeType best = 0;
            Float64 bestScore = -2.0;
            const SizeType limit = maxLag + 1 < count ? maxLag + 1 : count;
            for (SizeType lag = 0; lag < limit; ++lag)
            {
                const Float64 score = NormalizedCorrelation(left, right, count, lag);
                if (score > bestScore)
                {
                    bestScore = score;
                    best = lag;
                }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_CROSSCORRELATIONFAST_H
