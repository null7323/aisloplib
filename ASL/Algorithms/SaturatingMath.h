// ASL/Algorithms/SaturatingMath.h
// 饱和算术
#ifndef ASL_ALGORITHMS_SATURATINGMATH_H
#define ASL_ALGORITHMS_SATURATINGMATH_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>无符号饱和加/减/乘。</summary>
    /// <remarks>
    /// 用"结果回绕后与操作数比较"判定溢出，全程无分支预测代价高的除法，
    /// 适合尺寸计算、计数器累加等不允许回绕的场合。
    /// </remarks>
    class SaturatingMath final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SaturatingMath() = delete;
        /// <summary>饱和加法。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>和；溢出返回 64 位最大值。</returns>
        [[nodiscard]] static UInt64 Add(UInt64 left, UInt64 right) noexcept
        {
            const UInt64 sum = left + right;
            return sum < left ? ~static_cast<UInt64>(0) : sum;
        }
        /// <summary>饱和减法。</summary>
        /// <param name="left">被减数。</param>
        /// <param name="right">减数。</param>
        /// <returns>差；下溢返回 0。</returns>
        [[nodiscard]] static UInt64 Sub(UInt64 left, UInt64 right) noexcept
        {
            return left < right ? 0 : left - right;
        }
        /// <summary>饱和乘法。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>积；溢出返回 64 位最大值。</returns>
        [[nodiscard]] static UInt64 Mul(UInt64 left, UInt64 right) noexcept
        {
            if (left == 0 || right == 0) { return 0; }
            const UInt64 maximum = ~static_cast<UInt64>(0);
            if (left > maximum / right) { return maximum; }
            return left * right;
        }
        /// <summary>饱和转换为 32 位。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>超过 32 位上限时返回 0xFFFFFFFF。</returns>
        [[nodiscard]] static UInt32 ToUInt32(UInt64 value) noexcept
        {
            return value > 0xFFFFFFFFull ? 0xFFFFFFFFu : static_cast<UInt32>(value);
        }
        /// <summary>把有符号差值饱和转换到无符号。</summary>
        /// <param name="value">有符号值。</param>
        /// <returns>负数返回 0，其余按原值。</returns>
        [[nodiscard]] static UInt64 FromSigned(Int64 value) noexcept
        {
            return value < 0 ? 0ull : static_cast<UInt64>(value);
        }
    };
}
#endif  // ASL_ALGORITHMS_SATURATINGMATH_H
