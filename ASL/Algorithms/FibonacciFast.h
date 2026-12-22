// ASL/Algorithms/FibonacciFast.h
// 快速倍增斐波那契
#ifndef ASL_ALGORITHMS_FIBONACCIFAST_H
#define ASL_ALGORITHMS_FIBONACCIFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>斐波那契数列（快速倍增，对数步）。</summary>
    /// <remarks>
    /// 递推式 F(2k)=F(k)*(2F(k+1)-F(k))、F(2k+1)=F(k)^2+F(k+1)^2，
    /// 按 n 的二进制位自高向低展开，n 步只需 O(log n) 次乘法。
    /// </remarks>
    class FibonacciFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FibonacciFast() = delete;
        /// <summary>求第 n 个斐波那契数（F(0)=0，F(1)=1）。</summary>
        /// <param name="n">序号。</param>
        /// <returns>F(n)；超出 64 位时按无符号回绕。</returns>
        [[nodiscard]] static UInt64 Value(UInt32 n) noexcept
        {
            UInt64 current = 0;
            UInt64 next = 1;
            for (Int32 bit = HighestBit(n); bit >= 0; --bit)
            {
                const UInt64 doubled = current * ((next << 1) - current);
                const UInt64 pair = current * current + next * next;
                if (((n >> bit) & 1u) != 0)
                {
                    current = pair;
                    next = doubled + pair;
                }
                else
                {
                    current = doubled;
                    next = pair;
                }
            }
            return current;
        }
        /// <summary>求第 n 个斐波那契数对 modulus 取模的结果。</summary>
        /// <param name="n">序号。</param>
        /// <param name="modulus">模数，为 0 时退化为 UInt64 回绕版本。</param>
        /// <returns>F(n) mod modulus。</returns>
        [[nodiscard]] static UInt64 ValueMod(UInt32 n, UInt64 modulus) noexcept
        {
            if (modulus == 0) { return Value(n); }
            UInt64 current = 0;
            UInt64 next = 1 % modulus;
            for (Int32 bit = HighestBit(n); bit >= 0; --bit)
            {
                const UInt64 twiceNext = AddMod(next, next, modulus);
                const UInt64 step = SubMod(twiceNext, current, modulus);
                const UInt64 doubled = MulMod(current, step, modulus);
                const UInt64 squares = AddMod(MulMod(current, current, modulus),
                                              MulMod(next, next, modulus), modulus);
                if (((n >> bit) & 1u) != 0)
                {
                    current = squares;
                    next = AddMod(doubled, squares, modulus);
                }
                else
                {
                    current = doubled;
                    next = squares;
                }
            }
            return current;
        }
        /// <summary>判断一个数是否为斐波那契数（2^32 以内）。</summary>
        /// <param name="value">待判断的数。</param>
        /// <returns>是斐波那契数返回 true。</returns>
        [[nodiscard]] static bool IsFibonacci(UInt64 value) noexcept
        {
            if (value > 2971215073ull) { return false; }
            UInt64 previous = 0;
            UInt64 current = 1;
            while (previous < value)
            {
                const UInt64 sum = previous + current;
                previous = current;
                current = sum;
            }
            return previous == value;
        }
    private:
        /// <summary>取输入的最高有效位序号。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位序号；0 返回 0。</returns>
        [[nodiscard]] static Int32 HighestBit(UInt32 value) noexcept
        {
            Int32 bit = 0;
            while (value > 1)
            {
                value >>= 1;
                ++bit;
            }
            return bit;
        }
        /// <summary>模加（先减模数避免溢出）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <param name="modulus">模数。</param>
        /// <returns>(left+right) mod modulus。</returns>
        [[nodiscard]] static UInt64 AddMod(UInt64 left, UInt64 right, UInt64 modulus) noexcept
        {
            if (left >= modulus - right) { return left - (modulus - right); }
            return left + right;
        }
        /// <summary>模减。</summary>
        /// <param name="left">被减数。</param>
        /// <param name="right">减数。</param>
        /// <param name="modulus">模数。</param>
        /// <returns>(left-right) mod modulus。</returns>
        [[nodiscard]] static UInt64 SubMod(UInt64 left, UInt64 right, UInt64 modulus) noexcept
        {
            return left >= right ? left - right : modulus - (right - left);
        }
        /// <summary>模乘（倍增累加，避免 128 位依赖）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <param name="modulus">模数。</param>
        /// <returns>(left*right) mod modulus。</returns>
        [[nodiscard]] static UInt64 MulMod(UInt64 left, UInt64 right, UInt64 modulus) noexcept
        {
            UInt64 result = 0;
            left %= modulus;
            while (right != 0)
            {
                if ((right & 1u) != 0) { result = AddMod(result, left, modulus); }
                left = AddMod(left, left, modulus);
                right >>= 1;
            }
            return result;
        }
    };
}
#endif  // ASL_ALGORITHMS_FIBONACCIFAST_H
