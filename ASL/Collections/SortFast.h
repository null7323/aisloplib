// ============================================================================
//  ASL/Collections/SortFast.h
//  内省排序快速路径：小数组插入排序 + 三点取中快排 + 堆排序兜底
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  通用 List<T>::Sort 面向所有比较器与迭代器，难以针对连续原始数组做
//  专门的分支与尾递归消除。本文件提供零分配、原地内省排序：
//  * 长度 ≤ 24 的分区使用插入排序（对常见小列表近乎线性）；
//  * 大分区用三点取中选主元、Hoare 双向扫描、尾递归消除；
//  * 递归深度超过 2*floor(log2 n) 时切换堆排序，最坏 O(n log n)。
//  比较器必须满足严格弱序；不保证相等元素的原始顺序。
// ============================================================================
#ifndef ASL_COLLECTIONS_SORTFAST_H
#define ASL_COLLECTIONS_SORTFAST_H

#include "../Core/Types.h"
#include "List.h"

#include <utility>

namespace ASL::Collections
{
    /// <summary>连续数组的原地内省排序。</summary>
    class SortFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SortFast() = delete;

        /// <summary>以严格弱序比较器排序原始数组区间。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值。</typeparam>
        /// <typeparam name="TComparison">返回 a &lt; b 的比较器类型。</typeparam>
        /// <param name="data">数组首指针（可为空，此时 count 必须为 0）。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        template <typename T, typename TComparison>
        static void Sort(T* data, SizeType count, TComparison comparison)
        {
            if (data == nullptr || count < 2) { return; }
            SizeType depth = 0;
            SizeType size = count;
            while (size > InsertionThreshold)
            {
                if (depth >= 2 * FloorLog2(size))
                {
                    HeapSort(data, size, comparison);
                    return;
                }
                ++depth;
                const SizeType pivot = Partition(data, size, comparison);
                const SizeType leftSize = pivot;
                const SizeType rightSize = size - pivot - 1;
                if (leftSize < rightSize)
                {
                    Sort(data, leftSize, comparison);
                    data += pivot + 1;
                    size = rightSize;
                }
                else
                {
                    Sort(data + pivot + 1, rightSize, comparison);
                    size = leftSize;
                }
            }
            InsertionSort(data, size, comparison);
        }

        /// <summary>以默认升序排序原始数组区间。</summary>
        /// <typeparam name="T">元素类型，须支持 operator&lt; 与移动赋值。</typeparam>
        /// <param name="data">数组首指针。</param>
        /// <param name="count">元素个数。</param>
        template <typename T>
        static void Sort(T* data, SizeType count)
        {
            Sort(data, count, [](const T& a, const T& b) { return a < b; });
        }

        /// <summary>以严格弱序比较器原地排序 List。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">比较器类型。</typeparam>
        /// <param name="list">待排序列表。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        template <typename T, typename TComparison>
        static void SortList(List<T>& list, TComparison comparison)
        {
            if (list.IsEmpty()) { return; }
            Sort(&list[0], list.Count(), comparison);
        }

        /// <summary>按默认升序原地排序 List。</summary>
        /// <typeparam name="T">元素类型，须支持 operator&lt;。</typeparam>
        /// <param name="list">待排序列表。</param>
        template <typename T>
        static void SortList(List<T>& list)
        {
            SortList(list, [](const T& a, const T& b) { return a < b; });
        }

        /// <summary>检查区间是否已按比较器非递减排列。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">比较器类型。</typeparam>
        /// <param name="data">数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>已排序返回 true；空区间返回 true。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static bool IsSorted(const T* data, SizeType count,
                                           TComparison comparison)
        {
            for (SizeType i = 1; i < count; ++i)
            {
                if (comparison(data[i], data[i - 1])) { return false; }
            }
            return true;
        }

    private:
        static constexpr SizeType InsertionThreshold = 24;

        static SizeType FloorLog2(SizeType value) noexcept
        {
            SizeType result = 0;
            while (value > 1) { value >>= 1; ++result; }
            return result;
        }

        template <typename T, typename TComparison>
        static void InsertionSort(T* data, SizeType count, TComparison comparison)
        {
            for (SizeType i = 1; i < count; ++i)
            {
                T item = std::move(data[i]);
                SizeType j = i;
                while (j > 0 && comparison(item, data[j - 1]))
                {
                    data[j] = std::move(data[j - 1]);
                    --j;
                }
                data[j] = std::move(item);
            }
        }

        template <typename T, typename TComparison>
        static SizeType Partition(T* data, SizeType count, TComparison comparison)
        {
            const SizeType mid = count / 2;
            if (comparison(data[mid], data[0])) { Swap(data[0], data[mid]); }
            if (comparison(data[count - 1], data[0])) { Swap(data[0], data[count - 1]); }
            if (comparison(data[count - 1], data[mid])) { Swap(data[mid], data[count - 1]); }
            const T pivot = data[mid];
            Swap(data[mid], data[count - 1]);
            SizeType store = 0;
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                if (comparison(data[i], pivot))
                {
                    if (store != i) { Swap(data[store], data[i]); }
                    ++store;
                }
            }
            Swap(data[store], data[count - 1]);
            return store;
        }

        template <typename T>
        static void Swap(T& left, T& right)
        {
            T temp = std::move(left);
            left = std::move(right);
            right = std::move(temp);
        }

        template <typename T, typename TComparison>
        static void SiftDown(T* data, SizeType start, SizeType count,
                             TComparison comparison)
        {
            SizeType root = start;
            while (root * 2 + 1 < count)
            {
                SizeType child = root * 2 + 1;
                if (child + 1 < count && comparison(data[child], data[child + 1]))
                {
                    ++child;
                }
                if (!comparison(data[root], data[child])) { return; }
                Swap(data[root], data[child]);
                root = child;
            }
        }

        template <typename T, typename TComparison>
        static void HeapSort(T* data, SizeType count, TComparison comparison)
        {
            for (SizeType start = count / 2; start > 0; --start)
            {
                SiftDown(data, start - 1, count, comparison);
            }
            for (SizeType end = count; end > 1; --end)
            {
                Swap(data[0], data[end - 1]);
                SiftDown(data, 0, end - 1, comparison);
            }
        }
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_SORTFAST_H
