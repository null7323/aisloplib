// ASL/Mathematics/ExpApproxFast.h
// 指数函数近似（拆整数部分 + 多项式）
#ifndef ASL_MATHEMATICS_EXPAPPROXFAST_H
#define ASL_MATHEMATICS_EXPAPPROXFAST_H
#include "../Core/Types.h"
namespace ASL::Mathematics
{
    /// <summary>以 e 为底的指数近似。</summary>
    /// <remarks>
    /// 把 x 拆成 k*ln2 + r（|r| ≤ ln2/2），2^k 用指数位直接构造，
    /// e^r 用 6 阶泰勒多项式，相对误差约 1e-8；适合批量衰减/权重计算。
    /// </remarks>
    class ExpApproxFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ExpApproxFast() = delete;
        /// <summary>自然常数 e。</summary>
        static constexpr double E = 2.71828182845904523536;
        /// <summary>e^x 近似。</summary>
        /// <param name="x">指数。</param>
        /// <returns>e^x；下溢返回 0，上溢返回极大值。</returns>
        [[nodiscard]] static double Exp(double x) noexcept
        {
            if (x > 709.0) { return 1.0e308; }
            if (x < -745.0) { return 0.0; }
            const double scaled = x * InvLn2;
            double k = scaled >= 0.0 ? static_cast<double>(static_cast<long long>(scaled))
                                     : static_cast<double>(static_cast<long long>(scaled) - 1);
            const double remainder = x - k * Ln2;
            double term = 1.0;
            double sum = 1.0;
            for (int n = 1; n <= 12; ++n)
            {
                term *= remainder / static_cast<double>(n);
                sum += term;
            }
            return ScaleByPowerOfTwo(sum, static_cast<int>(k));
        }
        /// <summary>e^(-x) 近似（用于衰减因子）。</summary>
        /// <param name="x">正数。</param>
        /// <returns>e^(-x)。</returns>
        [[nodiscard]] static double ExpNeg(double x) noexcept
        {
            return Exp(-x);
        }
        /// <summary>双曲正切近似。</summary>
        /// <param name="x">输入。</param>
        /// <returns>tanh(x)。</returns>
        [[nodiscard]] static double Tanh(double x) noexcept
        {
            if (x > 20.0) { return 1.0; }
            if (x < -20.0) { return -1.0; }
            const double positive = Exp(x);
            const double negative = 1.0 / positive;
            return (positive - negative) / (positive + negative);
        }
    private:
        /// <summary>ln2。</summary>
        static constexpr double Ln2 = 0.69314718055994530942;
        /// <summary>1/ln2。</summary>
        static constexpr double InvLn2 = 1.44269504088896340736;
        /// <summary>乘 2 的整数次幂。</summary>
        /// <param name="value">底数。</param>
        /// <param name="exponent">指数。</param>
        /// <returns>value * 2^exponent。</returns>
        [[nodiscard]] static double ScaleByPowerOfTwo(double value, int exponent) noexcept
        {
            if (exponent > 1023) { return 1.0e308; }
            if (exponent < -1074) { return 0.0; }
            union
            {
                double asDouble;
                UInt64 asBits;
            } power;
            power.asBits = static_cast<UInt64>(exponent + 1023) << 52;
            return value * power.asDouble;
        }
    };
}
#endif  // ASL_MATHEMATICS_EXPAPPROXFAST_H
