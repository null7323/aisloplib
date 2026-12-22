// ASL/Algorithms/RangeSum.h
// 前缀和构建与区间求和
#ifndef ASL_ALGORITHMS_RANGESUM_H
#define ASL_ALGORITHMS_RANGESUM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>前缀和构建与区间求和工具。</summary>
    class RangeSum final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RangeSum() = delete;
        /// <summary>构建长度为 count + 1 的前缀和数组，prefix[0] = 0。</summary>
        /// <param name="data">输入数组，可为空指针当 count 为 0。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="prefix">输出前缀和缓冲区，长度至少为 count + 1。</param>
        /// <returns>写出的前缀数组长度；参数非法返回 0。</returns>
        static SizeType Build(const Int32* data, SizeType count, Int64* prefix)
        {
            if (prefix == nullptr || (data == nullptr && count != 0)) { return 0; }
            prefix[0] = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                prefix[i + 1] = prefix[i] + data[i];
            }
            return count + 1;
        }
        /// <summary>查询半开区间 [left, right) 的元素和。</summary>
        /// <param name="prefix">前缀和数组。</param>
        /// <param name="prefixCount">前缀和数组长度。</param>
        /// <param name="left">区间起点（含）。</param>
        /// <param name="right">区间终点（不含）。</param>
        /// <param name="sum">输出区间和。</param>
        /// <returns>区间合法返回 true。</returns>
        [[nodiscard]] static bool Query(const Int64* prefix, SizeType prefixCount,
                                        SizeType left, SizeType right, Int64& sum)
        {
            if (prefix == nullptr || prefixCount == 0 || right < left ||
                right >= prefixCount)
            {
                return false;
            }
            sum = prefix[right] - prefix[left];
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_RANGESUM_H
