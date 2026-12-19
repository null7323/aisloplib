// ============================================================================
//  ASL/Algorithms/TopKFast.h
//  Top-K 选择快速路径：容量 k 的堆筛选 + 输出有序前 k 项
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  榜单统计、延迟百分位与异常值提取常只需要最大的 k 个（或最小的 k 个）
//  元素而不必全量排序。本文件维护大小为 k 的堆：遍历输入一次，只有优于
//  当前堆顶的元素才替换，时间 O(n log k)、额外空间 O(k)，最后把堆内元素
//  按序写出到调用方缓冲。
// ============================================================================
#ifndef ASL_ALGORITHMS_TOPKFAST_H
#define ASL_ALGORITHMS_TOPKFAST_H

#include "../Core/Types.h"
#include "../Collections/BinaryHeapFast.h"
#include "../Collections/List.h"

namespace ASL::Algorithms
{
    /// <summary>从数组中选择最大的 or 最小的 k 个元素。</summary>
    class TopKFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TopKFast() = delete;

        /// <summary>选出最大的 k 个元素并按降序写入输出。</summary>
        /// <typeparam name="T">元素类型，须可拷贝赋值。</typeparam>
        /// <typeparam name="TComparison">升序比较器（a 小于 b 返回 true）。</typeparam>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">需要选出的个数；0 返回 0，大于 count 按 count 处理。</param>
        /// <param name="output">输出缓冲，容量至少 min(k, count)。</param>
        /// <param name="comparison">升序比较器。</param>
        /// <returns>实际写出元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType Largest(const T* data, SizeType count, SizeType k,
                                 T* output, TComparison comparison)
        {
            if (data == nullptr || output == nullptr || count == 0 || k == 0) { return 0; }
            if (k > count) { k = count; }
            auto reversed = [&](const T& a, const T& b) { return comparison(b, a); };
            Collections::List<T> heap;
            heap.Resize(k);
            T* buffer = &heap[0];
            SizeType heapSize = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                T value = data[i];
                if (heapSize < k)
                {
                    (void)Collections::BinaryHeapFast::Push(buffer, heapSize, k,
                                                            std::move(value), reversed);
                }
                else if (comparison(buffer[0], value))
                {
                    T ignored;
                    (void)Collections::BinaryHeapFast::Pop(buffer, heapSize, ignored, reversed);
                    (void)Collections::BinaryHeapFast::Push(buffer, heapSize, k,
                                                            std::move(value), reversed);
                }
            }
            for (SizeType i = heapSize; i > 0; --i)
            {
                T out;
                (void)Collections::BinaryHeapFast::Pop(buffer, heapSize, out, reversed);
                output[i - 1] = out;
            }
            return k;
        }

        /// <summary>选出最小的 k 个元素并按升序写入输出。</summary>
        /// <typeparam name="T">元素类型，须可拷贝赋值。</typeparam>
        /// <typeparam name="TComparison">升序比较器（a 小于 b 返回 true）。</typeparam>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">需要选出的个数；0 返回 0，大于 count 按 count 处理。</param>
        /// <param name="output">输出缓冲，容量至少 min(k, count)。</param>
        /// <param name="comparison">升序比较器。</param>
        /// <returns>实际写出元素个数。</returns>
        template <typename T, typename TComparison>
        static SizeType Smallest(const T* data, SizeType count, SizeType k,
                                  T* output, TComparison comparison)
        {
            if (data == nullptr || output == nullptr || count == 0 || k == 0) { return 0; }
            if (k > count) { k = count; }
            Collections::List<T> heap;
            heap.Resize(k);
            T* buffer = &heap[0];
            SizeType heapSize = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                T value = data[i];
                if (heapSize < k)
                {
                    (void)Collections::BinaryHeapFast::Push(buffer, heapSize, k,
                                                            std::move(value), comparison);
                }
                else if (comparison(value, buffer[0]))
                {
                    T ignored;
                    (void)Collections::BinaryHeapFast::Pop(buffer, heapSize, ignored, comparison);
                    (void)Collections::BinaryHeapFast::Push(buffer, heapSize, k,
                                                            std::move(value), comparison);
                }
            }
            const SizeType written = heapSize;
            for (SizeType i = written; i > 0; --i)
            {
                T out;
                (void)Collections::BinaryHeapFast::Pop(buffer, heapSize, out, comparison);
                output[i - 1] = out;
            }
            return written;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_TOPKFAST_H
