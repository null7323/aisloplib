// ASL/Algorithms/RangeKernels.h
// 区间与数值钳制内核
#ifndef ASL_ALGORITHMS_RANGEKERNELS_H
#define ASL_ALGORITHMS_RANGEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>区间与数值钳制内核工具。</summary>
    class RangeKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RangeKernels() = delete;
        /// <summary>把值钳制到闭区间（自动交换反序边界）。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>钳制结果。</returns>
        [[nodiscard]] static Int32 Clamp(Int32 value, Int32 low, Int32 high) noexcept
        {
            if (low > high) { const Int32 temporary = low; low = high; high = temporary; }
            if (value < low) { return low; }
            if (value > high) { return high; }
            return value;
        }
        /// <summary>判断两个闭区间是否重叠（端点相接视为重叠）。</summary>
        /// <param name="firstStart">第一区间起点。</param>
        /// <param name="firstEnd">第一区间终点。</param>
        /// <param name="secondStart">第二区间起点。</param>
        /// <param name="secondEnd">第二区间终点。</param>
        /// <returns>重叠返回 true。</returns>
        [[nodiscard]] static bool Overlaps(Int32 firstStart, Int32 firstEnd,
                                            Int32 secondStart, Int32 secondEnd) noexcept
        {
            const Int64 left = firstStart > secondStart ? firstStart : secondStart;
            const Int64 right = firstEnd < secondEnd ? firstEnd : secondEnd;
            return left <= right;
        }
        /// <summary>计算两个闭区间重叠元素个数。</summary>
        /// <param name="firstStart">第一区间起点。</param>
        /// <param name="firstEnd">第一区间终点。</param>
        /// <param name="secondStart">第二区间起点。</param>
        /// <param name="secondEnd">第二区间终点。</param>
        /// <returns>重叠元素个数；不重叠返回 0。</returns>
        [[nodiscard]] static Int64 OverlapLength(Int32 firstStart, Int32 firstEnd,
                                                 Int32 secondStart, Int32 secondEnd) noexcept
        {
            const Int64 left = firstStart > secondStart ? firstStart : secondStart;
            const Int64 right = firstEnd < secondEnd ? firstEnd : secondEnd;
            return right < left ? 0 : right - left + 1;
        }
        /// <summary>归并升序闭区间（使用 64 位比较避免溢出）。</summary>
        /// <param name="starts">区间起点数组。</param>
        /// <param name="ends">区间终点数组。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="outStarts">输出起点数组。</param>
        /// <param name="outEnds">输出终点数组。</param>
        /// <returns>归并后区间个数。</returns>
        static SizeType MergeIntervals(const Int32* starts, const Int32* ends, SizeType count,
                                       Int32* outStarts, Int32* outEnds) noexcept
        {
            if (starts == nullptr || ends == nullptr || count == 0) { return 0; }
            SizeType used = 0;
            Int32 currentStart = starts[0], currentEnd = ends[0];
            for (SizeType i = 1; i < count; ++i)
            {
                if (static_cast<Int64>(starts[i]) <= static_cast<Int64>(currentEnd) + 1)
                {
                    if (ends[i] > currentEnd) { currentEnd = ends[i]; }
                }
                else
                {
                    outStarts[used] = currentStart;
                    outEnds[used] = currentEnd;
                    ++used;
                    currentStart = starts[i];
                    currentEnd = ends[i];
                }
            }
            outStarts[used] = currentStart;
            outEnds[used] = currentEnd;
            return used + 1;
        }
        /// <summary>给整型数组整体加常量（饱和到 Int32）。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="delta">增量。</param>
        /// <returns>处理元素个数。</returns>
        static SizeType Shift(Int32* values, SizeType count, Int32 delta) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 shifted = static_cast<Int64>(values[i]) + delta;
                values[i] = shifted > 2147483647ll ? 2147483647
                          : shifted < -2147483648ll ? static_cast<Int32>(-2147483647ll - 1)
                          : static_cast<Int32>(shifted);
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_RANGEKERNELS_H
