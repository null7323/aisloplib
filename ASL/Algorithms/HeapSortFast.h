// ============================================================================
//  ASL/Algorithms/HeapSortFast.h
//  原地堆排序快速路径：下沉建堆 + 最大堆逐个交换
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  不需要额外缓冲且要避免快排最坏退化的场景适合堆排序。本文件以泛型
//  比较实现原地升序/降序堆排序，额外空间 O(1)，另提供最大堆性质检查，
//  便于验证排序与优先队列状态。
// ============================================================================
#ifndef ASL_ALGORITHMS_HEAPSORTFAST_H
#define ASL_ALGORITHMS_HEAPSORTFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>原地堆排序与最大堆检查工具。</summary>
    class HeapSortFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeapSortFast() = delete;

        /// <summary>原地按升序排序（最大堆提取到尾部）。</summary>
        /// <typeparam name="T">支持小于比较与移动的类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        template <typename T>
        static void Sort(T* data, SizeType count)
        {
            if (data == nullptr || count < 2) { return; }
            for (SizeType start = count / 2; start > 0; --start)
            {
                SiftDown(data, start - 1, count);
            }
            for (SizeType end = count; end > 1; --end)
            {
                T temp = data[0];
                data[0] = data[end - 1];
                data[end - 1] = temp;
                SiftDown(data, 0, end - 1);
            }
        }

        /// <summary>原地按降序排序（最小堆提取到尾部）。</summary>
        /// <typeparam name="T">支持小于比较与移动的类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        template <typename T>
        static void SortDescending(T* data, SizeType count)
        {
            if (data == nullptr || count < 2) { return; }
            for (SizeType start = count / 2; start > 0; --start)
            {
                SiftDownMin(data, start - 1, count);
            }
            for (SizeType end = count; end > 1; --end)
            {
                T temp = data[0];
                data[0] = data[end - 1];
                data[end - 1] = temp;
                SiftDownMin(data, 0, end - 1);
            }
        }

        /// <summary>检查数组是否满足最大堆性质。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>所有父节点都不小于子节点返回 true；空数组返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool IsMaxHeap(const T* data,
                                              SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[(i - 1) / 2] < data[i]) { return false; }
            }
            return true;
        }

    private:
        template <typename T>
        static void SiftDown(T* data, SizeType index, SizeType size)
        {
            while (true)
            {
                SizeType child = index * 2 + 1;
                if (child >= size) { break; }
                const SizeType right = child + 1;
                if (right < size && data[child] < data[right]) { child = right; }
                if (!(data[index] < data[child])) { break; }
                T temp = data[index];
                data[index] = data[child];
                data[child] = temp;
                index = child;
            }
        }

        template <typename T>
        static void SiftDownMin(T* data, SizeType index, SizeType size)
        {
            while (true)
            {
                SizeType child = index * 2 + 1;
                if (child >= size) { break; }
                const SizeType right = child + 1;
                if (right < size && data[right] < data[child]) { child = right; }
                if (!(data[child] < data[index])) { break; }
                T temp = data[index];
                data[index] = data[child];
                data[child] = temp;
                index = child;
            }
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_HEAPSORTFAST_H
