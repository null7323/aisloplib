// ============================================================================
//  ASL/Collections/BinaryHeapFast.h
//  连续数组二叉堆快速路径：O(n) 建堆、上浮/下沉、原地堆排序
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  优先队列、Top-K 与事件调度器的核心是堆操作。若先用容器逐个插入建堆，
//  需要 O(n log n) 次比较与搬运；本文件直接对连续数组做自底向上下沉的
//  O(n) 堆化，并提供无分配 Push/Pop、Top 与原地堆排序。比较器约定
//  comp(a, b) 表示 a 的优先级低于 b（小于返回 true），堆顶为最大元素。
// ============================================================================
#ifndef ASL_COLLECTIONS_BINARYHEAPFAST_H
#define ASL_COLLECTIONS_BINARYHEAPFAST_H

#include "../Core/Types.h"

#include <utility>

namespace ASL::Collections
{
    /// <summary>基于连续数组的二叉堆算法集合。</summary>
    class BinaryHeapFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinaryHeapFast() = delete;

        /// <summary>自底向上原地堆化，复杂度 O(n)。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">连续数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="comparison">comp(a,b) 为 true 表示 a 优先级低于 b。</param>
        template <typename T, typename TComparison>
        static void Heapify(T* data, SizeType count, TComparison comparison)
        {
            if (data == nullptr || count < 2) { return; }
            for (SizeType start = count / 2; start > 0; --start)
            {
                SiftDown(data, start - 1, count, comparison);
            }
        }

        /// <summary>向已堆化数组追加一个元素并保持堆性质。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">堆数组（调用后 count 增加 1）。</param>
        /// <param name="count">当前元素个数，成功时自增。</param>
        /// <param name="capacity">数组容量上限。</param>
        /// <param name="value">待插入元素（按移动写入）。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>容量允许并插入成功返回 true；已满或 data 为空返回 false。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static bool Push(T* data, SizeType& count, SizeType capacity,
                                        T&& value, TComparison comparison)
        {
            if (data == nullptr || count >= capacity) { return false; }
            SizeType index = count;
            data[index] = std::move(value);
            ++count;
            while (index > 0)
            {
                const SizeType parent = (index - 1) / 2;
                if (!comparison(data[parent], data[index])) { break; }
                Swap(data[parent], data[index]);
                index = parent;
            }
            return true;
        }

        /// <summary>弹出堆顶元素并保持堆性质。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">堆数组。</param>
        /// <param name="count">当前元素个数，成功时自减。</param>
        /// <param name="out">成功时写入堆顶元素；空堆保持不变。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>非空并弹出成功返回 true；空堆返回 false。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static bool Pop(T* data, SizeType& count, T& out,
                                       TComparison comparison)
        {
            if (data == nullptr || count == 0) { return false; }
            out = std::move(data[0]);
            --count;
            if (count > 0)
            {
                data[0] = std::move(data[count]);
                SiftDown(data, 0, count, comparison);
            }
            return true;
        }

        /// <summary>读取堆顶元素引用。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="data">堆数组（非空）。</param>
        /// <returns>堆顶元素的常量引用。</returns>
        template <typename T>
        [[nodiscard]] static const T& Top(const T* data) noexcept
        {
            return data[0];
        }

        /// <summary>检查数组是否满足堆性质。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>满足堆性质返回 true（0/1 个元素恒为 true）。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static bool IsHeap(const T* data, SizeType count,
                                          TComparison comparison)
        {
            if (data == nullptr || count < 2) { return true; }
            for (SizeType child = 1; child < count; ++child)
            {
                const SizeType parent = (child - 1) / 2;
                if (comparison(data[parent], data[child])) { return false; }
            }
            return true;
        }

        /// <summary>原地堆排序：按比较器升序（comp 语义）排列整个数组。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        template <typename T, typename TComparison>
        static void Sort(T* data, SizeType count, TComparison comparison)
        {
            if (data == nullptr || count < 2) { return; }
            Heapify(data, count, comparison);
            for (SizeType end = count; end > 1; --end)
            {
                Swap(data[0], data[end - 1]);
                SiftDown(data, 0, end - 1, comparison);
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
        static void SiftDown(T* data, SizeType start, SizeType count,
                              TComparison comparison)
        {
            SizeType root = start;
            for (;;)
            {
                const SizeType left = root * 2 + 1;
                if (left >= count) { return; }
                SizeType best = left;
                const SizeType right = left + 1;
                if (right < count && comparison(data[left], data[right]))
                {
                    best = right;
                }
                if (!comparison(data[root], data[best])) { return; }
                Swap(data[root], data[best]);
                root = best;
            }
        }
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_BINARYHEAPFAST_H
