// ASL/Algorithms/MergeSortedInPlace.h
// 原地归并两个相邻有序段
#ifndef ASL_ALGORITHMS_MERGESORTEDINPLACE_H
#define ASL_ALGORITHMS_MERGESORTEDINPLACE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>原地合并两个相邻的升序段。</summary>
    /// <remarks>
    /// 标准归并要一块与输入等长的辅助空间；这里走"二分 + 旋转"的原地路线：
    /// 取左段中点，在右段二分出它该在的位置，旋转中间两块使中点归位，
    /// 再对两侧递归。额外空间只有递归栈，代价是旋转带来的多次搬移。
    /// </remarks>
    class MergeSortedInPlace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MergeSortedInPlace() = delete;
        /// <summary>合并数组前部的两个相邻升序段。</summary>
        /// <param name="values">数组。</param>
        /// <param name="leftCount">左段长度。</param>
        /// <param name="rightCount">右段长度。</param>
        /// <returns>合并后的总长度。</returns>
        static SizeType Merge(Int32* values, SizeType leftCount, SizeType rightCount) noexcept
        {
            if (values == nullptr) { return 0; }
            MergeRecursive(values, 0, leftCount, leftCount + rightCount);
            return leftCount + rightCount;
        }
        /// <summary>合并区间 [begin, middle) 与 [middle, end)。</summary>
        /// <param name="values">数组。</param>
        /// <param name="begin">左段起点。</param>
        /// <param name="middle">分界点。</param>
        /// <param name="end">右段终点（不含）。</param>
        /// <returns>区间长度。</returns>
        static SizeType MergeRange(Int32* values, SizeType begin, SizeType middle,
                                   SizeType end) noexcept
        {
            if (values == nullptr || begin >= middle || middle >= end) { return end - begin; }
            MergeRecursive(values, begin, middle, end);
            return end - begin;
        }
        /// <summary>把区间 [begin, end) 以 middle 为轴整体旋转。</summary>
        /// <param name="values">数组。</param>
        /// <param name="begin">起点。</param>
        /// <param name="middle">旋转轴。</param>
        /// <param name="end">终点（不含）。</param>
        /// <returns>区间长度。</returns>
        static SizeType Rotate(Int32* values, SizeType begin, SizeType middle,
                               SizeType end) noexcept
        {
            if (values == nullptr || begin >= middle || middle >= end) { return end - begin; }
            Reverse(values, begin, middle);
            Reverse(values, middle, end);
            Reverse(values, begin, end);
            return end - begin;
        }
    private:
        /// <summary>翻转区间 [begin, end)。</summary>
        /// <param name="values">数组。</param>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点（不含）。</param>
        static void Reverse(Int32* values, SizeType begin, SizeType end) noexcept
        {
            SizeType left = begin;
            SizeType right = end - 1;
            while (left < right)
            {
                const Int32 swap = values[left];
                values[left] = values[right];
                values[right] = swap;
                ++left;
                --right;
            }
        }
        /// <summary>在升序区间内二分下界。</summary>
        /// <param name="values">数组。</param>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点（不含）。</param>
        /// <param name="target">目标值。</param>
        /// <returns>第一个不小于目标值的下标。</returns>
        static SizeType LowerBoundIndex(const Int32* values, SizeType begin, SizeType end,
                                        Int32 target) noexcept
        {
            while (begin < end)
            {
                const SizeType middle = begin + ((end - begin) >> 1);
                if (values[middle] < target) { begin = middle + 1; }
                else { end = middle; }
            }
            return begin;
        }
        /// <summary>递归归并。</summary>
        /// <param name="values">数组。</param>
        /// <param name="begin">左段起点。</param>
        /// <param name="middle">分界点。</param>
        /// <param name="end">右段终点（不含）。</param>
        static void MergeRecursive(Int32* values, SizeType begin, SizeType middle,
                                   SizeType end) noexcept
        {
            if (begin >= middle || middle >= end) { return; }
            if (end - begin == 2)
            {
                if (values[middle] < values[begin])
                {
                    const Int32 swap = values[begin];
                    values[begin] = values[middle];
                    values[middle] = swap;
                }
                return;
            }
            const SizeType leftCut = begin + (middle - begin) / 2;
            const Int32 pivot = values[leftCut];
            const SizeType rightCut = LowerBoundIndex(values, middle, end, pivot);
            const SizeType newMiddle = leftCut + (rightCut - middle);
            Rotate(values, leftCut, middle, rightCut);
            MergeRecursive(values, begin, leftCut, newMiddle);
            MergeRecursive(values, newMiddle, rightCut, end);
        }
    };
}
#endif  // ASL_ALGORITHMS_MERGESORTEDINPLACE_H
