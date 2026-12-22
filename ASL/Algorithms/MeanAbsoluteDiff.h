// ASL/Algorithms/MeanAbsoluteDiff.h
// 绝对差统计
#ifndef ASL_ALGORITHMS_MEANABSOLUTEDIFF_H
#define ASL_ALGORITHMS_MEANABSOLUTEDIFF_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>两组 8 位数据的绝对差之和、均值与最大值（SAD）。</summary>
    /// <remarks>
    /// 差值先提升到 32 位有符号再取绝对值，避免无符号相减回绕；
    /// 累加使用 64 位，任何长度都不会溢出。
    /// </remarks>
    class MeanAbsoluteDiff final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MeanAbsoluteDiff() = delete;
        /// <summary>求两组元素的绝对差之和。</summary>
        /// <param name="left">第一组元素。</param>
        /// <param name="right">第二组元素。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>绝对差之和；任一指针为空返回 0。</returns>
        [[nodiscard]] static UInt64 SumAbsDiff(const Byte* left, const Byte* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 diff = static_cast<Int32>(left[index]) - static_cast<Int32>(right[index]);
                total += static_cast<UInt64>(diff < 0 ? -diff : diff);
            }
            return total;
        }
        /// <summary>求绝对差的平均值（即 MAE）。</summary>
        /// <param name="left">第一组元素。</param>
        /// <param name="right">第二组元素。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平均绝对误差；个数为 0 返回 0。</returns>
        [[nodiscard]] static Float64 MeanAbsDiff(const Byte* left, const Byte* right, SizeType count) noexcept
        {
            if (count == 0) { return 0.0; }
            return static_cast<Float64>(SumAbsDiff(left, right, count)) / static_cast<Float64>(count);
        }
        /// <summary>求单元素绝对差的最大值。</summary>
        /// <param name="left">第一组元素。</param>
        /// <param name="right">第二组元素。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大绝对差；任一指针为空或个数为 0 返回 0。</returns>
        [[nodiscard]] static UInt32 MaxAbsDiff(const Byte* left, const Byte* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            UInt32 worst = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 diff = static_cast<Int32>(left[index]) - static_cast<Int32>(right[index]);
                const UInt32 magnitude = static_cast<UInt32>(diff < 0 ? -diff : diff);
                if (magnitude > worst) { worst = magnitude; }
            }
            return worst;
        }
    };
}
#endif  // ASL_ALGORITHMS_MEANABSOLUTEDIFF_H
