// ASL/Algorithms/KadaneKernels.h
// 最大/最小子段和高性能内核
#ifndef ASL_ALGORITHMS_KADANEKERNELS_H
#define ASL_ALGORITHMS_KADANEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>最大/最小子段和高性能内核内核。</summary>
    class KadaneKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KadaneKernels() = delete;
        /// <summary>求最大子段和及其闭区间边界。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="best">输出最大和。</param>
        /// <param name="begin">输出起始下标。</param>
        /// <param name="end">输出结束下标。</param>
        /// <returns>非空数组返回 true。</returns>
        [[nodiscard]] static bool MaxSubarray(const Int32* data, SizeType length, Int64& best, SizeType& begin, SizeType& end) noexcept
        {
            if (data == nullptr || length == 0) { return false; }
            Int64 current = data[0];
            best = data[0]; begin = 0; end = 0;
            SizeType runStart = 0;
            for (SizeType i = 1; i < length; ++i)
            {
                if (current < 0)
                {
                    current = data[i]; runStart = i;
                }
                else { current += data[i]; }
                if (current > best) { best = current; begin = runStart; end = i; }
            }
            return true;
        }
        /// <summary>求最小子段和。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="best">输出最小和。</param>
        /// <returns>非空数组返回 true。</returns>
        [[nodiscard]] static bool MinSubarray(const Int32* data, SizeType length, Int64& best) noexcept
        {
            if (data == nullptr || length == 0) { return false; }
            Int64 current = data[0];
            best = data[0];
            for (SizeType i = 1; i < length; ++i)
            {
                if (current > 0) { current = data[i]; }
                else { current += data[i]; }
                if (current < best) { best = current; }
            }
            return true;
        }
        /// <summary>求环形数组最大子段和（至多绕回一次）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="best">输出最大和。</param>
        /// <returns>非空数组返回 true。</returns>
        [[nodiscard]] static bool MaxCircular(const Int32* data, SizeType length, Int64& best) noexcept
        {
            Int64 maxEnding = 0, maxSoFar = data[0];
            Int64 minEnding = 0, minSoFar = 0;
            Int64 total = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                total += data[i];
                maxEnding = (maxEnding < 0) ? data[i] : maxEnding + data[i];
                if (maxEnding > maxSoFar) { maxSoFar = maxEnding; }
                minEnding = (minEnding > 0) ? data[i] : minEnding + data[i];
                if (minEnding < minSoFar) { minSoFar = minEnding; }
            }
            best = (total == minSoFar) ? maxSoFar : ((maxSoFar > total - minSoFar) ? maxSoFar : total - minSoFar);
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_KADANEKERNELS_H
