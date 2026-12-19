// ============================================================================
//  ASL/Algorithms/SortedSetOpsFast.h
//  有序数组集合运算：原地去重 + 归并 / 并 / 交 / 差（单遍线性）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  倒排列表合并、时间线对齐与去重索引常需要在小规模有序数组上做并交差。
//  借助哈希集合会失去顺序并额外分配；本文件所有操作只做单遍双指针推进，
//  零额外分配（输出写入调用方缓冲），去重采用原地覆盖，适合缓存友好的
//  批量后处理。
// ============================================================================
#ifndef ASL_ALGORITHMS_SORTEDSETOPSFAST_H
#define ASL_ALGORITHMS_SORTEDSETOPSFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>有序数组去重与集合运算。</summary>
    class SortedSetOpsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SortedSetOpsFast() = delete;

        /// <summary>原地去除已排序数组中的相邻重复元素。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">已按比较器排序的可写数组。</param>
        /// <param name="count">原始元素个数。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>去重后的元素个数（前缀有效）。</returns>
        template <typename T, typename TComparison>
        static SizeType UniqueInPlace(T* data, SizeType count,
                                       TComparison comparison)
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType write = 1;
            for (SizeType read = 1; read < count; ++read)
            {
                if (comparison(data[write - 1], data[read]) ||
                    comparison(data[read], data[write - 1]))
                {
                    if (write != read) { data[write] = data[read]; }
                    ++write;
                }
            }
            return write;
        }

        /// <summary>归并两个有序数组（保留重复）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="left">左有序数组。</param>
        /// <param name="leftCount">左数组长度。</param>
        /// <param name="right">右有序数组。</param>
        /// <param name="rightCount">右数组长度。</param>
        /// <param name="output">输出缓冲，容量至少 leftCount+rightCount。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>输出元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType Merge(const T* left, SizeType leftCount,
                               const T* right, SizeType rightCount,
                               T* output, TComparison comparison)
        {
            SizeType i = 0, j = 0, out = 0;
            while (i < leftCount && j < rightCount)
            {
                if (comparison(right[j], left[i])) { output[out++] = right[j++]; }
                else { output[out++] = left[i++]; }
            }
            while (i < leftCount) { output[out++] = left[i++]; }
            while (j < rightCount) { output[out++] = right[j++]; }
            return out;
        }

        /// <summary>求两个有序数组的并集（去重）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="left">左有序数组。</param>
        /// <param name="leftCount">左数组长度。</param>
        /// <param name="right">右有序数组。</param>
        /// <param name="rightCount">右数组长度。</param>
        /// <param name="output">输出缓冲，容量至少 leftCount+rightCount。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>并集元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType Union(const T* left, SizeType leftCount,
                               const T* right, SizeType rightCount,
                               T* output, TComparison comparison)
        {
            SizeType i = 0, j = 0, out = 0;
            while (i < leftCount || j < rightCount)
            {
                T value;
                if (j >= rightCount) { value = left[i++]; }
                else if (i >= leftCount) { value = right[j++]; }
                else if (comparison(right[j], left[i])) { value = right[j++]; }
                else if (comparison(left[i], right[j])) { value = left[i++]; }
                else
                {
                    value = left[i];
                    ++i;
                    ++j;
                }
                if (out == 0 || comparison(output[out - 1], value) ||
                    comparison(value, output[out - 1]))
                {
                    output[out++] = value;
                }
            }
            return out;
        }

        /// <summary>求两个有序数组的交集（每个值只出现一次）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="left">左有序数组。</param>
        /// <param name="leftCount">左数组长度。</param>
        /// <param name="right">右有序数组。</param>
        /// <param name="rightCount">右数组长度。</param>
        /// <param name="output">输出缓冲，容量至少 min(leftCount, rightCount)。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>交集元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType Intersect(const T* left, SizeType leftCount,
                                   const T* right, SizeType rightCount,
                                   T* output, TComparison comparison)
        {
            SizeType i = 0, j = 0, out = 0;
            while (i < leftCount && j < rightCount)
            {
                if (comparison(left[i], right[j])) { ++i; }
                else if (comparison(right[j], left[i])) { ++j; }
                else
                {
                    if (out == 0 || comparison(output[out - 1], left[i]) ||
                        comparison(left[i], output[out - 1]))
                    {
                        output[out++] = left[i];
                    }
                    ++i;
                    ++j;
                }
            }
            return out;
        }

        /// <summary>求差集 left \ right（保留 left 中不属于 right 的元素，去重）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="left">左有序数组。</param>
        /// <param name="leftCount">左数组长度。</param>
        /// <param name="right">右有序数组。</param>
        /// <param name="rightCount">右数组长度。</param>
        /// <param name="output">输出缓冲，容量至少 leftCount。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>差集元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType Difference(const T* left, SizeType leftCount,
                                    const T* right, SizeType rightCount,
                                    T* output, TComparison comparison)
        {
            SizeType i = 0, j = 0, out = 0;
            while (i < leftCount)
            {
                while (j < rightCount && comparison(right[j], left[i])) { ++j; }
                if (j < rightCount && !comparison(left[i], right[j]) &&
                    !comparison(right[j], left[i]))
                {
                    ++i;
                    continue;
                }
                if (out == 0 || comparison(output[out - 1], left[i]) ||
                    comparison(left[i], output[out - 1]))
                {
                    output[out++] = left[i];
                }
                ++i;
            }
            return out;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_SORTEDSETOPSFAST_H
