// ASL/Algorithms/QuantileRankFast.h
// 有序数组的分位数位置与取值
#ifndef ASL_ALGORITHMS_QUANTILERANKFAST_H
#define ASL_ALGORITHMS_QUANTILERANKFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>在有序数组上按线性插值求分位数。</summary>
    /// <remarks>
    /// 分位位置取 q * (count - 1)，于是 q = 0 命中首元素、q = 1 命中末元素，
    /// 两端都不会越界。非整数位置在相邻两个元素之间做线性插值，
    /// 与常见的"包含端点的线性插值分位数"定义一致。
    /// </remarks>
    class QuantileRankFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QuantileRankFast() = delete;
        /// <summary>求分位数对应的线性插值下标。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="quantile">分位点，超出 [0, 1] 时被夹紧。</param>
        /// <returns>插值下标；count 为 0 时返回 0。</returns>
        [[nodiscard]] static Float32 IndexFor(SizeType count, Float32 quantile) noexcept
        {
            if (count == 0) { return 0.0f; }
            Float32 ratio = quantile;
            if (!(ratio > 0.0f)) { ratio = 0.0f; }
            if (ratio > 1.0f) { ratio = 1.0f; }
            return static_cast<Float32>(count - 1) * ratio;
        }
        /// <summary>取有序数组的分位数值。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="quantile">分位点，超出 [0, 1] 时被夹紧。</param>
        /// <returns>分位数值；参数非法时返回 0。</returns>
        [[nodiscard]] static Float32 ValueAt(const Float32* data, SizeType count,
                                             Float32 quantile) noexcept
        {
            if (data == nullptr || count == 0) { return 0.0f; }
            if (count == 1) { return data[0]; }
            const Float32 position = IndexFor(count, quantile);
            const SizeType low = static_cast<SizeType>(position);
            const SizeType high = low + 1 < count ? low + 1 : count - 1;
            const Float32 fraction = position - static_cast<Float32>(low);
            return data[low] + (data[high] - data[low]) * fraction;
        }
        /// <summary>求下中位数所在下标。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>下标；count 为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType MedianIndex(SizeType count) noexcept
        {
            return count == 0 ? 0 : (count - 1) / 2;
        }
    };
}
#endif  // ASL_ALGORITHMS_QUANTILERANKFAST_H
