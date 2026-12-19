// ============================================================================
//  ASL/Algorithms/PartitionFast.h
//  原地划分与快速选择：荷兰国旗三路划分 + 中位主元 quickselect
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  大量重复键的排序与 Top-K 若直接用普通二路划分会退化为 O(n^2)；
//  std::nth_element 风格的选择算法也需要线性期望时间。本文件提供三路
//  划分把小于/等于/大于主元分别聚到三段（返回两处边界），并在快速选择
//  中复用三路划分跳过全部等于主元的元素，重复键密集时依然快速收敛。
// ============================================================================
#ifndef ASL_ALGORITHMS_PARTITIONFAST_H
#define ASL_ALGORITHMS_PARTITIONFAST_H

#include "../Core/Types.h"

#include <utility>

namespace ASL::Algorithms
{
    /// <summary>原地数组划分与第 k 小选择算法。</summary>
    class PartitionFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PartitionFast() = delete;

        /// <summary>荷兰国旗三路划分：小于主元、等于主元、大于主元。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值与拷贝。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">可写数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="pivot">主元值（按值传入，避免原地搬移影响比较）。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <param name="lessEnd">输出：小于主元区间的结束下标（等于区起点）。</param>
        /// <param name="greaterBegin">输出：大于主元区间的起始下标（等于区终点）。</param>
        /// <returns>等于主元的元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType ThreeWay(T* data, SizeType count, const T& pivot,
                                  TComparison comparison,
                                  SizeType& lessEnd, SizeType& greaterBegin)
        {
            SizeType less = 0;
            SizeType current = 0;
            SizeType greater = count;
            while (current < greater)
            {
                if (comparison(data[current], pivot))
                {
                    Swap(data[less++], data[current++]);
                }
                else if (comparison(pivot, data[current]))
                {
                    Swap(data[current], data[--greater]);
                }
                else
                {
                    ++current;
                }
            }
            lessEnd = less;
            greaterBegin = greater;
            return greater - less;
        }

        /// <summary>将数组重排，使下标 nth 处元素等于整体排序后的该位置元素。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值与拷贝。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">可写数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="nth">目标下标，须小于 count。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        template <typename T, typename TComparison>
        static void NthElement(T* data, SizeType count, SizeType nth,
                                TComparison comparison)
        {
            if (data == nullptr || count < 2 || nth >= count) { return; }
            SizeType first = 0;
            SizeType last = count;
            while (last - first > 24)
            {
                const T pivot = MedianOfThree(data, first, last, comparison);
                SizeType lessEnd = 0;
                SizeType greaterBegin = 0;
                ThreeWay(data + first, last - first, pivot, comparison,
                         lessEnd, greaterBegin);
                const SizeType globalLess = first + lessEnd;
                const SizeType globalGreater = first + greaterBegin;
                if (nth < globalLess) { last = globalLess; }
                else if (nth >= globalGreater) { first = globalGreater; }
                else { return; }
            }
            for (SizeType i = first + 1; i < last; ++i)
            {
                T item = data[i];
                SizeType j = i;
                while (j > first && comparison(item, data[j - 1]))
                {
                    data[j] = data[j - 1];
                    --j;
                }
                data[j] = item;
            }
        }

    private:
        template <typename T>
        static void Swap(T& a, T& b)
        {
            T temp = std::move(a);
            a = std::move(b);
            b = std::move(temp);
        }

        template <typename T, typename TComparison>
        static T MedianOfThree(T* data, SizeType first, SizeType last,
                                TComparison comparison)
        {
            const SizeType middle = first + (last - first) / 2;
            if (comparison(data[middle], data[first]))
            {
                Swap(data[middle], data[first]);
            }
            if (comparison(data[last - 1], data[middle]))
            {
                Swap(data[last - 1], data[middle]);
                if (comparison(data[middle], data[first]))
                {
                    Swap(data[middle], data[first]);
                }
            }
            return data[middle];
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_PARTITIONFAST_H
