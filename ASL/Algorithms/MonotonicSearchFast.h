// ============================================================================
//  ASL/Algorithms/MonotonicSearchFast.h
//  单调/旋转/山脉序列定位：二分旋转点、旋转查找与最长非降连续段
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志时间戳、环形缓冲与分段有序数组常出现"整体有序但被旋转"或局部
//  非降的形态。线性扫描定位最小值与查找目标成本高；本文件用比较旋转
//  中点的标准二分在 O(log n) 内找到旋转点并完成查找，另以单遍滑动计算
//  最长非降/严格递增连续段，全部基于调用方比较运算符且零分配。
// ============================================================================
#ifndef ASL_ALGORITHMS_MONOTONICSEARCHFAST_H
#define ASL_ALGORITHMS_MONOTONICSEARCHFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>单调、旋转有序序列的定位与查找工具。</summary>
    class MonotonicSearchFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MonotonicSearchFast() = delete;

        /// <summary>判断序列是否非降有序。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>任一相邻逆序都不存在返回 true；空或单元素返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool IsNonDecreasing(const T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] < data[i - 1]) { return false; }
            }
            return true;
        }

        /// <summary>在无重复旋转升序数组中查找最小元素下标（旋转点）。</summary>
        /// <typeparam name="T">支持小于比较且无重复的类型。</typeparam>
        /// <param name="data">旋转后的升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最小元素下标；空数组返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType RotationPoint(const T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            SizeType low = 0;
            SizeType high = count - 1;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data[high] < data[mid]) { low = mid + 1; }
                else { high = mid; }
            }
            return low;
        }

        /// <summary>在无重复旋转升序数组中二分查找目标值。</summary>
        /// <typeparam name="T">支持小于与相等比较且无重复的类型。</typeparam>
        /// <param name="data">旋转后的升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>找到返回 true；空指针或未找到返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool ContainsRotated(const T* data, SizeType count,
                                                    const T& value) noexcept
        {
            if (data == nullptr || count == 0) { return false; }
            SizeType low = 0;
            SizeType high = count - 1;
            while (low <= high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data[mid] == value) { return true; }
                const bool leftSorted = !(data[mid] < data[low]);
                if (leftSorted)
                {
                    if (!(value < data[low]) && value < data[mid]) { high = mid - 1; }
                    else { low = mid + 1; }
                }
                else
                {
                    if (data[mid] < value && !(data[high] < value)) { low = mid + 1; }
                    else { high = mid - 1; }
                }
                if (high == static_cast<SizeType>(-1)) { break; }
            }
            return false;
        }

        /// <summary>计算最长连续非降子段长度。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最长连续非降段长度；空序列返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType LongestNonDecreasingRun(const T* data,
                                                                SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (!(data[i] < data[i - 1])) { ++current; }
                else { current = 1; }
                if (current > best) { best = current; }
            }
            return best;
        }

        /// <summary>计算最长连续严格递增子段长度。</summary>
        /// <typeparam name="T">支持小于比较的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最长连续严格递增段长度；空序列返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType LongestStrictlyIncreasingRun(const T* data,
                                                                     SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i - 1] < data[i]) { ++current; }
                else { current = 1; }
                if (current > best) { best = current; }
            }
            return best;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_MONOTONICSEARCHFAST_H
