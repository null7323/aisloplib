#pragma once

// ============================================================================
//  ASL/Mathematics/Series.h
//  级数求和、收敛加速与连分数（数值分析常用工具）
//
//  内容
//  --------------------------------------------------------------------------
//    SeriesResult     —— 求和结果（值 / 项数 / 是否收敛 / 最后一项）
//    Series::Sum      —— 逐项求和，连续两项相对小量视为收敛
//    AitkenDeltaSquared —— Aitken Δ² 序列加速
//    Richardson       —— Richardson 外推（一阶误差）
//    EulerTransform   —— 交错级数的 Euler 变换（差分表 / 2^(k+1)）
//    ContinuedFraction—— 修正 Lentz 算法求连分数
//
//  约定
//  --------------------------------------------------------------------------
//    * Sum 的 term(n) 从 n=0 开始，返回第 n 项；不要求正项级数；
//    * 加速方法只改变收敛速度，不改变目标值，请自行确认适用前提
//      （Aitken 要求线性收敛、Euler 要求交错且项递减）；
//    * 连分数形式为 b0 + a1/(b1 + a2/(b2 + …))，numerators 给 a1..，
//      denominators 给 b0..；修改 Lentz 在 ScalarTraits<T>::FromDouble(1e-30) 处截断避免除零。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "ScalarTraits.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>级数求和结果。</summary>
    template <typename T = Float64>
    struct SeriesResult
    {
        /// <summary>部分和。</summary>
        T Value = ScalarTraits<T>::Zero();
        /// <summary>实际累加的项数。</summary>
        SizeType Terms = 0;
        /// <summary>是否按容差收敛。</summary>
        bool Converged = false;
        /// <summary>最后一项。</summary>
        T LastTerm = ScalarTraits<T>::Zero();
    };

    /// <summary>级数与连分数静态门面。</summary>
    template <typename T = Float64>
    class Series final
    {
    private:
        /// <summary>Lentz 算法里避免除零的极小值。</summary>
        /// <returns>1e-30（按 T 转换）。</returns>
        [[nodiscard]] static T Tiny() noexcept { return ScalarTraits<T>::FromDouble(1e-30); }

    public:
        template <typename Term>
        /// <summary>逐项求和。</summary>
        /// <typeparam name="Term">项函数类型：T operator()(SizeType n)。</typeparam>
        /// <param name="term">第 n 项（n 从 0 开始）。</param>
        /// <param name="tolerance">相对收敛容差。</param>
        /// <param name="maxTerms">最大项数。</param>
        /// <returns>求和结果。</returns>
        [[nodiscard]] static SeriesResult<T> Sum(Term term, T tolerance = ScalarTraits<T>::FromDouble(1e-12),
                                              SizeType maxTerms = 100000)
        {
            if (!(tolerance > ScalarTraits<T>::Zero()) || maxTerms == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("tolerance/maxTerms");
            }
            SeriesResult<T> result;
            T sum = ScalarTraits<T>::Zero();
            SizeType smallStreak = 0;
            for (SizeType index = 0; index < maxTerms; ++index)
            {
                const T value = term(index);
                sum += value;
                ++result.Terms;
                result.LastTerm = value;
                const T scale = std::max(ScalarTraits<T>::One(), ScalarTraits<T>::Abs(sum));
                if (ScalarTraits<T>::Abs(value) <= tolerance * scale)
                {
                    ++smallStreak;
                    if (smallStreak >= 2 && index > 0)
                    {
                        result.Converged = true;
                        break;
                    }
                }
                else
                {
                    smallStreak = 0;
                }
            }
            result.Value = sum;
            return result;
        }

        /// <summary>Aitken Δ² 加速：由三个相邻部分和估计极限。</summary>
        /// <param name="first">s₀。</param>
        /// <param name="second">s₁。</param>
        /// <param name="third">s₂。</param>
        /// <returns>加速后的值；分母为零时原样返回 s₂。</returns>
        [[nodiscard]] static T AitkenDeltaSquared(T first, T second,
                                                        T third) noexcept
        {
            const T delta = third - second;
            const T denominator = delta - (second - first);
            if (ScalarTraits<T>::Abs(denominator) < ScalarTraits<T>::FromDouble(1e-30)) { return third; }
            return third - delta * delta / denominator;
        }

        /// <summary>Richardson 外推（一阶误差）。</summary>
        /// <param name="coarse">步长 h 的结果。</param>
        /// <param name="fine">步长 h/ratio 的结果。</param>
        /// <param name="ratio">步长比（h_coarse / h_fine），必须大于 1。</param>
        /// <returns>外推值。</returns>
        [[nodiscard]] static T Richardson(T coarse, T fine,
                                                T ratio) noexcept
        {
            if (!(ratio > ScalarTraits<T>::One())) { return fine; }
            return fine + (fine - coarse) / (ratio - ScalarTraits<T>::One());
        }

        /// <summary>交错级数的 Euler 变换。</summary>
        /// <param name="terms">a₀, a₁, …（对应 a₀ − a₁ + a₂ − …）。</param>
        /// <returns>变换后的和；空列表返回 0。</returns>
        [[nodiscard]] static T EulerTransform(
            const Collections::List<T>& terms)
        {
            if (terms.IsEmpty()) { return ScalarTraits<T>::Zero(); }
            std::vector<T> row;
            row.reserve(terms.Count());
            for (SizeType i = 0; i < terms.Count(); ++i) { row.push_back(terms[i]); }
            T sum = ScalarTraits<T>::Zero();
            T denominator = ScalarTraits<T>::FromDouble(2.0);
            while (!row.empty())
            {
                sum += row[0] / denominator;
                denominator *= ScalarTraits<T>::FromDouble(2.0);
                for (SizeType i = 0; i + 1 < row.size(); ++i)
                {
                    row[i] = row[i] - row[i + 1];
                }
                row.pop_back();
            }
            return sum;
        }

        /// <summary>修正 Lentz 算法求连分数 b₀ + a₁/(b₁ + a₂/(b₂ + …))。</summary>
        /// <param name="numerators">a₁, a₂, …。</param>
        /// <param name="denominators">b₀, b₁, …（至少一个）。</param>
        /// <param name="tolerance">收敛容差。</param>
        /// <param name="maxIterations">最大迭代次数。</param>
        /// <returns>连分数值。</returns>
        [[nodiscard]] static T ContinuedFraction(
            const Collections::List<T>& numerators,
            const Collections::List<T>& denominators,
            T tolerance = 1e-14, SizeType maxIterations = 1000)
        {
            if (denominators.IsEmpty() || !(tolerance > ScalarTraits<T>::Zero()) || maxIterations == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange(
                    "denominators/tolerance/maxIterations");
            }
            T fraction = denominators[0];
            if (ScalarTraits<T>::Abs(fraction) < Tiny()) { fraction = Tiny(); }
            T previous = fraction;
            T current = ScalarTraits<T>::Zero();
            for (SizeType index = 0; index < numerators.Count() &&
                                     index < maxIterations; ++index)
            {
                const T numerator = numerators[index];
                const T denominator = index + 1 < denominators.Count()
                                            ? denominators[index + 1] : ScalarTraits<T>::One();
                current = denominator + numerator * current;
                if (ScalarTraits<T>::Abs(current) < Tiny()) { current = Tiny(); }
                current = ScalarTraits<T>::One() / current;
                previous = denominator + numerator / previous;
                if (ScalarTraits<T>::Abs(previous) < Tiny()) { previous = Tiny(); }
                const T delta = current * previous;
                fraction *= delta;
                if (ScalarTraits<T>::Abs(delta - ScalarTraits<T>::One()) < tolerance) { break; }
            }
            return fraction;
        }
    };
}
