// ASL/Algorithms/TwoPointerKernels.h
// 有序双指针与原地分区内核
#ifndef ASL_ALGORITHMS_TWOPOINTERKERNELS_H
#define ASL_ALGORITHMS_TWOPOINTERKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>有序双指针与原地分区内核内核。</summary>
    class TwoPointerKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TwoPointerKernels() = delete;
        /// <summary>在有序数组中查找和等于目标的一对下标。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="target">目标和。</param>
        /// <param name="left">输出左下标。</param>
        /// <param name="right">输出右下标。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool SumTarget(const Int32* data, SizeType length, Int32 target, SizeType& left, SizeType& right) noexcept
        {
            if (data == nullptr || length < 2) { return false; }
            SizeType lo = 0, hi = length - 1;
            while (lo < hi)
            {
                const Int64 sum = static_cast<Int64>(data[lo]) + static_cast<Int64>(data[hi]);
                if (sum == target) { left = lo; right = hi; return true; }
                if (sum < target) { ++lo; } else { --hi; }
            }
            return false;
        }
        /// <summary>统计有序数组中和为目标的下标对数量。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="target">目标和。</param>
        /// <returns>下标对数量。</returns>
        [[nodiscard]] static SizeType CountPairs(const Int32* data, SizeType length, Int32 target) noexcept
        {
            if (data == nullptr || length < 2) { return 0; }
            SizeType count = 0, lo = 0, hi = length - 1;
            while (lo < hi)
            {
                const Int64 sum = static_cast<Int64>(data[lo]) + static_cast<Int64>(data[hi]);
                if (sum == target)
                {
                    SizeType lc = 1, rc = 1;
                    while (lo + lc < hi && data[lo + lc] == data[lo]) { ++lc; }
                    while (hi - rc > lo && data[hi - rc] == data[hi]) { ++rc; }
                    if (lo + lc == hi + 1 - rc) { count += lc * (lc - 1) / 2; }
                    else { count += lc * rc; }
                    lo += lc; hi -= rc;
                }
                else if (sum < target) { ++lo; }
                else { --hi; }
            }
            return count;
        }
        /// <summary>求柱状图两线最大盛水量。</summary>
        /// <param name="heights">高度数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>最大面积。</returns>
        [[nodiscard]] static Int64 MaxArea(const Int32* heights, SizeType length) noexcept
        {
            if (heights == nullptr || length < 2) { return 0; }
            SizeType lo = 0, hi = length - 1;
            Int64 best = 0;
            while (lo < hi)
            {
                const Int32 h = (heights[lo] < heights[hi]) ? heights[lo] : heights[hi];
                const Int64 area = static_cast<Int64>(h) * static_cast<Int64>(hi - lo);
                if (area > best) { best = area; }
                if (heights[lo] < heights[hi]) { ++lo; } else { --hi; }
            }
            return best;
        }
        /// <summary>原地去重有序数组并返回唯一元素个数。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>去重后长度。</returns>
        static SizeType UniqueInPlace(Int32* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType write = 1;
            for (SizeType i = 1; i < length; ++i)
            {
                if (data[i] != data[write - 1]) { data[write++] = data[i]; }
            }
            return write;
        }
    };
}
#endif  // ASL_ALGORITHMS_TWOPOINTERKERNELS_H
