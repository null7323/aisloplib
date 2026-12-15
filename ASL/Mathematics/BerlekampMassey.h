#pragma once

// ============================================================================
//  ASL/Mathematics/BerlekampMassey.h
//  Berlekamp-Massey：由输出序列求最短线性递推，并预测后续项
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Mathematics/LinearRecurrence.h 不存在；Sequence / Series 是给出递推求通项，
//  这里补的是逆向问题：只给一段序列，求生成它的最短线性反馈移位寄存器
//  （LFSR）。这是序列密码分析、线性复杂度估计、递推外推的基础。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 全部在素数域 MOD = 1e9+7 上做，避免整数溢出；输入项按 MOD 取模；
//  * 经典 BM：维护连接多项式 C（C[0]=1）与上一次修正的 B、当前线性复杂度 L；
//    每当出现不一致 d，用 C ← C - (d/b)·x^m·B 修正，并更新 L、B、b、m；
//  * 系数输出 C[0..L]，满足 s[n] = -Σ_{i=1..L} C[i]·s[n-i] (mod MOD)；
//  * Predict 用该递推从已知项迭代到目标下标。
//
//  边界
//  --------------------------------------------------------------------------
//  空序列 / 长度不足项报错并返回 false；含负数的项按模域归一化；
//  预测下标小于序列长度时直接返回已知项。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Mathematics
{
    /// <summary>Berlekamp-Massey 最短线性递推（素数域 1e9+7）。</summary>
    class BerlekampMassey final
    {
    private:
        /// <summary>素数模。</summary>
        static constexpr UInt64 Modulus = 1000000007ull;

        /// <summary>模幂（快速幂）。</summary>
        /// <param name="base">底数。</param>
        /// <param name="exponent">指数。</param>
        /// <returns>base^exponent mod Modulus。</returns>
        [[nodiscard]] static UInt64 ModPow(UInt64 base, UInt64 exponent) noexcept
        {
            UInt64 result = 1;
            UInt64 value = base % Modulus;
            while (exponent != 0)
            {
                if ((exponent & 1ull) != 0)
                {
                    result = (result * value) % Modulus;
                }
                value = (value * value) % Modulus;
                exponent >>= 1;
            }
            return result;
        }

        /// <summary>把任意整数（含负数）归一化到模域。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>[0, Modulus) 内的代表元。</returns>
        [[nodiscard]] static UInt64 Normalize(Int64 value) noexcept
        {
            const Int64 remainder = value % static_cast<Int64>(Modulus);
            const Int64 normalized = (remainder < 0) ? remainder + static_cast<Int64>(Modulus) : remainder;
            return static_cast<UInt64>(normalized);
        }

    public:
        /// <summary>构造 <c>BerlekampMassey</c>：按参数初始化实例。</summary>
        BerlekampMassey() = delete;

        /// <summary>由输出序列求最短线性递推系数。</summary>
        /// <param name="sequence">输出序列（至少 2 项）。</param>
        /// <param name="coefficients">输出系数 C[0..L]，C[0]=1；满足 s[n]=-ΣC[i]s[n-i]。</param>
        /// <param name="error">错误信息；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        static bool Fit(const Collections::List<Int64>& sequence,
                        Collections::List<Int64>& coefficients, String& error)
        {
            coefficients.Clear();
            error = String();
            const SizeType n = sequence.Count();
            if (n < 2)
            {
                error = String("BerlekampMassey::Fit: sequence needs at least 2 terms");
                return false;
            }

            Collections::List<UInt64> s;
            s.Reserve(n);
            for (SizeType i = 0; i < n; ++i)
            {
                s.Add(Normalize(sequence[i]));
            }

            Collections::List<UInt64> C;
            Collections::List<UInt64> B;
            C.Add(1);
            B.Add(1);
            SizeType L = 0;
            SizeType m = 1;
            UInt64 b = 1;

            for (SizeType index = 0; index < n; ++index)
            {
                UInt64 discrepancy = s[index];
                for (SizeType i = 1; i <= L && i < C.Count(); ++i)
                {
                    discrepancy = (discrepancy + C[i] * s[index - i]) % Modulus;
                }
                if (discrepancy == 0)
                {
                    ++m;
                    continue;
                }
                if (2 * L <= index)
                {
                    Collections::List<UInt64> oldC;
                    oldC.AddRange(C);
                    const UInt64 factor = (discrepancy * ModPow(b, Modulus - 2)) % Modulus;
                    while (C.Count() < B.Count() + m)
                    {
                        C.Add(0);
                    }
                    for (SizeType i = 0; i < B.Count(); ++i)
                    {
                        C[i + m] = (C[i + m] + Modulus - (factor * B[i]) % Modulus) % Modulus;
                    }
                    L = index + 1 - L;
                    B = oldC;
                    b = discrepancy;
                    m = 1;
                }
                else
                {
                    const UInt64 factor = (discrepancy * ModPow(b, Modulus - 2)) % Modulus;
                    while (C.Count() < B.Count() + m)
                    {
                        C.Add(0);
                    }
                    for (SizeType i = 0; i < B.Count(); ++i)
                    {
                        C[i + m] = (C[i + m] + Modulus - (factor * B[i]) % Modulus) % Modulus;
                    }
                    ++m;
                }
            }

            for (SizeType i = 0; i < C.Count(); ++i)
            {
                coefficients.Add(static_cast<Int64>(C[i]));
            }
            return true;
        }

        /// <summary>用递推系数预测序列第 target 项。</summary>
        /// <param name="coefficients">递推系数 C（由 Fit 得到）。</param>
        /// <param name="known">已知初始项。</param>
        /// <param name="target">目标下标（0 基）。</param>
        /// <param name="output">预测值（模域代表元）。</param>
        /// <returns>系数合法返回 true。</returns>
        static bool Predict(const Collections::List<Int64>& coefficients,
                            const Collections::List<Int64>& known, SizeType target, Int64& output)
        {
            if (coefficients.IsEmpty() || known.IsEmpty())
            {
                return false;
            }
            if (target < known.Count())
            {
                output = Normalize(known[target]);
                return true;
            }
            const SizeType L = coefficients.Count() - 1;
            if (L == 0 || known.Count() < L)
            {
                return false;
            }
            Collections::List<UInt64> values;
            values.Reserve(target + 1);
            for (SizeType i = 0; i < known.Count(); ++i)
            {
                values.Add(Normalize(known[i]));
            }
            for (SizeType n = values.Count(); n <= target; ++n)
            {
                UInt64 sum = 0;
                for (SizeType i = 1; i <= L; ++i)
                {
                    sum = (sum + Normalize(coefficients[i]) * values[n - i]) % Modulus;
                }
                values.Add((Modulus - sum) % Modulus);
            }
            output = static_cast<Int64>(values[target]);
            return true;
        }
    };
}  // namespace ASL::Mathematics
