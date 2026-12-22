// ASL/Mathematics/PolyEvalFast.h
// Horner 多项式求值
#ifndef ASL_MATHEMATICS_POLYEVALFAST_H
#define ASL_MATHEMATICS_POLYEVALFAST_H
#include "../Core/Types.h"
namespace ASL::Mathematics
{
    /// <summary>多项式求值与导数（Horner 法）。</summary>
    /// <remarks>
    /// 系数按升幂给出（coeffs[0] 为常数项）；Horner 法只需 n 次乘加，
    /// 且每一步的中间值都可复用求出导数（同步 Horner）。
    /// </remarks>
    class PolyEvalFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PolyEvalFast() = delete;
        /// <summary>求多项式在 x 处的值。</summary>
        /// <param name="coefficients">系数（升幂）。</param>
        /// <param name="count">系数个数（次数 = count-1）。</param>
        /// <param name="x">自变量。</param>
        /// <returns>函数值；空系数返回 0。</returns>
        [[nodiscard]] static double Evaluate(const double* coefficients, SizeType count,
                                             double x) noexcept
        {
            if (coefficients == nullptr || count == 0) { return 0.0; }
            double result = coefficients[count - 1];
            for (SizeType i = count - 1; i > 0; --i)
            {
                result = result * x + coefficients[i - 1];
            }
            return result;
        }
        /// <summary>同时求值与导数。</summary>
        /// <param name="coefficients">系数（升幂）。</param>
        /// <param name="count">系数个数。</param>
        /// <param name="x">自变量。</param>
        /// <param name="derivative">输出导数值。</param>
        /// <returns>函数值。</returns>
        static double EvaluateWithDerivative(const double* coefficients, SizeType count, double x,
                                             double& derivative) noexcept
        {
            derivative = 0.0;
            if (coefficients == nullptr || count == 0) { return 0.0; }
            double result = coefficients[count - 1];
            for (SizeType i = count - 1; i > 0; --i)
            {
                derivative = derivative * x + result;
                result = result * x + coefficients[i - 1];
            }
            return result;
        }
        /// <summary>整数系数多项式求值（Int64 溢出按回绕处理）。</summary>
        /// <param name="coefficients">系数（升幂）。</param>
        /// <param name="count">系数个数。</param>
        /// <param name="x">自变量。</param>
        /// <returns>函数值。</returns>
        [[nodiscard]] static Int64 EvaluateInteger(const Int64* coefficients, SizeType count,
                                                   Int64 x) noexcept
        {
            if (coefficients == nullptr || count == 0) { return 0; }
            Int64 result = coefficients[count - 1];
            for (SizeType i = count - 1; i > 0; --i)
            {
                result = result * x + coefficients[i - 1];
            }
            return result;
        }
        /// <summary>求多项式的次数（末尾非零系数的最高次）。</summary>
        /// <param name="coefficients">系数（升幂）。</param>
        /// <param name="count">系数个数。</param>
        /// <returns>次数；全零返回 0。</returns>
        [[nodiscard]] static SizeType Degree(const double* coefficients, SizeType count) noexcept
        {
            if (coefficients == nullptr) { return 0; }
            SizeType degree = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (coefficients[i] != 0.0) { degree = i; }
            }
            return degree;
        }
    };
}
#endif  // ASL_MATHEMATICS_POLYEVALFAST_H
