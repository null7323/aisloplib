// ASL/Algorithms/WindowSumFast.h
// 定宽滑窗求和
#ifndef ASL_ALGORITHMS_WINDOWSUMFAST_H
#define ASL_ALGORITHMS_WINDOWSUMFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>定宽滑动窗口的和、单窗查询与最大窗口。</summary>
    /// <remarks>
    /// 第一窗按累加算，之后每窗只做一次加一次减，代价与窗口宽度无关；
    /// 累加器用 64 位，窗口再宽也不会因为 Int32 相加而溢出。
    /// 输出元素个数是 count - window + 1，窗口宽于数组或宽度为 0 时返回 0，
    /// 调用方据此判断结果缓冲是否有效。
    /// </remarks>
    class WindowSumFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WindowSumFast() = delete;
        /// <summary>求所有窗口的和。</summary>
        /// <param name="destination">目标数组，长度不小于 count - window + 1。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，必须大于 0 且不大于 count。</param>
        /// <returns>写入的窗口个数。</returns>
        static SizeType Apply(Int64* destination, const Int32* source, SizeType count,
                              SizeType window) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            if (window == 0 || window > count) { return 0; }
            Int64 running = 0;
            for (SizeType index = 0; index < window; ++index) { running += source[index]; }
            destination[0] = running;
            for (SizeType start = 1; start + window <= count; ++start)
            {
                running += source[start + window - 1];
                running -= source[start - 1];
                destination[start] = running;
            }
            return count - window + 1;
        }
        /// <summary>求指定起点窗口的和。</summary>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，必须大于 0。</param>
        /// <param name="start">窗口起点。</param>
        /// <returns>窗口内元素之和；越界时返回 0。</returns>
        [[nodiscard]] static Int64 At(const Int32* source, SizeType count, SizeType window,
                                      SizeType start) noexcept
        {
            if (source == nullptr || window == 0 || start >= count) { return 0; }
            if (count - start < window) { return 0; }
            Int64 running = 0;
            for (SizeType index = start; index < start + window; ++index)
            {
                running += source[index];
            }
            return running;
        }
        /// <summary>求和最大的窗口起点。</summary>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，必须大于 0 且不大于 count。</param>
        /// <param name="bestSum">输出最大窗口和，参数非法时写 0。</param>
        /// <returns>最大窗口的起点；参数非法时返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType MaxWindow(const Int32* source, SizeType count, SizeType window,
                                                Int64& bestSum) noexcept
        {
            bestSum = 0;
            if (source == nullptr || window == 0 || window > count) { return InvalidIndex; }
            Int64 running = 0;
            for (SizeType index = 0; index < window; ++index) { running += source[index]; }
            Int64 largest = running;
            SizeType best = 0;
            for (SizeType start = 1; start + window <= count; ++start)
            {
                running += source[start + window - 1];
                running -= source[start - 1];
                if (running > largest)
                {
                    largest = running;
                    best = start;
                }
            }
            bestSum = largest;
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_WINDOWSUMFAST_H
