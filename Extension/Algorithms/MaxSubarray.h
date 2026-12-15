#pragma once

// ============================================================================
//  Extension/Algorithms/MaxSubarray.h
//  最大 / 最小子数组和：Kadane 线性扫描、环形最大和、至多删一个元素
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里 `Algorithms/Monotonic.h` 有滑动窗口最值与最长递增子序列，
//  `Mathematics/Statistics.h` 有均值 / 方差 / 分位数，但没有「连续子数组
//  （子段）和极值」这一层。Kadane 扫描是 O(n) 常数空间的经典算法，
//  但「并列最优时返回哪一段」必须事先约定，否则同一输入在不同实现上
//  会给出不同的下标，回溯与测试都无法复现。本文件把并列规则写死。
//
//  并列规则与语义
//  --------------------------------------------------------------------------
//  * 子数组用半开区间 `[Begin, End)` 表示，长度至少为 1；
//  * `MaximumSum / MinimumSum` 在**全部并列最优子数组**中取
//    「起点最小，其次终点最小」的那一段（字典序最小的 `(Begin, End)`）；
//  * `MaximumSumAllowEmpty` 允许空子数组，因此结果不小于 0；
//  * `MaximumCircularSum` 允许跨越数组首尾，但子数组仍须非空；
//    全为负数时结果是最大的单个元素；
//  * `MaximumSumWithOneDeletion` 允许在子数组中删掉至多一个元素，
//    子数组仍须非空；返回删除后的最大和（不返回下标）。
//
//  溢出约定
//  --------------------------------------------------------------------------
//  所有和都按 `Int64` 计算，调用方应保证输入元素的绝对值之和不超过
//  `Int64` 上限；本文件不做饱和处理，因为饱和会悄悄改变并列关系。
//
//  复杂度
//  --------------------------------------------------------------------------
//  全部接口时间 O(n)，额外空间 O(1)。
// ============================================================================

#include "../../ASL/Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>连续子数组 `[Begin, End)` 及其元素和。</summary>
    struct SubarraySpan final
    {
        /// <summary>起点（含）。</summary>
        SizeType Begin = 0;
        /// <summary>终点（不含）。</summary>
        SizeType End = 0;
        /// <summary>子数组元素之和。</summary>
        Int64 Sum = 0;
        /// <summary>输入非空时为 true；空输入时下标与和均为 0。</summary>
        bool Found = false;
    };

    /// <summary>连续子数组和的极值求解器。</summary>
    class MaxSubarray final
    {
    public:
        /// <summary>非空连续子数组的最大和及其位置。</summary>
        /// <param name="data">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>并列最优时取起点最小、其次终点最小的子段。</returns>
        [[nodiscard]] static SubarraySpan MaximumSum(const Int64* data, SizeType count) noexcept
        {
            SubarraySpan result{};
            if (data == nullptr || count == 0)
            {
                return result;
            }

            Int64 current = data[0];
            SizeType currentBegin = 0;
            Int64 best = data[0];
            SizeType bestBegin = 0;
            SizeType bestEnd = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (current < 0)
                {
                    current = data[i];
                    currentBegin = i;
                }
                else
                {
                    current += data[i];
                }
                if (current > best ||
                    (current == best &&
                     (currentBegin < bestBegin ||
                      (currentBegin == bestBegin && i + 1 < bestEnd))))
                {
                    best = current;
                    bestBegin = currentBegin;
                    bestEnd = i + 1;
                }
            }

            result.Begin = bestBegin;
            result.End = bestEnd;
            result.Sum = best;
            result.Found = true;
            return result;
        }

        /// <summary>允许空子数组时的最大和。</summary>
        /// <param name="data">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大非空子段和与 0 的较大者。</returns>
        [[nodiscard]] static Int64 MaximumSumAllowEmpty(const Int64* data, SizeType count) noexcept
        {
            const SubarraySpan best = MaximumSum(data, count);
            return (best.Found && best.Sum > 0) ? best.Sum : 0;
        }

        /// <summary>非空连续子数组的最小和及其位置。</summary>
        /// <param name="data">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>并列最优时取起点最小、其次终点最小的子段。</returns>
        [[nodiscard]] static SubarraySpan MinimumSum(const Int64* data, SizeType count) noexcept
        {
            SubarraySpan result{};
            if (data == nullptr || count == 0)
            {
                return result;
            }

            Int64 current = data[0];
            SizeType currentBegin = 0;
            Int64 best = data[0];
            SizeType bestBegin = 0;
            SizeType bestEnd = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (current > 0)
                {
                    current = data[i];
                    currentBegin = i;
                }
                else
                {
                    current += data[i];
                }
                if (current < best ||
                    (current == best &&
                     (currentBegin < bestBegin ||
                      (currentBegin == bestBegin && i + 1 < bestEnd))))
                {
                    best = current;
                    bestBegin = currentBegin;
                    bestEnd = i + 1;
                }
            }

            result.Begin = bestBegin;
            result.End = bestEnd;
            result.Sum = best;
            result.Found = true;
            return result;
        }

        /// <summary>环形数组上的非空连续子数组最大和。</summary>
        /// <param name="data">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>允许跨越首尾的最大子段和；全负时取最大单元素。</returns>
        [[nodiscard]] static Int64 MaximumCircularSum(const Int64* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0)
            {
                return 0;
            }

            const SubarraySpan straight = MaximumSum(data, count);
            if (straight.Sum < 0)
            {
                // 全负：环绕只会把更多负数卷进来，最优是单个最大元素。
                return straight.Sum;
            }

            Int64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += data[i];
            }
            const SubarraySpan lowest = MinimumSum(data, count);
            const Int64 wrapped = total - lowest.Sum;
            return (wrapped > straight.Sum) ? wrapped : straight.Sum;
        }

        /// <summary>至多删除一个元素后的非空子数组最大和。</summary>
        /// <param name="data">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>删除后的最大和；空输入返回 0。</returns>
        [[nodiscard]] static Int64 MaximumSumWithOneDeletion(const Int64* data,
                                                             SizeType count) noexcept
        {
            if (data == nullptr || count == 0)
            {
                return 0;
            }
            if (count == 1)
            {
                return data[0];
            }

            // Keep：以当前位置结尾、未删除元素的最大和；
            // Drop：以当前位置结尾、已删除至多一个元素的最大和。
            Int64 keep = data[0];
            Int64 drop = 0;
            bool hasDrop = false;
            Int64 best = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                const Int64 extendedKeep = keep + data[i];
                const Int64 nextKeep = (extendedKeep > data[i]) ? extendedKeep : data[i];

                Int64 nextDrop = 0;
                if (hasDrop)
                {
                    const Int64 extendedDrop = drop + data[i];
                    // 两个来源：延续已删一次的段，或删掉当前元素（保留未删的 keep）。
                    nextDrop = (extendedDrop > keep) ? extendedDrop : keep;
                }
                else
                {
                    // 第一次删除：直接跳过当前元素。
                    nextDrop = keep;
                }

                keep = nextKeep;
                drop = nextDrop;
                hasDrop = true;
                if (keep > best)
                {
                    best = keep;
                }
                if (drop > best)
                {
                    best = drop;
                }
            }
            return best;
        }
    };
}  // namespace ASL::Algorithms
