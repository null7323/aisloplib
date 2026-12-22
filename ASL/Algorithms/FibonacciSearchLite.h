// ASL/Algorithms/FibonacciSearchLite.h
// 斐波那契查找
#ifndef ASL_ALGORITHMS_FIBONACCISEARCHLITE_H
#define ASL_ALGORITHMS_FIBONACCISEARCHLITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>用斐波那契数划分区间的查找。</summary>
    /// <remarks>
    /// 划分点按斐波那契数递减，只做加减法不碰除法，
    /// 在缺少硬件除法的平台上比二分略快；代价是区间长度先被补齐到某个斐波那契数，
    /// 因此这里只和数组真实长度比较，越界部分视为无穷大。
    /// </remarks>
    class FibonacciSearchLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FibonacciSearchLite() = delete;
        /// <summary>在升序数组中查找目标值。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>命中下标，否则 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Find(const Int32* values, SizeType count,
                                           Int32 target) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType fibMm2 = 0;
            SizeType fibMm1 = 1;
            SizeType fibM = fibMm2 + fibMm1;
            while (fibM < count)
            {
                fibMm2 = fibMm1;
                fibMm1 = fibM;
                fibM = fibMm2 + fibMm1;
            }
            SizeType offset = 0;
            while (fibM > 1)
            {
                const SizeType base = offset + fibMm2;
                const SizeType probe = base < count ? base : count - 1;
                if (values[probe] < target)
                {
                    fibM = fibMm1;
                    fibMm1 = fibMm2;
                    fibMm2 = fibM - fibMm1;
                    offset = probe + 1;
                }
                else if (values[probe] > target)
                {
                    fibM = fibMm2;
                    fibMm1 = fibMm1 - fibMm2;
                    fibMm2 = fibM - fibMm1;
                }
                else
                {
                    return probe;
                }
                if (offset >= count) { return InvalidIndex; }
            }
            if (offset < count && values[offset] == target) { return offset; }
            return InvalidIndex;
        }
        /// <summary>求不小于 count 的斐波那契数。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>斐波那契数。</returns>
        [[nodiscard]] static SizeType CoverLength(SizeType count) noexcept
        {
            SizeType previous = 0;
            SizeType current = 1;
            while (current < count)
            {
                const SizeType next = previous + current;
                previous = current;
                current = next;
            }
            return current;
        }
    };
}
#endif  // ASL_ALGORITHMS_FIBONACCISEARCHLITE_H
