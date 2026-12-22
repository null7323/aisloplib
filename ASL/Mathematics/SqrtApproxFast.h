// ASL/Mathematics/SqrtApproxFast.h
// 位技巧 + 牛顿迭代的平方根
#ifndef ASL_MATHEMATICS_SQRTAPPROXFAST_H
#define ASL_MATHEMATICS_SQRTAPPROXFAST_H
#include "../Core/Types.h"
namespace ASL::Mathematics
{
    /// <summary>浮点平方根近似（位技巧初值 + 牛顿迭代）。</summary>
    /// <remarks>
    /// 用 0x5FE6EB50C7B537A9 这类魔数给出倒数平方根的初值，
    /// 两次牛顿迭代即可到近 1e-6 相对误差；适合图形/物理的快速路径。
    /// </remarks>
    class SqrtApproxFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SqrtApproxFast() = delete;
        /// <summary>快速倒数平方根。</summary>
        /// <param name="value">正数。</param>
        /// <param name="iterations">牛顿迭代次数（建议 1-3）。</param>
        /// <returns>1/sqrt(value)；非正数返回 0。</returns>
        [[nodiscard]] static double InverseSqrt(double value, int iterations = 2) noexcept
        {
            if (!(value > 0.0)) { return 0.0; }
            union
            {
                double asDouble;
                UInt64 asBits;
            } magic;
            magic.asDouble = value;
            magic.asBits = 0x5FE6EB50C7B537A9ull - (magic.asBits >> 1);
            double guess = magic.asDouble;
            if (iterations < 0) { iterations = 0; }
            for (int i = 0; i < iterations; ++i)
            {
                guess = guess * (1.5 - 0.5 * value * guess * guess);
            }
            return guess;
        }
        /// <summary>快速平方根。</summary>
        /// <param name="value">非负数。</param>
        /// <param name="iterations">牛顿迭代次数。</param>
        /// <returns>sqrt(value)；负数返回 0。</returns>
        [[nodiscard]] static double Sqrt(double value, int iterations = 2) noexcept
        {
            if (!(value > 0.0)) { return 0.0; }
            return value * InverseSqrt(value, iterations);
        }
        /// <summary>向量长度（3 维）。</summary>
        /// <param name="x">x 分量。</param>
        /// <param name="y">y 分量。</param>
        /// <param name="z">z 分量。</param>
        /// <returns>向量长度。</returns>
        [[nodiscard]] static double Length3(double x, double y, double z) noexcept
        {
            return Sqrt(x * x + y * y + z * z);
        }
        /// <summary>两点距离（2 维）。</summary>
        /// <param name="x0">起点 x。</param>
        /// <param name="y0">起点 y。</param>
        /// <param name="x1">终点 x。</param>
        /// <param name="y1">终点 y。</param>
        /// <returns>欧氏距离。</returns>
        [[nodiscard]] static double Distance2(double x0, double y0, double x1, double y1) noexcept
        {
            const double dx = x1 - x0;
            const double dy = y1 - y0;
            return Sqrt(dx * dx + dy * dy);
        }
    };
}
#endif  // ASL_MATHEMATICS_SQRTAPPROXFAST_H
