// ASL/Algorithms/PrefixMaxScan.h
// 前缀/后缀极值扫描
#ifndef ASL_ALGORITHMS_PREFIXMAXSCAN_H
#define ASL_ALGORITHMS_PREFIXMAXSCAN_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>前缀最大值与后缀最小值。</summary>
    /// <remarks>
    /// 一次正向、一次反向扫描即可得到两侧极值；输出比输入多一个哨兵位，
    /// 便于把"左侧最大 / 右侧最小"写成无边界判断的表达式。
    /// </remarks>
    class PrefixMaxScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixMaxScan() = delete;
        /// <summary>构建前缀最大值（含当前元素）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="prefixMax">输出数组，长度不小于 count。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType BuildPrefixMax(const Int32* values, SizeType count, Int32* prefixMax) noexcept
        {
            if (values == nullptr || prefixMax == nullptr) { return 0; }
            Int32 best = values[0];
            for (SizeType i = 0; i < count; ++i)
            {
                if (values[i] > best) { best = values[i]; }
                prefixMax[i] = best;
            }
            return count;
        }
        /// <summary>构建后缀最小值（含当前元素）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="suffixMin">输出数组，长度不小于 count。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType BuildSuffixMin(const Int32* values, SizeType count, Int32* suffixMin) noexcept
        {
            if (values == nullptr || suffixMin == nullptr || count == 0) { return 0; }
            Int32 best = values[count - 1];
            for (SizeType i = count; i > 0; --i)
            {
                if (values[i - 1] < best) { best = values[i - 1]; }
                suffixMin[i - 1] = best;
            }
            return count;
        }
        /// <summary>查询闭区间最大值（直接扫描给定数组）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="begin">起点（含）。</param>
        /// <param name="end">终点（含）。</param>
        /// <returns>区间最大值；区间非法返回 0。</returns>
        [[nodiscard]] static Int32 RangeMax(const Int32* values, SizeType count, SizeType begin,
                                            SizeType end) noexcept
        {
            if (values == nullptr || count == 0 || begin > end || end >= count) { return 0; }
            Int32 best = values[begin];
            for (SizeType i = begin + 1; i <= end; ++i)
            {
                if (values[i] > best) { best = values[i]; }
            }
            return best;
        }
        /// <summary>统计相邻递增次数（用于检测单调性）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>递增次数。</returns>
        [[nodiscard]] static SizeType CountIncreases(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 1; i < count; ++i)
            {
                total += values[i] > values[i - 1] ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_PREFIXMAXSCAN_H
