// ASL/Algorithms/SqrtRemFast.h
// 整数平方根与余数
#ifndef ASL_ALGORITHMS_SQRTREMFAST_H
#define ASL_ALGORITHMS_SQRTREMFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>整数平方根与余数（同一次逐位开方给出）。</summary>
    /// <remarks>
    /// 逐位开方在归位时顺带扣减被开方数，结束时剩下的就是 value - root²，
    /// 因此"取根 + 取余"只需一遍扫描，不必再算一次乘法。
    /// </remarks>
    class SqrtRemFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SqrtRemFast() = delete;
        /// <summary>求整数平方根与余数。</summary>
        /// <param name="value">被开方数。</param>
        /// <param name="remainder">输出 value - floor(sqrt(value))²。</param>
        /// <returns>floor(sqrt(value))。</returns>
        [[nodiscard]] static UInt64 RootRemainder(UInt64 value, UInt64& remainder) noexcept
        {
            UInt64 result = 0;
            UInt64 bit = static_cast<UInt64>(1) << 62;
            while (bit > value) { bit >>= 2; }
            while (bit != 0)
            {
                if (value >= result + bit)
                {
                    value -= result + bit;
                    result = (result >> 1) + bit;
                }
                else
                {
                    result >>= 1;
                }
                bit >>= 2;
            }
            remainder = value;
            return result;
        }
        /// <summary>仅求整数平方根。</summary>
        /// <param name="value">被开方数。</param>
        /// <returns>floor(sqrt(value))。</returns>
        [[nodiscard]] static UInt64 Root(UInt64 value) noexcept
        {
            UInt64 remainder = 0;
            return RootRemainder(value, remainder);
        }
        /// <summary>判断是否为完全平方数。</summary>
        /// <param name="value">被检查数。</param>
        /// <returns>是完全平方数返回 true。</returns>
        [[nodiscard]] static bool IsSquare(UInt64 value) noexcept
        {
            UInt64 remainder = 0;
            (void)RootRemainder(value, remainder);
            return remainder == 0;
        }
        /// <summary>向上取整的平方根。</summary>
        /// <param name="value">被开方数。</param>
        /// <returns>ceil(sqrt(value))；0 返回 0。</returns>
        [[nodiscard]] static UInt64 CeilRoot(UInt64 value) noexcept
        {
            UInt64 remainder = 0;
            const UInt64 root = RootRemainder(value, remainder);
            return remainder == 0 ? root : root + 1;
        }
    };
}
#endif  // ASL_ALGORITHMS_SQRTREMFAST_H
