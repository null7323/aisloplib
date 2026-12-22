// ASL/Diagnostics/EwmaFast.h
// 指数加权移动平均
#ifndef ASL_DIAGNOSTICS_EWMAFAST_H
#define ASL_DIAGNOSTICS_EWMAFAST_H
#include "../Core/Types.h"
namespace ASL::Diagnostics
{
    /// <summary>指数加权移动平均（单状态更新，无分配）。</summary>
    /// <remarks>
    /// 更新式 y += alpha * (x - y) 在 alpha 较小时数值稳定，
    /// 且只需一次乘加；另给出由"半衰期样本数"换算 alpha 的辅助函数。
    /// </remarks>
    class EwmaFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EwmaFast() = delete;
        /// <summary>更新一次。</summary>
        /// <param name="state">当前平均值（就地更新）。</param>
        /// <param name="sample">新样本。</param>
        /// <param name="alpha">平滑系数 (0,1]。</param>
        /// <returns>更新后的平均值。</returns>
        static double Update(double& state, double sample, double alpha) noexcept
        {
            state += alpha * (sample - state);
            return state;
        }
        /// <summary>批量更新。</summary>
        /// <param name="state">当前平均值。</param>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本数。</param>
        /// <param name="alpha">平滑系数。</param>
        /// <returns>更新后的平均值。</returns>
        static double UpdateAll(double& state, const double* samples, SizeType count,
                                double alpha) noexcept
        {
            if (samples == nullptr) { return state; }
            for (SizeType i = 0; i < count; ++i) { Update(state, samples[i], alpha); }
            return state;
        }
        /// <summary>按等效窗口长度换算 alpha。</summary>
        /// <param name="span">等效窗口样本数。</param>
        /// <returns>alpha = 2/(span+1)；非法输入返回 1。</returns>
        [[nodiscard]] static double AlphaForSpan(double span) noexcept
        {
            if (!(span > 0.0)) { return 1.0; }
            return 2.0 / (span + 1.0);
        }
        /// <summary>预热：直接用前 n 个样本的算术平均作为初值。</summary>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本数。</param>
        /// <returns>初值；空数组返回 0。</returns>
        [[nodiscard]] static double Seed(const double* samples, SizeType count) noexcept
        {
            if (samples == nullptr || count == 0) { return 0.0; }
            double sum = 0.0;
            for (SizeType i = 0; i < count; ++i) { sum += samples[i]; }
            return sum / static_cast<double>(count);
        }
    };
}
#endif  // ASL_DIAGNOSTICS_EWMAFAST_H
