// ============================================================================
//  ASL/Algorithms/BinarySearchFast.h
//  有序数组二分/指数搜索快速路径：区间折半、无递归、支持 galloping
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  有序索引（字典、时间线、稀疏表、范围查询）的核心热点是下界/上界查找。
//  本文件提供无递归的标准二分与从前端起步的指数（galloping）搜索：
//  后者对"命中位置靠近数组前端"或长数组中的小偏移查询只需 O(log k)
//  次比较，且全部返回下标而非迭代器，便于缓存与范围拼接。
// ============================================================================
#ifndef ASL_ALGORITHMS_BINARYSEARCHFAST_H
#define ASL_ALGORITHMS_BINARYSEARCHFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>有序连续区间的二分/指数搜索工具。</summary>
    class BinarySearchFast final
    {
    public:
        /// <summary>等值或插入位置区间。</summary>
        struct Range
        {
            /// <summary>第一个不小于目标值的下标。</summary>
            SizeType Begin = 0;
            /// <summary>第一个大于目标值的下标（半开区间末端）。</summary>
            SizeType End = 0;

            /// <summary>区间是否为空。</summary>
            /// <returns>Begin &gt;= End 时返回 true。</returns>
            [[nodiscard]] bool IsEmpty() const noexcept { return Begin >= End; }

            /// <summary>区间内元素个数。</summary>
            /// <returns>End - Begin。</returns>
            [[nodiscard]] SizeType Count() const noexcept { return End - Begin; }
        };

        /// <summary>静态类，禁止实例化。</summary>
        BinarySearchFast() = delete;

        /// <summary>查找第一个满足 !comparison(data[i], value) 的下标。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">有序数组首指针。</param>
        /// <param name="count">元素个数（须按 comparison 非递减排列）。</param>
        /// <param name="value">目标值。</param>
        /// <param name="comparison">元素与目标的比较器，返回 element &lt; value。</param>
        /// <returns>下界下标，范围 [0, count]。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static SizeType LowerBound(const T* data, SizeType count,
                                                 const T& value,
                                                 TComparison comparison)
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (comparison(data[mid], value)) { low = mid + 1; }
                else { high = mid; }
            }
            return low;
        }

        /// <summary>查找第一个满足 comparison(value, data[i]) 的下标。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">有序数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <param name="comparison">目标与元素的比较器，返回 value &lt; element。</param>
        /// <returns>上界下标，范围 [0, count]。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static SizeType UpperBound(const T* data, SizeType count,
                                                 const T& value,
                                                 TComparison comparison)
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (!comparison(value, data[mid])) { low = mid + 1; }
                else { high = mid; }
            }
            return low;
        }

        /// <summary>用同一比较器求等值元素的半开下标区间。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">元素与目标的比较器，返回 element &lt; value。</typeparam>
        /// <param name="data">有序数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>等值范围；不存在时 Begin == End。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static Range EqualRange(const T* data, SizeType count,
                                              const T& value,
                                              TComparison comparison)
        {
            const SizeType begin = LowerBound(data, count, value, comparison);
            const SizeType end = UpperBound(data, count, value,
                [&](const T& target, const T& item) { return comparison(target, item); });
            return Range{begin, end};
        }

        /// <summary>判断有序数组中是否存在等值元素。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">元素与目标的比较器。</typeparam>
        /// <param name="data">有序数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>存在返回 true。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static bool Contains(const T* data, SizeType count,
                                           const T& value,
                                           TComparison comparison)
        {
            const SizeType pos = LowerBound(data, count, value, comparison);
            return pos < count && !comparison(value, data[pos]) &&
                   !comparison(data[pos], value);
        }

        /// <summary>指数（galloping）下界搜索：从前端按 1,2,4,... 扩张后折半。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">元素与目标的比较器。</typeparam>
        /// <param name="data">有序数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>下界下标，与 LowerBound 完全一致。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static SizeType GallopingLowerBound(const T* data,
                                                          SizeType count,
                                                          const T& value,
                                                          TComparison comparison)
        {
            if (count == 0) { return 0; }
            if (comparison(data[0], value))
            {
                SizeType bound = 1;
                while (bound < count && comparison(data[bound], value))
                {
                    bound *= 2;
                }
                SizeType low = bound / 2;
                SizeType high = bound < count ? bound : count;
                while (low < high)
                {
                    const SizeType mid = low + (high - low) / 2;
                    if (comparison(data[mid], value)) { low = mid + 1; }
                    else { high = mid; }
                }
                return low;
            }
            return 0;
        }

        /// <summary>统计严格小于目标值的元素个数（在有序数组中等价于下界）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">元素与目标的比较器。</typeparam>
        /// <param name="data">有序数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>小于目标值的元素数。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static SizeType Rank(const T* data, SizeType count,
                                           const T& value,
                                           TComparison comparison)
        {
            return LowerBound(data, count, value, comparison);
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_BINARYSEARCHFAST_H
