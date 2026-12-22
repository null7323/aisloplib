// ASL/Algorithms/PrefixMinInPlace.h
// 就地求前缀最小
#ifndef ASL_ALGORITHMS_PREFIXMININPLACE_H
#define ASL_ALGORITHMS_PREFIXMININPLACE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>就地求前缀最值（从左往右扫描）。</summary>
    /// <remarks>
    /// values[i] 写入 values[0..i] 的最值，第一个元素保持不变。
    /// 与前缀和有关，这类扫描是"单调不增 / 不减"的累积，所以改写后的
    /// 数组天然有序，可以用二分找某个阈值第一次被跨过的位置。
    /// ScanFromStart 只在原数组上找全局最值的下标，相等时取最靠左的那个。
    /// </remarks>
    class PrefixMinInPlace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixMinInPlace() = delete;
        /// <summary>就地求前缀最小。</summary>
        /// <param name="values">数组，会被就地改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数；参数为空时返回 0。</returns>
        static SizeType Apply(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index - 1] < values[index]) { values[index] = values[index - 1]; }
            }
            return count;
        }
        /// <summary>就地求前缀最大。</summary>
        /// <param name="values">数组，会被就地改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数；参数为空时返回 0。</returns>
        static SizeType PrefixMax(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index - 1] > values[index]) { values[index] = values[index - 1]; }
            }
            return count;
        }
        /// <summary>从头向前扫描，找全局最小的元素下标。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最小元素的下标，相等时取最左；无元素时返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType ScanFromStart(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] < values[best]) { best = index; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_PREFIXMININPLACE_H
