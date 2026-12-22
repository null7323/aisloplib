// ASL/Algorithms/PrefixXorScan.h
// 异或前缀和
#ifndef ASL_ALGORITHMS_PREFIXXORSCAN_H
#define ASL_ALGORITHMS_PREFIXXORSCAN_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>异或前缀和。</summary>
    /// <remarks>
    /// 异或是自己的逆运算，因此区间异或可以直接由两个前缀值相消得到：
    /// [begin, end) 的结果等于 P[end] ^ P[begin]。这里同时提供
    /// 含当前元素的版本与前置哨兵版本，后者让区间公式无需加减一。
    /// </remarks>
    class PrefixXorScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixXorScan() = delete;
        /// <summary>构建含当前元素的异或前缀。</summary>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Build(UInt64* output, const UInt64* values, SizeType count) noexcept
        {
            if (output == nullptr || values == nullptr || count == 0) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total ^= values[index];
                output[index] = total;
            }
            return count;
        }
        /// <summary>构建前置哨兵的异或前缀（P[0] = 0）。</summary>
        /// <param name="output">输出数组，长度不小于 count + 1。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数（count + 1）。</returns>
        static SizeType BuildExclusive(UInt64* output, const UInt64* values, SizeType count) noexcept
        {
            if (output == nullptr) { return 0; }
            output[0] = 0;
            if (values == nullptr) { return 1; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total ^= values[index];
                output[index + 1] = total;
            }
            return count + 1;
        }
        /// <summary>用前置哨兵前缀查询区间异或。</summary>
        /// <param name="prefix">前置哨兵前缀数组（BuildExclusive 的输出）。</param>
        /// <param name="begin">区间起点（含）。</param>
        /// <param name="end">区间终点（不含）。</param>
        /// <returns>区间异或值；区间非法返回 0。</returns>
        [[nodiscard]] static UInt64 RangeXor(const UInt64* prefix, SizeType begin,
                                             SizeType end) noexcept
        {
            if (prefix == nullptr || begin >= end) { return 0; }
            return prefix[end] ^ prefix[begin];
        }
        /// <summary>求整个数组的异或值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>异或值；空数组返回 0。</returns>
        [[nodiscard]] static UInt64 Total(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index) { total ^= values[index]; }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_PREFIXXORSCAN_H
