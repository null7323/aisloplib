// ASL/Algorithms/PrefixProductMod.h
// 模前缀积与区间积
#ifndef ASL_ALGORITHMS_PREFIXPRODUCTMOD_H
#define ASL_ALGORITHMS_PREFIXPRODUCTMOD_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>模意义下的前缀积与区间积查询。</summary>
    /// <remarks>
    /// 前缀积配合模逆可在 O(1) 时间内回答区间积；
    /// 元素为 0 时乘积恒为 0，单独用零计数处理，逆元只在无零区间上使用。
    /// </remarks>
    class PrefixProductMod final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixProductMod() = delete;
        /// <summary>构建前缀积。</summary>
        /// <param name="values">元素数组（要求 0 ≤ 值 &lt; modulus）。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="modulus">模数（建议为素数）。</param>
        /// <param name="prefix">输出前缀积，长度 count+1，prefix[0] = 1。</param>
        /// <param name="zeroBefore">输出每个位置之前的零个数，长度 count+1。</param>
        /// <returns>参与构建的元素个数。</returns>
        static SizeType Build(const UInt64* values, SizeType count, UInt64 modulus,
                              UInt64* prefix, SizeType* zeroBefore)
        {
            if (values == nullptr || prefix == nullptr || zeroBefore == nullptr || modulus == 0)
            {
                return 0;
            }
            prefix[0] = 1 % modulus;
            zeroBefore[0] = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt64 value = values[i] % modulus;
                prefix[i + 1] = value == 0 ? prefix[i] : MulMod(prefix[i], value, modulus);
                zeroBefore[i + 1] = zeroBefore[i] + (value == 0 ? 1u : 0u);
            }
            return count;
        }
        /// <summary>查询区间 [begin, end) 的乘积。</summary>
        /// <param name="prefix">前缀积。</param>
        /// <param name="zeroBefore">零个数前缀和。</param>
        /// <param name="begin">区间起点（含）。</param>
        /// <param name="end">区间终点（不含）。</param>
        /// <param name="modulus">模数。</param>
        /// <returns>区间积；区间非法返回 0。</returns>
        [[nodiscard]] static UInt64 RangeProduct(const UInt64* prefix, const SizeType* zeroBefore,
                                                 SizeType begin, SizeType end, UInt64 modulus)
        {
            if (prefix == nullptr || zeroBefore == nullptr || modulus == 0 || begin >= end)
            {
                return 0;
            }
            if (zeroBefore[end] - zeroBefore[begin] > 0) { return 0; }
            UInt64 inverse = 0;
            if (!Inverse(prefix[begin], modulus, inverse)) { return 0; }
            return MulMod(prefix[end], inverse, modulus);
        }
        /// <summary>非模意义的前缀积（饱和到 64 位最大值）。</summary>
        /// <param name="values">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="prefix">输出前缀积，长度 count+1。</param>
        /// <returns>参与构建的元素个数。</returns>
        static SizeType BuildSaturating(const UInt64* values, SizeType count, UInt64* prefix) noexcept
        {
            if (values == nullptr || prefix == nullptr) { return 0; }
            const UInt64 maxValue = ~static_cast<UInt64>(0);
            prefix[0] = 1;
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt64 previous = prefix[i];
                if (previous == maxValue || values[i] > maxValue / previous)
                {
                    prefix[i + 1] = maxValue;
                }
                else
                {
                    prefix[i + 1] = previous * values[i];
                }
            }
            return count;
        }
    private:
        /// <summary>模乘（倍增累加，避免溢出）。</summary>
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
                if ((right & 1u) != 0)
                {
                    result = result >= modulus - left ? result - (modulus - left) : result + left;
                }
                left = left >= modulus - left ? left - (modulus - left) : left + left;
                right >>= 1;
            }
            return result;
        }
        /// <summary>扩展欧几里得求模逆。</summary>
        /// <param name="value">被求逆数。</param>
        /// <param name="modulus">模数。</param>
        /// <param name="inverse">输出逆元。</param>
        /// <returns>存在逆元返回 true。</returns>
        [[nodiscard]] static bool Inverse(UInt64 value, UInt64 modulus, UInt64& inverse) noexcept
        {
            if (modulus <= 1) { return false; }
            Int64 oldR = static_cast<Int64>(modulus);
            Int64 r = static_cast<Int64>(value % modulus);
            Int64 oldS = 0;
            Int64 s = 1;
            while (r != 0)
            {
                const Int64 quotient = oldR / r;
                const Int64 nextR = oldR - quotient * r;
                const Int64 nextS = oldS - quotient * s;
                oldR = r;
                r = nextR;
                oldS = s;
                s = nextS;
            }
            if (oldR != 1) { return false; }
            if (oldS < 0) { oldS += static_cast<Int64>(modulus); }
            inverse = static_cast<UInt64>(oldS % static_cast<Int64>(modulus));
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_PREFIXPRODUCTMOD_H
