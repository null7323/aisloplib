// ASL/Algorithms/SuffixSumScan.h
// 后缀和与后缀极值
#ifndef ASL_ALGORITHMS_SUFFIXSUMSCAN_H
#define ASL_ALGORITHMS_SUFFIXSUMSCAN_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>后缀和与后缀极值。</summary>
    /// <remarks>
    /// 后缀和只能从右往左累加，因此天然是逆序遍历，缓存行预取方向与正向相反；
    /// 函数把遍历封装在一处，调用方不必为"右起累加"再写一套循环。
    /// 后缀极值常用来判断"某位置右侧是否存在更大的元素"。
    /// </remarks>
    class SuffixSumScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SuffixSumScan() = delete;
        /// <summary>构建含当前元素的后缀和。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Build(UInt64* output, const UInt64* values, SizeType count) noexcept
        {
            if (output == nullptr || values == nullptr || count == 0) { return 0; }
            UInt64 total = 0;
            for (SizeType index = count; index > 0; --index)
            {
                total += values[index - 1];
                output[index - 1] = total;
            }
            return count;
        }
        /// <summary>构建不含当前元素的后缀和。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType BuildExclusive(UInt64* output, const UInt64* values,
                                       SizeType count) noexcept
        {
            if (output == nullptr || values == nullptr || count == 0) { return 0; }
            UInt64 total = 0;
            for (SizeType index = count; index > 0; --index)
            {
                output[index - 1] = total;
                total += values[index - 1];
            }
            return count;
        }
        /// <summary>构建后缀最大值。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType BuildMax(Int32* output, const Int32* values, SizeType count) noexcept
        {
            if (output == nullptr || values == nullptr || count == 0) { return 0; }
            Int32 best = values[count - 1];
            output[count - 1] = best;
            for (SizeType index = count - 1; index > 0; --index)
            {
                if (values[index - 1] > best) { best = values[index - 1]; }
                output[index - 1] = best;
            }
            return count;
        }
        /// <summary>判断数组是否从某点起单调不增（即后缀最大序列）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>单调不增返回 true。</returns>
        [[nodiscard]] static bool IsNonIncreasing(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return true; }
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] > values[index - 1]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_SUFFIXSUMSCAN_H
