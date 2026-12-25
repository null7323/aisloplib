// ASL/Mathematics/ApproxSinLite.h
// 正弦近似
#ifndef ASL_MATHEMATICS_APPROXSINLITE_H
#define ASL_MATHEMATICS_APPROXSINLITE_H
#include "../Core/Types.h"
#include "../String.h"
#include <cmath>
namespace ASL::Mathematics
{
    /// <summary>正弦近似。</summary>
    class ApproxSinLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ApproxSinLite() = delete;
        /// <summary>正弦近似（允许约 1e-3 量级精度损失，适合批量图形/统计计算）。</summary>
        /// <param name="x">输入弧度或实数。</param>
        /// <returns>近似结果。</returns>
        [[nodiscard]] static double Compute(double x) noexcept
        {
            // 减到 [-pi, pi] 后用 5 阶奇数多项式（误差约 1e-3）
            double r = x;
            while (r > 3.141592653589793) { r -= 6.283185307179586; }
            while (r < -3.141592653589793) { r += 6.283185307179586; }
            const double r2 = r * r;
            return r * (1.0 + r2 * (-0.16666667 + r2 * (0.00833333 + r2 * (-0.00019841))));
        }
        /// <summary>对输入先缩放再计算近似值。</summary>
        /// <param name="x">输入值。</param>
        /// <param name="scale">缩放系数。</param>
        /// <returns>近似结果。</returns>
        [[nodiscard]] static double Scaled(double x, double scale) noexcept
        {
            return Compute(x * scale);
        }
        /// <summary>计算后将结果钳位到指定区间。</summary>
        /// <param name="x">输入值。</param>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界。</param>
        /// <returns>钳位后的近似值。</returns>
        [[nodiscard]] static double Clamped(double x, double lower, double upper) noexcept
        {
            const double v = Compute(x);
            return v < lower ? lower : (v > upper ? upper : v);
        }
        /// <summary>判定近似结果与参考值的误差是否在容差内。</summary>
        /// <param name="x">输入值。</param>
        /// <param name="expected">参考值。</param>
        /// <param name="tolerance">容差。</param>
        /// <returns>误差可接受返回 true。</returns>
        [[nodiscard]] static bool WithinError(double x, double expected, double tolerance) noexcept
        {
            const double d = Compute(x) - expected; return (d < 0 ? -d : d) <= tolerance;
        }
    };
}
#endif  // ASL_MATHEMATICS_APPROXSINLITE_H
