// ASL/Algorithms/MovingSumFast.h
// 滑动窗口和
#ifndef ASL_ALGORITHMS_MOVINGSUMFAST_H
#define ASL_ALGORITHMS_MOVINGSUMFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>滑动窗口求和。</summary>
    /// <remarks>
    /// 每个窗口单独求和是 O(n·w)；先算首个窗口，之后每步"加进一个、减出一个"，
    /// 总代价降到 O(n)。窗口未填满的前 w-1 个位置输出已到达元素的累加值，
    /// 便于调用方从第一个样本开始就能取到结果。
    /// </remarks>
    class MovingSumFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MovingSumFast() = delete;
        /// <summary>对 64 位无符号数组求滑动窗口和。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，至少为 1。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Window(UInt64* output, const UInt64* values, SizeType count,
                               SizeType window) noexcept
        {
            if (output == nullptr || values == nullptr || count == 0) { return 0; }
            if (window == 0) { window = 1; }
            UInt64 sum = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                sum += values[index];
                if (index >= window) { sum -= values[index - window]; }
                output[index] = sum;
            }
            return count;
        }
        /// <summary>对 32 位整数数组求滑动窗口和（64 位输出）。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，至少为 1。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType WindowInt32(Int64* output, const Int32* values, SizeType count,
                                    SizeType window) noexcept
        {
            if (output == nullptr || values == nullptr || count == 0) { return 0; }
            if (window == 0) { window = 1; }
            Int64 sum = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                sum += values[index];
                if (index >= window) { sum -= values[index - window]; }
                output[index] = sum;
            }
            return count;
        }
        /// <summary>求滑动窗口均值。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，至少为 1。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType WindowMean(Float64* output, const Float64* values, SizeType count,
                                   SizeType window) noexcept
        {
            if (output == nullptr || values == nullptr || count == 0) { return 0; }
            if (window == 0) { window = 1; }
            Float64 sum = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                sum += values[index];
                if (index >= window) { sum -= values[index - window]; }
                const SizeType width = index + 1 < window ? index + 1 : window;
                output[index] = sum / static_cast<Float64>(width);
            }
            return count;
        }
        /// <summary>求满窗窗口和中的最大值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度。</param>
        /// <returns>最大窗口和；参数非法返回 0。</returns>
        [[nodiscard]] static Int64 MaxWindowSum(const Int32* values, SizeType count,
                                                SizeType window) noexcept
        {
            if (values == nullptr || count == 0 || window == 0 || window > count) { return 0; }
            Int64 sum = 0;
            for (SizeType index = 0; index < window; ++index) { sum += values[index]; }
            Int64 best = sum;
            for (SizeType index = window; index < count; ++index)
            {
                sum += values[index];
                sum -= values[index - window];
                if (sum > best) { best = sum; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_MOVINGSUMFAST_H
