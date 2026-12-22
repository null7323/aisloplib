// ASL/Algorithms/ThresholdFast.h
// 阈值二值化与 Otsu 阈值估计
#ifndef ASL_ALGORITHMS_THRESHOLDFAST_H
#define ASL_ALGORITHMS_THRESHOLDFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>8 位灰度图的阈值二值化。</summary>
    /// <remarks>
    /// 判定采用"大于等于阈值即白"的闭区间，因此阈值 0 得到全白、阈值 256
    /// 之外的输入无法表达；Otsu 在 256 槽直方图上取类间方差最大的分割点，
    /// 两侧都非空的候选才参与比较，全是单峰的退化直方图返回 0。
    /// </remarks>
    class ThresholdFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ThresholdFast() = delete;
        /// <summary>按阈值生成二值图（0 或 255）。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="threshold">阈值，大于等于它的元素置 255。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Apply(Byte* destination, const Byte* source, SizeType count,
                              Byte threshold) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = source[index] >= threshold ? static_cast<Byte>(255)
                                                               : static_cast<Byte>(0);
            }
            return count;
        }
        /// <summary>由 256 槽直方图求 Otsu 阈值。</summary>
        /// <param name="histogram">直方图，至少含有 bins 个槽。</param>
        /// <param name="bins">槽个数，超过 256 时只取前 256 个。</param>
        /// <returns>使类间方差最大的阈值。</returns>
        [[nodiscard]] static Byte OtsuFromHistogram(const UInt32* histogram,
                                                    SizeType bins) noexcept
        {
            if (histogram == nullptr) { return 0; }
            const SizeType limit = bins > 256 ? 256 : bins;
            Float64 total = 0.0;
            Float64 weighted = 0.0;
            for (SizeType bin = 0; bin < limit; ++bin)
            {
                total += static_cast<Float64>(histogram[bin]);
                weighted += static_cast<Float64>(bin) * histogram[bin];
            }
            if (total <= 0.0) { return 0; }
            Float64 backgroundWeight = 0.0;
            Float64 backgroundSum = 0.0;
            Float64 best = -1.0;
            SizeType bestBin = 0;
            for (SizeType bin = 0; bin < limit; ++bin)
            {
                backgroundWeight += static_cast<Float64>(histogram[bin]);
                backgroundSum += static_cast<Float64>(bin) * histogram[bin];
                if (backgroundWeight <= 0.0) { continue; }
                const Float64 foregroundWeight = total - backgroundWeight;
                if (foregroundWeight <= 0.0) { break; }
                const Float64 diff = backgroundSum / backgroundWeight -
                                     (weighted - backgroundSum) / foregroundWeight;
                const Float64 variance = backgroundWeight * foregroundWeight * diff * diff;
                if (variance > best)
                {
                    best = variance;
                    bestBin = bin;
                }
            }
            return static_cast<Byte>(bestBin);
        }
        /// <summary>统计低于阈值的元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>低于阈值的元素个数。</returns>
        [[nodiscard]] static SizeType CountBelow(const Byte* values, SizeType count,
                                                 Byte threshold) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType below = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < threshold) { ++below; }
            }
            return below;
        }
    };
}
#endif  // ASL_ALGORITHMS_THRESHOLDFAST_H
