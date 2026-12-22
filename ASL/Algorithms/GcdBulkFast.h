// ASL/Algorithms/GcdBulkFast.h
// 批量最大公约数
#ifndef ASL_ALGORITHMS_GCDBULKFAST_H
#define ASL_ALGORITHMS_GCDBULKFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>批量最大公约数与最小公倍数。</summary>
    /// <remarks>
    /// 单次 GCD 用二进制算法（移位 + 减法），只做加减与移位，
    /// 不触发除法；批量求 GCD 时把结果不断与新元素归约，
    /// 一旦降到 1 就可以立即结束整个扫描。
    /// </remarks>
    class GcdBulkFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GcdBulkFast() = delete;
        /// <summary>二进制最大公约数。</summary>
        /// <param name="left">第一个数。</param>
        /// <param name="right">第二个数。</param>
        /// <returns>最大公约数。</returns>
        [[nodiscard]] static UInt64 Gcd(UInt64 left, UInt64 right) noexcept
        {
            if (left == 0) { return right; }
            if (right == 0) { return left; }
            Int32 shift = 0;
            while (((left | right) & 1ull) == 0)
            {
                left >>= 1;
                right >>= 1;
                ++shift;
            }
            while ((left & 1ull) == 0) { left >>= 1; }
            while (right != 0)
            {
                while ((right & 1ull) == 0) { right >>= 1; }
                if (left > right)
                {
                    const UInt64 swap = left;
                    left = right;
                    right = swap;
                }
                right -= left;
            }
            return left << shift;
        }
        /// <summary>最小公倍数（先除后乘，避免溢出）。</summary>
        /// <param name="left">第一个数。</param>
        /// <param name="right">第二个数。</param>
        /// <returns>最小公倍数；任一为 0 返回 0。</returns>
        [[nodiscard]] static UInt64 Lcm(UInt64 left, UInt64 right) noexcept
        {
            if (left == 0 || right == 0) { return 0; }
            return (left / Gcd(left, right)) * right;
        }
        /// <summary>求数组中所有元素的最大公约数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大公约数；空数组返回 0。</returns>
        [[nodiscard]] static UInt64 GcdOfArray(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            UInt64 result = values[0];
            for (SizeType index = 1; index < count && result != 1; ++index)
            {
                result = Gcd(result, values[index]);
            }
            return result;
        }
        /// <summary>统计数组中与给定值互素的元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">参照值。</param>
        /// <returns>互素元素个数。</returns>
        [[nodiscard]] static SizeType CountCoprime(const UInt64* values, SizeType count,
                                                   UInt64 value) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += Gcd(values[index], value) == 1 ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_GCDBULKFAST_H
