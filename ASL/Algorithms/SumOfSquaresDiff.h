// ASL/Algorithms/SumOfSquaresDiff.h
// 平方差之和
#ifndef ASL_ALGORITHMS_SUMOFSQUARESDIFF_H
#define ASL_ALGORITHMS_SUMOFSQUARESDIFF_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>两段 8 位无符号数据的平方差之和（SSD）。</summary>
    /// <remarks>
    /// 单元素差值最大 255，平方后最大 65025，因此累加一律用 64 位，
    /// 即使 32 位长度的数据也不会溢出；两段长度必须一致，由调用方保证。
    /// </remarks>
    class SumOfSquaresDiff final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SumOfSquaresDiff() = delete;
        /// <summary>求一组元素的平方和。</summary>
        /// <param name="values">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平方和；空指针返回 0。</returns>
        [[nodiscard]] static UInt64 SumSquares(const Byte* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt32 value = values[index];
                total += static_cast<UInt64>(value * value);
            }
            return total;
        }
        /// <summary>求两组元素的平方差之和。</summary>
        /// <param name="left">第一组元素。</param>
        /// <param name="right">第二组元素。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平方差之和；任一指针为空返回 0。</returns>
        [[nodiscard]] static UInt64 SquaredDiff(const Byte* left, const Byte* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 diff = static_cast<Int32>(left[index]) - static_cast<Int32>(right[index]);
                total += static_cast<UInt64>(diff * diff);
            }
            return total;
        }
        /// <summary>求平方差的平均值（即 MSE）。</summary>
        /// <param name="left">第一组元素。</param>
        /// <param name="right">第二组元素。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>均方误差；个数为 0 返回 0。</returns>
        [[nodiscard]] static Float64 MeanSquaredDiff(const Byte* left, const Byte* right, SizeType count) noexcept
        {
            if (count == 0) { return 0.0; }
            return static_cast<Float64>(SquaredDiff(left, right, count)) / static_cast<Float64>(count);
        }
    };
}
#endif  // ASL_ALGORITHMS_SUMOFSQUARESDIFF_H
