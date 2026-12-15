#pragma once

// ============================================================================
//  Extension/Algorithms/BitonicSort.h
//  双调排序网络：就地 O(n log²n) 比较排序，天然可并行
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Algorithms/ 已有快排 / 归并 / 堆排 / 基数 / TimSort 等串行排序，但没有
//  **排序网络**。双调排序的比较序列只依赖下标、与数据无关，适合 GPU、
//  SIMD 与多核分块；代价是 O(n log²n) 次比较，且经典网络要求长度为 2 的
//  幂。本文件提供零分配的幂长度就地版本，以及带一次填充的任意长度版本。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 排序结果按 `Compare` 升序（默认 `std::less<T>`）；
//  * `SortPowerOfTwo` 只接受 2 的幂长度，长度非法时**不改动数据**并返回
//    false；长度 0 视为非法；
//  * `Sort` 对任意长度工作：把逻辑长度补齐到 2 的幂，用"最大元素"填充，
//    排序后把前 `count` 个写回。填充值按比较器取最大值，因此不会污染
//    原序列，但需要 O(n) 临时空间；
//  * 两种版本都不分配比较器之外的资源，不抛异常（除容器分配失败）。
//
//  复杂度
//  --------------------------------------------------------------------------
//  比较次数 O(n log²n)，额外空间：幂长度版本 O(1)，任意长度版本 O(n)。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <functional>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>双调排序网络。</summary>
    /// <typeparam name="T">元素类型（可复制）。</typeparam>
    /// <typeparam name="Compare">严格弱序比较器。</typeparam>
    template <typename T, typename Compare = std::less<T>>
    class BitonicSort final
    {
    public:
        /// <summary>判断长度是否为 2 的幂（0 不是）。</summary>
        /// <param name="count">长度。</param>
        /// <returns>是 2 的幂返回 true。</returns>
        [[nodiscard]] static bool IsPowerOfTwo(SizeType count) noexcept
        {
            return count != 0 && (count & (count - 1)) == 0;
        }

        /// <summary>就地排序长度为 2 的幂的数组。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">长度，必须是 2 的幂。</param>
        /// <param name="compare">比较器。</param>
        /// <returns>长度合法返回 true；否则不改动数据并返回 false。</returns>
        static bool SortPowerOfTwo(T* data, SizeType count, Compare compare = Compare{})
        {
            if (data == nullptr || !IsPowerOfTwo(count))
            {
                return false;
            }
            if (count <= 1)
            {
                return true;
            }
            for (SizeType span = 2; span <= count; span <<= 1)
            {
                for (SizeType stride = span >> 1; stride > 0; stride >>= 1)
                {
                    for (SizeType index = 0; index < count; ++index)
                    {
                        const SizeType partner = index ^ stride;
                        if (partner <= index)
                        {
                            continue;
                        }
                        const bool ascending = (index & span) == 0;
                        T& left = data[index];
                        T& right = data[partner];
                        if (ascending)
                        {
                            if (compare(right, left))
                            {
                                std::swap(left, right);
                            }
                        }
                        else
                        {
                            if (compare(left, right))
                            {
                                std::swap(left, right);
                            }
                        }
                    }
                }
            }
            return true;
        }

        /// <summary>排序任意长度数组（一次填充到 2 的幂）。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">长度；0 时直接返回。</param>
        /// <param name="compare">比较器。</param>
        static void Sort(T* data, SizeType count, Compare compare = Compare{})
        {
            if (data == nullptr || count == 0)
            {
                return;
            }
            if (IsPowerOfTwo(count))
            {
                (void)SortPowerOfTwo(data, count, compare);
                return;
            }
            const T& sentinel = *std::max_element(data, data + count, compare);
            SizeType padded = 1;
            while (padded < count)
            {
                padded <<= 1;
            }
            std::vector<T> buffer(padded, sentinel);
            for (SizeType i = 0; i < count; ++i)
            {
                buffer[i] = data[i];
            }
            (void)SortPowerOfTwo(buffer.data(), padded, compare);
            for (SizeType i = 0; i < count; ++i)
            {
                data[i] = buffer[i];
            }
        }
    };
}  // namespace ASL::Algorithms
