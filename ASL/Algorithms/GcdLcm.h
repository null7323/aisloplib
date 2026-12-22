// ASL/Algorithms/GcdLcm.h
// 最大公约数与最小公倍数
#ifndef ASL_ALGORITHMS_GCDLCM_H
#define ASL_ALGORITHMS_GCDLCM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>最大公约数与最小公倍数工具。</summary>
    class GcdLcm final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GcdLcm() = delete;
        /// <summary>求两个有符号 64 位整数的最大公约数（结果非负）。</summary>
        /// <param name="left">第一个整数。</param>
        /// <param name="right">第二个整数。</param>
        /// <returns>最大公约数；两数均为 0 时返回 0。</returns>
        [[nodiscard]] static Int64 Gcd(Int64 left, Int64 right)
        {
            UInt64 a = Magnitude(left);
            UInt64 b = Magnitude(right);
            while (b != 0)
            {
                const UInt64 remainder = a % b;
                a = b;
                b = remainder;
            }
            return static_cast<Int64>(a);
        }
        /// <summary>求两个有符号 64 位整数的最小公倍数（结果非负）。</summary>
        /// <param name="left">第一个整数。</param>
        /// <param name="right">第二个整数。</param>
        /// <returns>最小公倍数；任一为 0 或结果超出 Int64 正值上限时返回 0。</returns>
        [[nodiscard]] static Int64 Lcm(Int64 left, Int64 right)
        {
            if (left == 0 || right == 0) { return 0; }
            const UInt64 a = Magnitude(left);
            const UInt64 b = Magnitude(right);
            UInt64 x = a, y = b;
            while (y != 0)
            {
                const UInt64 remainder = x % y;
                x = y;
                y = remainder;
            }
            const UInt64 reduced = a / x;
            const UInt64 limit = static_cast<UInt64>(0x7FFFFFFFFFFFFFFFll);
            if (reduced > limit / b) { return 0; }
            return static_cast<Int64>(reduced * b);
        }
    private:
        /// <summary>把有符号整数转成幅度，正确处理最小值。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>无符号幅度。</returns>
        [[nodiscard]] static UInt64 Magnitude(Int64 value) noexcept
        {
            return value < 0 ? static_cast<UInt64>(-(value + 1)) + 1u
                             : static_cast<UInt64>(value);
        }
    };
}
#endif  // ASL_ALGORITHMS_GCDLCM_H
