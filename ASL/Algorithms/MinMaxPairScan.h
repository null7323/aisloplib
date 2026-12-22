// ASL/Algorithms/MinMaxPairScan.h
// 成对扫描同时取最小与最大
#ifndef ASL_ALGORITHMS_MINMAXPAIRSCAN_H
#define ASL_ALGORITHMS_MINMAXPAIRSCAN_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>成对扫描同时求最小值与最大值。</summary>
    /// <remarks>
    /// 朴素的"分别求最小、求最大"需要 2n 次比较；先把相邻两个元素比较一次，
    /// 小者只与当前最小比、大者只与当前最大比，总比较次数降到约 1.5n。
    /// </remarks>
    class MinMaxPairScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MinMaxPairScan() = delete;
        /// <summary>同时求有符号 32 位数组的最小值与最大值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="minimum">输出最小值；空数组写 0。</param>
        /// <param name="maximum">输出最大值；空数组写 0。</param>
        static void ScanInt32(const Int32* values, SizeType count, Int32& minimum,
                              Int32& maximum) noexcept
        {
            if (values == nullptr || count == 0)
            {
                minimum = 0;
                maximum = 0;
                return;
            }
            SizeType index = 0;
            Int32 low = values[0];
            Int32 high = values[0];
            if ((count & 1u) != 0)
            {
                index = 1;
            }
            else
            {
                if (values[1] < low) { low = values[1]; }
                if (values[1] > high) { high = values[1]; }
                index = 2;
            }
            for (; index + 1 < count; index += 2)
            {
                Int32 left = values[index];
                Int32 right = values[index + 1];
                if (left > right)
                {
                    const Int32 swap = left;
                    left = right;
                    right = swap;
                }
                if (left < low) { low = left; }
                if (right > high) { high = right; }
            }
            minimum = low;
            maximum = high;
        }
        /// <summary>同时求 64 位无符号数组的最小值与最大值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="minimum">输出最小值。</param>
        /// <param name="maximum">输出最大值。</param>
        static void ScanUInt64(const UInt64* values, SizeType count, UInt64& minimum,
                               UInt64& maximum) noexcept
        {
            if (values == nullptr || count == 0)
            {
                minimum = 0;
                maximum = 0;
                return;
            }
            UInt64 low = values[0];
            UInt64 high = values[0];
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] < low) { low = values[index]; }
                if (values[index] > high) { high = values[index]; }
            }
            minimum = low;
            maximum = high;
        }
        /// <summary>极差（最大值减最小值）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>极差；空数组返回 0。</returns>
        [[nodiscard]] static Int32 Spread(const Int32* values, SizeType count) noexcept
        {
            Int32 minimum = 0;
            Int32 maximum = 0;
            ScanInt32(values, count, minimum, maximum);
            return count == 0 ? 0 : maximum - minimum;
        }
        /// <summary>判断数组是否全部相等。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>全部相等（或元素不足两个）返回 true。</returns>
        [[nodiscard]] static bool AllEqual(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return true; }
            const Int32 first = values[0];
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] != first) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_MINMAXPAIRSCAN_H
