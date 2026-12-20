// ============================================================================
//  ASL/Algorithms/NextPermutationFast.h
//  字典序下一/上一排列：后缀降序点定位 + 尾部反转
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  组合枚举、测试用例生成与去重排列常按字典序逐个推进排列。每次构造
//  全部排列再排序会产生大量临时对象；本文件在原数组上实现标准下一个
//  排列算法：从右找到首个上升点，在右侧降序后缀中找到最小更大元素交换，
//  再反转后缀，时间 O(n)、额外空间 O(1)，并同时提供上一个排列与端点判定。
// ============================================================================
#ifndef ASL_ALGORITHMS_NEXTPERMUTATIONFAST_H
#define ASL_ALGORITHMS_NEXTPERMUTATIONFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>数组字典序排列推进与端点判断工具。</summary>
    class NextPermutationFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NextPermutationFast() = delete;

        /// <summary>把序列推进到字典序下一个排列。</summary>
        /// <typeparam name="T">可交换且支持小于比较的类型。</typeparam>
        /// <param name="data">当前排列数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>存在下一个排列返回 true；已是最后一个排列时反转为首个并返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool NextPermutation(T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return false; }
            SizeType pivot = count - 1;
            while (pivot > 0 && !(data[pivot - 1] < data[pivot])) { --pivot; }
            if (pivot == 0)
            {
                ReverseRange(data, 0, count - 1);
                return false;
            }
            SizeType successor = count - 1;
            while (!(data[pivot - 1] < data[successor])) { --successor; }
            SwapValues(data[pivot - 1], data[successor]);
            ReverseRange(data, pivot, count - 1);
            return true;
        }

        /// <summary>把序列回退到字典序上一个排列。</summary>
        /// <typeparam name="T">可交换且支持小于比较的类型。</typeparam>
        /// <param name="data">当前排列数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>存在上一个排列返回 true；已是首个排列时反转为末尾并返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool PreviousPermutation(T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return false; }
            SizeType pivot = count - 1;
            while (pivot > 0 && !(data[pivot] < data[pivot - 1])) { --pivot; }
            if (pivot == 0)
            {
                ReverseRange(data, 0, count - 1);
                return false;
            }
            SizeType successor = count - 1;
            while (!(data[successor] < data[pivot - 1])) { --successor; }
            SwapValues(data[pivot - 1], data[successor]);
            ReverseRange(data, pivot, count - 1);
            return true;
        }

        /// <summary>判断序列是否处于字典序最小排列（非降序，允许重复）。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">序列数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>非降序返回 true；空指针或空序列返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool IsFirst(const T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] < data[i - 1]) { return false; }
            }
            return true;
        }

        /// <summary>判断序列是否处于字典序最大排列（非升序，允许重复）。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">序列数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>非升序返回 true；空指针或空序列返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool IsLast(const T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i - 1] < data[i]) { return false; }
            }
            return true;
        }

    private:
        template <typename T>
        static void SwapValues(T& left, T& right) noexcept
        {
            T temp = left;
            left = right;
            right = temp;
        }

        template <typename T>
        static void ReverseRange(T* data, SizeType begin, SizeType end) noexcept
        {
            if (begin >= end) { return; }
            while (begin < end)
            {
                SwapValues(data[begin], data[end]);
                ++begin;
                --end;
            }
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_NEXTPERMUTATIONFAST_H
