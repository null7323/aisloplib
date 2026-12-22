// ASL/Algorithms/GoertzelFast.h
// Goertzel 单频检测
#ifndef ASL_ALGORITHMS_GOERTZELFAST_H
#define ASL_ALGORITHMS_GOERTZELFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>用二阶递推求单个频点的能量。</summary>
    /// <remarks>
    /// 每个样本只需一次乘加，成本与点数线性相关，适合沿时间轴扫一条频带。
    /// 输入为 16 位定点样本，结果按原始整数幅度给出：满量程正弦的幅值约为
    /// 峰值幅度乘以点数的一半，归一化版本再除以这个上限。
    /// </remarks>
    class GoertzelFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GoertzelFast() = delete;
        /// <summary>求目标频点的幅值。</summary>
        /// <param name="samples">16 位定点样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="frequency">目标频率，单位与采样率一致。</param>
        /// <param name="sampleRate">采样率，须为正。</param>
        /// <returns>该频点的模；无效输入返回 0。</returns>
        [[nodiscard]] static Float64 Magnitude(const Int16* samples, SizeType count,
                                               Float64 frequency, Float64 sampleRate) noexcept
        {
            const Float64 power = Power(samples, count, frequency, sampleRate);
            return power > 0.0 ? std::sqrt(power) : 0.0;
        }
        /// <summary>求目标频点的功率（模的平方）。</summary>
        /// <param name="samples">16 位定点样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="frequency">目标频率，单位与采样率一致。</param>
        /// <param name="sampleRate">采样率，须为正。</param>
        /// <returns>该频点的功率；无效输入返回 0。</returns>
        [[nodiscard]] static Float64 Power(const Int16* samples, SizeType count,
                                           Float64 frequency, Float64 sampleRate) noexcept
        {
            if (samples == nullptr || count == 0 || !(sampleRate > 0.0)) { return 0.0; }
            const Float64 omega = 6.283185307179586 * frequency / sampleRate;
            const Float64 coefficient = 2.0 * std::cos(omega);
            Float64 previous = 0.0;
            Float64 previousPrevious = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 current = static_cast<Float64>(samples[index]) +
                                        coefficient * previous - previousPrevious;
                previousPrevious = previous;
                previous = current;
            }
            const Float64 power = previous * previous + previousPrevious * previousPrevious -
                                  coefficient * previous * previousPrevious;
            return power > 0.0 ? power : 0.0;
        }
        /// <summary>满量程归一化幅值。</summary>
        /// <param name="samples">16 位定点样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="frequency">目标频率，单位与采样率一致。</param>
        /// <param name="sampleRate">采样率，须为正。</param>
        /// <returns>归一化幅值，满量程正弦约为 1。</returns>
        [[nodiscard]] static Float64 Normalized(const Int16* samples, SizeType count,
                                                Float64 frequency,
                                                Float64 sampleRate) noexcept
        {
            if (count == 0) { return 0.0; }
            const Float64 magnitude = Magnitude(samples, count, frequency, sampleRate);
            return 2.0 * magnitude / (static_cast<Float64>(count) * 32768.0);
        }
    };
}
#endif  // ASL_ALGORITHMS_GOERTZELFAST_H
