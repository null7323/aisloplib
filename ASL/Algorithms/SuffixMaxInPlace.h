// ASL/Algorithms/SuffixMaxInPlace.h
// 就地求后缀最大
#ifndef ASL_ALGORITHMS_SUFFIXMAXINPLACE_H
#define ASL_ALGORITHMS_SUFFIXMAXINPLACE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>就地求后缀最值（从右往左扫描）。</summary>
    /// <remarks>
    /// values[i] 写入 values[i..count-1] 的最值，最后一个元素保持不变。
    /// 从右往左一次扫描即可完成，不需要额外缓冲；改写后的数组仍是"右侧
    /// 最值"的单调序列，可以直接二分定位某个阈值第一次满足的位置。
    /// ScanFromEnd 只在原数组上找全局最值的下标，相等时取最靠右的那个。
    /// </remarks>
    class SuffixMaxInPlace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SuffixMaxInPlace() = delete;
        /// <summary>就地求后缀最大。</summary>
        /// <param name="values">数组，会被就地改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数；参数为空时返回 0。</returns>
        static SizeType Apply(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            for (SizeType index = count - 1; index > 0; --index)
            {
                if (values[index - 1] < values[index]) { values[index - 1] = values[index]; }
            }
            return count;
        }
        /// <summary>就地求后缀最小。</summary>
        /// <param name="values">数组，会被就地改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数；参数为空时返回 0。</returns>
        static SizeType SuffixMin(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            for (SizeType index = count - 1; index > 0; --index)
            {
                if (values[index - 1] > values[index]) { values[index - 1] = values[index]; }
            }
            return count;
        }
        /// <summary>从末尾向前扫描，找全局最大的元素下标。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大元素的下标，相等时取最右；无元素时返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType ScanFromEnd(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = count - 1;
            for (SizeType index = count - 1; index > 0; --index)
            {
                if (values[index - 1] > values[best]) { best = index - 1; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_SUFFIXMAXINPLACE_H
