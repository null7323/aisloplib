// ASL/Algorithms/FloatUlpCompare.h
// 浮点的 ULP 距离与相邻值
#ifndef ASL_ALGORITHMS_FLOATULPCOMPARE_H
#define ASL_ALGORITHMS_FLOATULPCOMPARE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>浮点数的 ULP 距离与相邻值推进。</summary>
    /// <remarks>
    /// 把 double 的二进制按符号位"折叠"成单调递增的整数序列：正数直接取位模式，
    /// 负数取按位取反。这样两个浮点之间的 ULP 距离就是两个整数之差，
    /// 不受量级影响，也不需要除法；+0 与 -0 折叠后相差 1，比较时需单独处理。
    /// </remarks>
    class FloatUlpCompare final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FloatUlpCompare() = delete;
        /// <summary>把浮点折叠成可比较的无符号整数。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>单调有序的 64 位表示（负数取反后落在低位）。</returns>
        [[nodiscard]] static UInt64 OrderedBits(Float64 value) noexcept
        {
            const UInt64 raw = ToBits(value);
            if ((raw & 0x8000000000000000ull) != 0) { return ~raw; }
            return raw | 0x8000000000000000ull;
        }
        /// <summary>求两个浮点之间的 ULP 距离。</summary>
        /// <param name="left">第一个值。</param>
        /// <param name="right">第二个值。</param>
        /// <returns>ULP 距离（非负）。</returns>
        [[nodiscard]] static UInt64 Distance(Float64 left, Float64 right) noexcept
        {
            const UInt64 a = OrderedBits(left);
            const UInt64 b = OrderedBits(right);
            return a > b ? a - b : b - a;
        }
        /// <summary>按 ULP 容差判断近似相等。</summary>
        /// <param name="left">第一个值。</param>
        /// <param name="right">第二个值。</param>
        /// <param name="tolerance">允许的 ULP 距离。</param>
        /// <returns>距离不超过容差返回 true；完全相等直接返回 true。</returns>
        [[nodiscard]] static bool NearlyEqual(Float64 left, Float64 right,
                                              UInt64 tolerance) noexcept
        {
            if (left == right) { return true; }
            return Distance(left, right) <= tolerance;
        }
        /// <summary>求下一个可表示的浮点值。</summary>
        /// <param name="value">起点。</param>
        /// <param name="upward">true 朝正无穷，false 朝负无穷。</param>
        /// <returns>相邻浮点值。</returns>
        [[nodiscard]] static Float64 NextAfter(Float64 value, bool upward) noexcept
        {
            const UInt64 raw = ToBits(value);
            UInt64 next = 0;
            const bool negative = (raw & 0x8000000000000000ull) != 0;
            if (value == 0.0)
            {
                next = upward ? 1ull : (0x8000000000000001ull);
            }
            else if (negative == upward)
            {
                next = raw - 1ull;
            }
            else
            {
                next = raw + 1ull;
            }
            return FromBits(next);
        }
    private:
        /// <summary>取位模式。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>64 位位模式。</returns>
        static UInt64 ToBits(Float64 value) noexcept
        {
            UInt64 bits = 0;
            const SizeType size = sizeof(Float64) < sizeof(UInt64) ? sizeof(Float64) : sizeof(UInt64);
            const Byte* source = reinterpret_cast<const Byte*>(&value);
            Byte* target = reinterpret_cast<Byte*>(&bits);
            for (SizeType index = 0; index < size; ++index) { target[index] = source[index]; }
            return bits;
        }
        /// <summary>由位模式还原浮点。</summary>
        /// <param name="bits">64 位位模式。</param>
        /// <returns>浮点值。</returns>
        static Float64 FromBits(UInt64 bits) noexcept
        {
            Float64 value = 0.0;
            const SizeType size = sizeof(Float64) < sizeof(UInt64) ? sizeof(Float64) : sizeof(UInt64);
            const Byte* source = reinterpret_cast<const Byte*>(&bits);
            Byte* target = reinterpret_cast<Byte*>(&value);
            for (SizeType index = 0; index < size; ++index) { target[index] = source[index]; }
            return value;
        }
    };
}
#endif  // ASL_ALGORITHMS_FLOATULPCOMPARE_H
