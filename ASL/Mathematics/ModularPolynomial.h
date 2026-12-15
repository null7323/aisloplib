#pragma once

// ============================================================================
//  ASL/Mathematics/ModularPolynomial.h
//  模 998244353 的多项式：NTT 乘法、朴素乘法、加减、导数、求值
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  BigInt 只有 Karatsuba，Fourier 处理复数 FFT；模素数多项式乘法需要 NTT：
//  998244353 = 119*2^23+1，原根 3，是竞赛/密码/编码理论最常用的 NTT 模数。
//  本模块提供迭代 NTT 与多项式基本运算，可作为形式幂级数、组合计数和 CRC
//  类算法的基础。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 迭代 Cooley-Tukey NTT，原地位反转，长度必须是 2 的幂且 ≤2^23；
//  * 乘法结果长度超出范围时返回空（调用方应分段）；
//  * 朴素乘法保留为对照/小规模路径；加法/减法按较长长度补齐；
//  * 导数、Horner 求值、去尾零都是 O(n)；
//  * 所有系数是 [0, Modulus) 的规范值。
//
//  边界
//  --------------------------------------------------------------------------
//  * 空多项式视为 0；乘法任一为空返回空；
//  * NTT 长度超过 2^23 或结果长度不是 2 的幂时返回空；
//  * 输入系数若 ≥Modulus 会先取模。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>模 998244353 多项式运算。</summary>
    class ModularPolynomial final
    {
    public:
        /// <summary>模数。</summary>
        static constexpr UInt32 Modulus = 998244353u;
        /// <summary>原根。</summary>
        static constexpr UInt32 PrimitiveRoot = 3u;
        /// <summary>系数序列。</summary>
        using Coefficients = std::vector<UInt32>;

    private:
        /// <summary>模乘（64 位中间）。</summary>
        static UInt32 MultiplyMod(UInt32 left, UInt32 right) noexcept
        {
            return static_cast<UInt32>(
                (static_cast<UInt64>(left) * right) % Modulus);
        }

        /// <summary>快速幂。</summary>
        static UInt32 PowerMod(UInt32 base, UInt64 exponent) noexcept
        {
            UInt32 result = 1;
            while (exponent != 0)
            {
                if ((exponent & 1u) != 0) { result = MultiplyMod(result, base); }
                base = MultiplyMod(base, base);
                exponent >>= 1;
            }
            return result;
        }

        /// <summary>原地 NTT。</summary>
        static bool Transform(Coefficients& values, bool inverse)
        {
            const SizeType count = values.size();
            if (count == 0) { return true; }
            if ((count & (count - 1)) != 0) { return false; }
            for (SizeType i = 1, j = 0; i < count; ++i)
            {
                SizeType bit = count >> 1;
                for (; (j & bit) != 0; bit >>= 1) { j ^= bit; }
                j ^= bit;
                if (i < j) { std::swap(values[i], values[j]); }
            }
            for (SizeType length = 2; length <= count; length <<= 1)
            {
                UInt32 root = PowerMod(PrimitiveRoot, (Modulus - 1) / length);
                if (inverse) { root = PowerMod(root, Modulus - 2); }
                for (SizeType i = 0; i < count; i += length)
                {
                    UInt32 factor = 1;
                    const SizeType half = length >> 1;
                    for (SizeType j = 0; j < half; ++j)
                    {
                        const UInt32 even = values[i + j];
                        const UInt32 odd = MultiplyMod(values[i + j + half], factor);
                        UInt32 sum = even + odd;
                        if (sum >= Modulus) { sum -= Modulus; }
                        const UInt32 difference = (even >= odd) ? (even - odd)
                                                                : (even + Modulus - odd);
                        values[i + j] = sum;
                        values[i + j + half] = difference;
                        factor = MultiplyMod(factor, root);
                    }
                }
            }
            if (inverse)
            {
                const UInt32 inverseCount = PowerMod(static_cast<UInt32>(count),
                                                     Modulus - 2);
                for (UInt32& value : values) { value = MultiplyMod(value, inverseCount); }
            }
            return true;
        }

    public:
        /// <summary>构造 <c>ModularPolynomial</c>：按参数初始化实例。</summary>
        ModularPolynomial() = delete;

        /// <summary>去尾零。</summary>
        static void Trim(Coefficients& values)
        {
            while (!values.empty() && values.back() == 0) { values.pop_back(); }
        }

        /// <summary>加法。</summary>
        static Coefficients Add(const Coefficients& left, const Coefficients& right)
        {
            const SizeType size = std::max(left.size(), right.size());
            Coefficients result(size, 0);
            for (SizeType i = 0; i < size; ++i)
            {
                const UInt32 a = (i < left.size()) ? left[i] % Modulus : 0;
                const UInt32 b = (i < right.size()) ? right[i] % Modulus : 0;
                UInt32 sum = a + b;
                if (sum >= Modulus) { sum -= Modulus; }
                result[i] = sum;
            }
            Trim(result);
            return result;
        }

        /// <summary>减法。</summary>
        static Coefficients Subtract(const Coefficients& left,
                                     const Coefficients& right)
        {
            const SizeType size = std::max(left.size(), right.size());
            Coefficients result(size, 0);
            for (SizeType i = 0; i < size; ++i)
            {
                const UInt32 a = (i < left.size()) ? left[i] % Modulus : 0;
                const UInt32 b = (i < right.size()) ? right[i] % Modulus : 0;
                result[i] = (a >= b) ? (a - b) : (a + Modulus - b);
            }
            Trim(result);
            return result;
        }

        /// <summary>朴素乘法（小规模/对照）。</summary>
        static Coefficients MultiplyNaive(const Coefficients& left,
                                          const Coefficients& right)
        {
            if (left.empty() || right.empty()) { return Coefficients(); }
            Coefficients result(left.size() + right.size() - 1, 0);
            for (SizeType i = 0; i < left.size(); ++i)
            {
                const UInt32 a = left[i] % Modulus;
                for (SizeType j = 0; j < right.size(); ++j)
                {
                    result[i + j] = static_cast<UInt32>(
                        (result[i + j] + static_cast<UInt64>(a)
                         * (right[j] % Modulus)) % Modulus);
                }
            }
            Trim(result);
            return result;
        }

        /// <summary>NTT 乘法。</summary>
        /// <param name="left">左多项式。</param>
        /// <param name="right">右多项式。</param>
        /// <returns>乘积；超出 NTT 长度上限时返回空。</returns>
        static Coefficients Multiply(const Coefficients& left,
                                     const Coefficients& right)
        {
            if (left.empty() || right.empty() || left.size() + right.size() - 1 > (1u << 23))
            {
                return Coefficients();
            }
            SizeType size = 1;
            while (size < left.size() + right.size() - 1) { size <<= 1; }
            Coefficients a(size, 0);
            Coefficients b(size, 0);
            for (SizeType i = 0; i < left.size(); ++i) { a[i] = left[i] % Modulus; }
            for (SizeType i = 0; i < right.size(); ++i) { b[i] = right[i] % Modulus; }
            if (!Transform(a, false) || !Transform(b, false)) { return Coefficients(); }
            for (SizeType i = 0; i < size; ++i) { a[i] = MultiplyMod(a[i], b[i]); }
            if (!Transform(a, true)) { return Coefficients(); }
            a.resize(left.size() + right.size() - 1);
            Trim(a);
            return a;
        }

        /// <summary>导数。</summary>
        static Coefficients Derivative(const Coefficients& values)
        {
            if (values.size() <= 1) { return Coefficients(); }
            Coefficients result(values.size() - 1, 0);
            for (SizeType i = 1; i < values.size(); ++i)
            {
                result[i - 1] = static_cast<UInt32>(
                    (static_cast<UInt64>(values[i] % Modulus) * (i % Modulus))
                    % Modulus);
            }
            Trim(result);
            return result;
        }

        /// <summary>Horner 求值。</summary>
        static UInt32 Evaluate(const Coefficients& values, UInt32 x)
        {
            UInt32 result = 0;
            for (SizeType i = values.size(); i-- > 0; )
            {
                result = static_cast<UInt32>(
                    (static_cast<UInt64>(result) * (x % Modulus) + values[i] % Modulus)
                    % Modulus);
            }
            return result;
        }
    };
}  // namespace ASL::Mathematics
