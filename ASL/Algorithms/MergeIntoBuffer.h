// ASL/Algorithms/MergeIntoBuffer.h
// 两段有序序列的合并
#ifndef ASL_ALGORITHMS_MERGEINTOBUFFER_H
#define ASL_ALGORITHMS_MERGEINTOBUFFER_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把两段已排序数据合并到独立缓冲，或就地轻量合并。</summary>
    /// <remarks>
    /// 独立缓冲版本对相等元素先取左侧，因此合并结果是稳定的；
    /// 就地版本用"逐元素插入"代替临时数组，移动次数是 O(n^2) 最坏，
    /// 但不需要任何额外内存，适合两段都很短或已经基本交错的情况。
    /// </remarks>
    class MergeIntoBuffer final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MergeIntoBuffer() = delete;
        /// <summary>把两段有序序列稳定合并到目标缓冲。</summary>
        /// <param name="destination">目标缓冲，容量不小于两段长度之和。</param>
        /// <param name="left">左段起始位置。</param>
        /// <param name="leftCount">左段元素个数。</param>
        /// <param name="right">右段起始位置。</param>
        /// <param name="rightCount">右段元素个数。</param>
        /// <returns>写入的元素个数；指针为空或任一段非法时按可用长度写入。</returns>
        static SizeType Apply(Int32* destination, const Int32* left, SizeType leftCount,
                              const Int32* right, SizeType rightCount) noexcept
        {
            if (destination == nullptr) { return 0; }
            if (left == nullptr) { leftCount = 0; }
            if (right == nullptr) { rightCount = 0; }
            SizeType leftIndex = 0;
            SizeType rightIndex = 0;
            SizeType written = 0;
            while (leftIndex < leftCount && rightIndex < rightCount)
            {
                if (StableChoose(left[leftIndex], right[rightIndex]))
                {
                    destination[written] = left[leftIndex];
                    ++leftIndex;
                }
                else
                {
                    destination[written] = right[rightIndex];
                    ++rightIndex;
                }
                ++written;
            }
            while (leftIndex < leftCount) { destination[written++] = left[leftIndex++]; }
            while (rightIndex < rightCount) { destination[written++] = right[rightIndex++]; }
            return written;
        }
        /// <summary>就地合并 data[0, middle) 与 data[middle, count) 两段有序数据。</summary>
        /// <param name="data">数组，两段各自有序；会被改写。</param>
        /// <param name="middle">右段起点，同时是左段长度。</param>
        /// <param name="count">数组元素个数。</param>
        /// <returns>元素移动次数；参数非法时返回 0。</returns>
        static SizeType MergeSortedInPlaceLite(Int32* data, SizeType middle,
                                              SizeType count) noexcept
        {
            if (data == nullptr || middle == 0 || middle >= count) { return 0; }
            SizeType moves = 0;
            for (SizeType index = middle; index < count; ++index)
            {
                const Int32 value = data[index];
                SizeType hole = index;
                while (hole > 0 && data[hole - 1] > value)
                {
                    data[hole] = data[hole - 1];
                    --hole;
                    ++moves;
                }
                if (hole != index) { data[hole] = value; }
            }
            return moves;
        }
        /// <summary>判断左段元素是否应当先输出（相等时取左侧）。</summary>
        /// <param name="leftValue">左段当前元素。</param>
        /// <param name="rightValue">右段当前元素。</param>
        /// <returns>左段不大于右段时返回 true。</returns>
        [[nodiscard]] static bool StableChoose(Int32 leftValue, Int32 rightValue) noexcept
        {
            return leftValue <= rightValue;
        }
    };
}
#endif  // ASL_ALGORITHMS_MERGEINTOBUFFER_H
