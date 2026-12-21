// ============================================================================
//  ASL/Algorithms/BitonicSearchFast.h
//  双调序列峰顶定位与目标查找：O(log n) 二分 + 形态检查
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  先增后减的双调序列（山形数组）在峰值两侧分别单调。逐段线性查找浪费
//  其结构；本文件先二分求峰顶，再在递增段与递减段各做一次标准二分，
//  同时提供 IsBitonic 形态判定，全部零分配。
// ============================================================================
#ifndef ASL_ALGORITHMS_BITONICSEARCHFAST_H
#define ASL_ALGORITHMS_BITONICSEARCHFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>双调（山形）序列峰顶定位与查找工具。</summary>
    class BitonicSearchFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitonicSearchFast() = delete;

        /// <summary>求双调序列最大元素下标（并列时取较早者）。</summary>
        /// <param name="data">先增后减序列。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>峰顶下标；空序列或空指针返回 0。</returns>
        [[nodiscard]] static SizeType FindPeak(const Int32* data,
                                                 SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            SizeType low = 0;
            SizeType high = count - 1;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data[mid] < data[mid + 1]) { low = mid + 1; }
                else { high = mid; }
            }
            return low;
        }

        /// <summary>判断序列是否先严格递增后严格递减（允许单侧）。</summary>
        /// <param name="data">序列。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>符合双调返回 true。</returns>
        [[nodiscard]] static bool IsBitonic(const Int32* data,
                                              SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return true; }
            SizeType i = 1;
            while (i < count && data[i - 1] < data[i]) { ++i; }
            while (i < count && data[i - 1] > data[i]) { ++i; }
            return i == count;
        }

        /// <summary>在双调序列中查找目标值。</summary>
        /// <param name="data">先增后减序列。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* data, SizeType count,
                                             Int32 target) noexcept
        {
            if (data == nullptr || count == 0) { return false; }
            const SizeType peak = FindPeak(data, count);
            if (data[peak] == target) { return true; }
            if (target < data[peak])
            {
                SizeType low = 0;
                SizeType high = peak;
                while (low < high)
                {
                    const SizeType mid = low + (high - low) / 2;
                    if (data[mid] < target) { low = mid + 1; }
                    else { high = mid; }
                }
                if (low < peak && data[low] == target) { return true; }
            }
            SizeType low = peak + 1;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data[mid] > target) { low = mid + 1; }
                else { high = mid; }
            }
            return low < count && data[low] == target;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_BITONICSEARCHFAST_H
