// ============================================================================
//  ASL/Algorithms/InversionCountFast.h
// 逆序对计数快速路径：自底向上归并 + 左右半区逆序增量
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  排名偏差、协作过滤相似度与排序距离需要统计逆序对数量，暴力双重循环
//  为 O(n²)。本文件使用迭代式自底向上归并排序：合并时若右半区元素更小，
//  则左半区剩余的所有元素都与它构成逆序，一次性累加 mid-left；每层只做
//  线性合并，总时间 O(n log n)，外部工作区仅需与输入等长。
// ============================================================================
#ifndef ASL_ALGORITHMS_INVERSIONCOUNTFAST_H
#define ASL_ALGORITHMS_INVERSIONCOUNTFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Algorithms
{
    /// <summary>逆序对计数与相邻交换距离计算工具。</summary>
    class InversionCountFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InversionCountFast() = delete;

        /// <summary>统计逆序对数量（i&lt;j 且 data[i]&gt;data[j]）。</summary>
        /// <typeparam name="T">支持小于比较与拷贝赋值的类型。</typeparam>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="workspace">长度至少为 count 的外部工作区。</param>
        /// <param name="inversions">成功时写入逆序对数量。</param>
        /// <returns>成功返回 true；count&gt;1 且空指针时返回 false 且不改输出。</returns>
        template <typename T>
        [[nodiscard]] static bool Count(const T* data, SizeType count,
                                          T* workspace, UInt64& inversions)
        {
            if (count < 2) { inversions = 0; return true; }
            if (data == nullptr || workspace == nullptr) { return false; }
            Collections::List<T> buffer;
            buffer.Resize(count);
            T* source = &buffer[0];
            for (SizeType i = 0; i < count; ++i) { source[i] = data[i]; }
            T* target = workspace;
            UInt64 total = 0;
            for (SizeType width = 1; width < count; width *= 2)
            {
                for (SizeType left = 0; left < count; left += width * 2)
                {
                    SizeType middle = left + width;
                    if (middle > count) { middle = count; }
                    SizeType right = left + width * 2;
                    if (right > count) { right = count; }
                    SizeType i = left;
                    SizeType j = middle;
                    SizeType out = left;
                    while (i < middle && j < right)
                    {
                        if (source[j] < source[i])
                        {
                            target[out++] = source[j++];
                            total += static_cast<UInt64>(middle - i);
                        }
                        else
                        {
                            target[out++] = source[i++];
                        }
                    }
                    while (i < middle) { target[out++] = source[i++]; }
                    while (j < right) { target[out++] = source[j++]; }
                }
                T* swap = source;
                source = target;
                target = swap;
            }
            inversions = total;
            return true;
        }

        /// <summary>以小规模朴素比较统计逆序对（用于小数组或对拍）。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>逆序对数量；空指针或不足两个元素返回 0。</returns>
        template <typename T>
        [[nodiscard]] static UInt64 CountNaive(const T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType j = i + 1; j < count; ++j)
                {
                    if (data[j] < data[i]) { ++total; }
                }
            }
            return total;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_INVERSIONCOUNTFAST_H
