// ASL/Algorithms/SumSquaresFast.h
// 平方和、绝对值和与内积
#ifndef ASL_ALGORITHMS_SUMSQUARESFAST_H
#define ASL_ALGORITHMS_SUMSQUARESFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>平方和、绝对值和与内积。</summary>
    /// <remarks>
    /// 这三类统计量都要把中间结果扩宽：平方和与内积用 64 位累加，
    /// 保证 32 位输入在上亿规模下也不会溢出；绝对值先转 64 位再取负，
    /// 因此 Int32 的最小值也不会产生未定义行为。
    /// </remarks>
    class SumSquaresFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SumSquaresFast() = delete;
        /// <summary>求平方和。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>Σ value²；空数组返回 0。</returns>
        [[nodiscard]] static UInt64 SumSquares(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = values[index];
                total += static_cast<UInt64>(value * value);
            }
            return total;
        }
        /// <summary>求绝对值之和。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>Σ |value|。</returns>
        [[nodiscard]] static UInt64 SumAbs(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = values[index];
                total += static_cast<UInt64>(value < 0 ? -value : value);
            }
            return total;
        }
        /// <summary>求两组数组的内积。</summary>
        /// <param name="left">数组一。</param>
        /// <param name="right">数组二。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>Σ left[i] * right[i]。</returns>
        [[nodiscard]] static Int64 SumProducts(const Int32* left, const Int32* right,
                                               SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            Int64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += static_cast<Int64>(left[index]) * right[index];
            }
            return total;
        }
        /// <summary>求加权和（权重为无符号 32 位）。</summary>
        /// <param name="values">数值数组。</param>
        /// <param name="weights">权重数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>Σ value[i] * weight[i]。</returns>
        [[nodiscard]] static Int64 WeightedSum(const Int32* values, const UInt32* weights,
                                               SizeType count) noexcept
        {
            if (values == nullptr || weights == nullptr) { return 0; }
            Int64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += static_cast<Int64>(values[index]) *
                         static_cast<Int64>(weights[index]);
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_SUMSQUARESFAST_H
