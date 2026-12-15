#pragma once

// ============================================================================
//  ASL/SignalProcessing/Filters.h
//  FIR 设计（加窗 sinc）、线性卷积、IIR 双二阶（RBJ Audio EQ Cookbook）
//  与非线性平滑（滑动均值 / 中值）
//
//  约定
//  --------------------------------------------------------------------------
//    * 归一化截止频率 = 实际频率 / 采样率，合法区间 (0, 0.5)；
//    * FIR 系数按对称窗加窗，群延迟恒为 (taps - 1) / 2；
//    * Biquad 系数已按 a0 归一化，差分方程为
//      y[n] = b0*x[n] + b1*x[n-1] + b2*x[n-2] - a1*y[n-1] - a2*y[n-2]；
//    * 双二阶用转置直接 II 型实现，数值稳定性优于朴素直接 I 型。
// ============================================================================

#include "Windows.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ASL::SignalProcessing
{
    /// <summary>卷积输出模式。</summary>
    enum class ConvolutionMode : UInt8
    {
        /// <summary>完整卷积，长度 n + m - 1。</summary>
        Full = 0,
        /// <summary>与输入等长的居中片段。</summary>
        Same = 1,
        /// <summary>无零填充的有效卷积，长度 n - m + 1。</summary>
        Valid = 2,
    };

    /// <summary>归一化后的二阶 IIR 系数。</summary>
    struct BiquadCoefficients final
    {
        /// <summary>前馈 b0。</summary>
        Float64 B0 = 0.0;
        /// <summary>前馈 b1。</summary>
        Float64 B1 = 0.0;
        /// <summary>前馈 b2。</summary>
        Float64 B2 = 0.0;
        /// <summary>反馈 a1（已按 a0 归一化）。</summary>
        Float64 A1 = 0.0;
        /// <summary>反馈 a2（已按 a0 归一化）。</summary>
        Float64 A2 = 0.0;
    };

    /// <summary>线性卷积与平滑。</summary>
    class Filters final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        Filters() = delete;

        /// <summary>离散卷积（输入 x 与核 h）。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="kernel">卷积核。</param>
        /// <param name="mode">输出裁剪模式。</param>
        /// <returns>卷积结果；数据为空或 Valid 长度不足时返回空列表。</returns>
        [[nodiscard]] static Collections::List<Float64> Convolve(
            const Collections::List<Float64>& input,
            const Collections::List<Float64>& kernel,
            ConvolutionMode mode = ConvolutionMode::Same)
        {
            Collections::List<Float64> result;
            const SizeType n = input.Count();
            const SizeType m = kernel.Count();
            if (n == 0 || m == 0)
            {
                return result;
            }
            if (mode == ConvolutionMode::Valid && n < m)
            {
                return result;
            }
            const SizeType full = n + m - 1;
            Collections::List<Float64> work;
            work.Resize(full, 0.0);
            for (SizeType i = 0; i < n; ++i)
            {
                const Float64 value = input[i];
                // 零输入跳过，既省时间也避免 NaN 被带进累加
                if (value == 0.0)
                {
                    continue;
                }
                for (SizeType k = 0; k < m; ++k)
                {
                    work[i + k] += value * kernel[k];
                }
            }
            if (mode == ConvolutionMode::Full)
            {
                return work;
            }
            if (mode == ConvolutionMode::Valid)
            {
                result.Resize(n - m + 1, 0.0);
                for (SizeType index = 0; index < result.Count(); ++index)
                {
                    result[index] = work[index + m - 1];
                }
                return result;
            }
            // Same：取中心 n 个点，偏移 (m - 1) / 2
            const SizeType offset = (m - 1) / 2;
            result.Resize(n, 0.0);
            for (SizeType index = 0; index < n; ++index)
            {
                result[index] = work[index + offset];
            }
            return result;
        }

        /// <summary>滑动均值平滑（边界按可用样本数平均）。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="radius">单侧半径，窗口长度 2*radius+1。</param>
        /// <returns>平滑后的序列。</returns>
        [[nodiscard]] static Collections::List<Float64> MovingAverage(
            const Collections::List<Float64>& input, SizeType radius)
        {
            Collections::List<Float64> result;
            const SizeType count = input.Count();
            result.Resize(count, 0.0);
            if (count == 0)
            {
                return result;
            }
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType left = index > radius ? index - radius : 0;
                const SizeType right = (index + radius < count) ? index + radius : count - 1;
                Float64 sum = 0.0;
                for (SizeType k = left; k <= right; ++k)
                {
                    sum += input[k];
                }
                result[index] = sum / static_cast<Float64>(right - left + 1);
            }
            return result;
        }

        /// <summary>中值滤波（边界复制）。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="radius">单侧半径。</param>
        /// <returns>滤波后的序列。</returns>
        [[nodiscard]] static Collections::List<Float64> MedianFilter(
            const Collections::List<Float64>& input, SizeType radius)
        {
            Collections::List<Float64> result;
            const SizeType count = input.Count();
            result.Resize(count, 0.0);
            std::vector<Float64> window;
            window.reserve(radius * 2 + 1);
            for (SizeType index = 0; index < count; ++index)
            {
                window.clear();
                for (SizeType k = 0; k <= radius * 2; ++k)
                {
                    const Int64 position = static_cast<Int64>(index) +
                                           static_cast<Int64>(k) - static_cast<Int64>(radius);
                    const SizeType clamped = position < 0
                                                 ? 0
                                                 : (position >= static_cast<Int64>(count)
                                                        ? count - 1
                                                        : static_cast<SizeType>(position));
                    window.push_back(input[clamped]);
                }
                std::nth_element(window.begin(), window.begin() + radius, window.end());
                result[index] = window[radius];
            }
            return result;
        }
    };

    /// <summary>FIR 滤波器设计（加窗 sinc）。</summary>
    class Fir final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        Fir() = delete;

        /// <summary>理想低通的加窗脉冲响应。</summary>
        /// <param name="taps">抽头数（奇数时群延迟为整数）。</param>
        /// <param name="normalizedCutoff">归一化截止频率，取值 (0, 0.5)。</param>
        /// <param name="window">窗类型。</param>
        /// <param name="parameter">Kaiser 的 beta 或 Gaussian 的 sigma 比例。</param>
        /// <returns>FIR 系数。</returns>
        [[nodiscard]] static Collections::List<Float64> DesignLowPass(
            SizeType taps, Float64 normalizedCutoff, WindowType window = WindowType::Hamming,
            Float64 parameter = 0.0)
        {
            return DesignedKernel(taps, normalizedCutoff, window, parameter);
        }

        /// <summary>高通 FIR（由全通减去低通得到）。</summary>
        /// <param name="taps">抽头数。</param>
        /// <param name="normalizedCutoff">归一化截止频率，取值 (0, 0.5)。</param>
        /// <param name="window">窗类型。</param>
        /// <param name="parameter">窗参数。</param>
        /// <returns>FIR 系数。</returns>
        [[nodiscard]] static Collections::List<Float64> DesignHighPass(
            SizeType taps, Float64 normalizedCutoff, WindowType window = WindowType::Hamming,
            Float64 parameter = 0.0)
        {
            return SpectralComplement(DesignLowPass(taps, normalizedCutoff, window, parameter));
        }

        /// <summary>带通 FIR（高截止低通减低截止低通）。</summary>
        /// <param name="taps">抽头数。</param>
        /// <param name="lowCutoff">低归一化截止频率。</param>
        /// <param name="highCutoff">高归一化截止频率。</param>
        /// <param name="window">窗类型。</param>
        /// <param name="parameter">窗参数。</param>
        /// <returns>FIR 系数。</returns>
        [[nodiscard]] static Collections::List<Float64> DesignBandPass(
            SizeType taps, Float64 lowCutoff, Float64 highCutoff,
            WindowType window = WindowType::Hamming, Float64 parameter = 0.0)
        {
            const Float64 low = std::fmin(std::fmax(lowCutoff, 0.0), 0.5);
            const Float64 high = std::fmin(std::fmax(highCutoff, 0.0), 0.5);
            const auto upper = DesignedKernel(taps, high, window, parameter);
            const auto lower = DesignedKernel(taps, low, window, parameter);
            Collections::List<Float64> result = upper;
            for (SizeType index = 0; index < result.Count(); ++index)
            {
                result[index] -= lower[index];
            }
            return result;
        }

        /// <summary>带阻 FIR（全通减去带通）。</summary>
        /// <param name="taps">抽头数。</param>
        /// <param name="lowCutoff">低归一化截止频率。</param>
        /// <param name="highCutoff">高归一化截止频率。</param>
        /// <param name="window">窗类型。</param>
        /// <param name="parameter">窗参数。</param>
        /// <returns>FIR 系数。</returns>
        [[nodiscard]] static Collections::List<Float64> DesignBandStop(
            SizeType taps, Float64 lowCutoff, Float64 highCutoff,
            WindowType window = WindowType::Hamming, Float64 parameter = 0.0)
        {
            return SpectralComplement(DesignBandPass(taps, lowCutoff, highCutoff, window, parameter));
        }

        /// <summary>用 FIR 系数滤波信号。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="taps">FIR 系数。</param>
        /// <param name="mode">输出裁剪模式。</param>
        /// <returns>滤波结果。</returns>
        [[nodiscard]] static Collections::List<Float64> Apply(
            const Collections::List<Float64>& input,
            const Collections::List<Float64>& taps,
            ConvolutionMode mode = ConvolutionMode::Same)
        {
            return Filters::Convolve(input, taps, mode);
        }

    private:
        /// <summary>加窗 sinc 核（内部）。</summary>
        /// <param name="taps">抽头数。</param>
        /// <param name="cutoff">归一化截止频率。</param>
        /// <param name="window">窗类型。</param>
        /// <param name="parameter">窗参数。</param>
        /// <returns>FIR 系数。</returns>
        [[nodiscard]] static Collections::List<Float64> DesignedKernel(
            SizeType taps, Float64 cutoff, WindowType window, Float64 parameter)
        {
            Collections::List<Float64> result;
            if (taps == 0)
            {
                return result;
            }
            const Float64 clamped = std::fmin(std::fmax(cutoff, 0.0), 0.5);
            const Collections::List<Float64> shape = Windows::Create(window, taps, parameter);
            const Float64 center = static_cast<Float64>(taps - 1) * 0.5;
            const Float64 pi = 3.141592653589793238462643383279;
            result.Resize(taps, 0.0);
            for (SizeType index = 0; index < taps; ++index)
            {
                const Float64 distance = static_cast<Float64>(index) - center;
                Float64 sinc = 1.0;
                if (std::fabs(distance) > 1e-12)
                {
                    const Float64 argument = 2.0 * pi * clamped * distance;
                    sinc = std::sin(argument) / argument;
                }
                result[index] = 2.0 * clamped * sinc * shape[index];
            }
            // 有限抽头 + 加窗会让系数和偏离 1 约千分之几；等比归一使直流增益
            // 精确为 1。互补（δ - 核）与线性相位对称在等比缩放下都保持不变。
            Float64 total = 0.0;
            for (SizeType index = 0; index < taps; ++index)
            {
                total += result[index];
            }
            if (std::fabs(total) > 1e-12)
            {
                for (SizeType index = 0; index < taps; ++index)
                {
                    result[index] /= total;
                }
            }
            return result;
        }

        /// <summary>频谱互补：delta 减去原核。</summary>
        /// <param name="kernel">原核。</param>
        /// <returns>互补核。</returns>
        [[nodiscard]] static Collections::List<Float64> SpectralComplement(
            const Collections::List<Float64>& kernel)
        {
            Collections::List<Float64> result = kernel;
            if (result.IsEmpty())
            {
                return result;
            }
            const SizeType center = (result.Count() - 1) / 2;
            for (SizeType index = 0; index < result.Count(); ++index)
            {
                result[index] = -result[index];
            }
            result[center] += 1.0;
            return result;
        }
    };

    /// <summary>RBJ 双二阶滤波器系数设计与应用。</summary>
    class Biquad final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        Biquad() = delete;

        /// <summary>二阶低通。</summary>
        /// <param name="frequency">截止频率（Hz）。</param>
        /// <param name="sampleRate">采样率（Hz）。</param>
        /// <param name="q">品质因数。</param>
        /// <returns>归一化系数。</returns>
        [[nodiscard]] static BiquadCoefficients LowPass(Float64 frequency, Float64 sampleRate,
                                                       Float64 q = 0.7071067811865476)
        {
            const Float64 w0 = Angular(frequency, sampleRate);
            const Float64 cosine = std::cos(w0);
            const Float64 alpha = std::sin(w0) / (2.0 * std::fmax(q, 1e-6));
            return Normalize((1.0 - cosine) * 0.5, 1.0 - cosine, (1.0 - cosine) * 0.5,
                             1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
        }

        /// <summary>二阶高通。</summary>
        /// <param name="frequency">截止频率（Hz）。</param>
        /// <param name="sampleRate">采样率（Hz）。</param>
        /// <param name="q">品质因数。</param>
        /// <returns>归一化系数。</returns>
        [[nodiscard]] static BiquadCoefficients HighPass(Float64 frequency, Float64 sampleRate,
                                                        Float64 q = 0.7071067811865476)
        {
            const Float64 w0 = Angular(frequency, sampleRate);
            const Float64 cosine = std::cos(w0);
            const Float64 alpha = std::sin(w0) / (2.0 * std::fmax(q, 1e-6));
            return Normalize((1.0 + cosine) * 0.5, -(1.0 + cosine), (1.0 + cosine) * 0.5,
                             1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
        }

        /// <summary>恒峰值增益带通。</summary>
        /// <param name="frequency">中心频率（Hz）。</param>
        /// <param name="sampleRate">采样率（Hz）。</param>
        /// <param name="q">品质因数。</param>
        /// <returns>归一化系数。</returns>
        [[nodiscard]] static BiquadCoefficients BandPass(Float64 frequency, Float64 sampleRate,
                                                        Float64 q = 1.0)
        {
            const Float64 w0 = Angular(frequency, sampleRate);
            const Float64 cosine = std::cos(w0);
            const Float64 alpha = std::sin(w0) / (2.0 * std::fmax(q, 1e-6));
            return Normalize(alpha, 0.0, -alpha, 1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
        }

        /// <summary>陷波（带阻）。</summary>
        /// <param name="frequency">中心频率（Hz）。</param>
        /// <param name="sampleRate">采样率（Hz）。</param>
        /// <param name="q">品质因数。</param>
        /// <returns>归一化系数。</returns>
        [[nodiscard]] static BiquadCoefficients Notch(Float64 frequency, Float64 sampleRate,
                                                     Float64 q = 1.0)
        {
            const Float64 w0 = Angular(frequency, sampleRate);
            const Float64 cosine = std::cos(w0);
            const Float64 alpha = std::sin(w0) / (2.0 * std::fmax(q, 1e-6));
            return Normalize(1.0, -2.0 * cosine, 1.0,
                             1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
        }

        /// <summary>峰值均衡（boost/cut）。</summary>
        /// <param name="frequency">中心频率（Hz）。</param>
        /// <param name="sampleRate">采样率（Hz）。</param>
        /// <param name="gainDb">增益（分贝）。</param>
        /// <param name="q">品质因数。</param>
        /// <returns>归一化系数。</returns>
        [[nodiscard]] static BiquadCoefficients Peaking(Float64 frequency, Float64 sampleRate,
                                                       Float64 gainDb, Float64 q = 1.0)
        {
            const Float64 w0 = Angular(frequency, sampleRate);
            const Float64 cosine = std::cos(w0);
            const Float64 alpha = std::sin(w0) / (2.0 * std::fmax(q, 1e-6));
            const Float64 amplitude = std::pow(10.0, gainDb / 40.0);
            return Normalize(1.0 + alpha * amplitude, -2.0 * cosine, 1.0 - alpha * amplitude,
                             1.0 + alpha / amplitude, -2.0 * cosine, 1.0 - alpha / amplitude);
        }

        /// <summary>应用双二阶滤波器（转置直接 II 型，零初始状态）。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="coefficients">归一化系数。</param>
        /// <returns>滤波结果。</returns>
        [[nodiscard]] static Collections::List<Float64> Apply(
            const Collections::List<Float64>& input,
            const BiquadCoefficients& coefficients)
        {
            Collections::List<Float64> result;
            result.Resize(input.Count(), 0.0);
            Float64 state1 = 0.0;
            Float64 state2 = 0.0;
            for (SizeType index = 0; index < input.Count(); ++index)
            {
                const Float64 x = input[index];
                const Float64 y = coefficients.B0 * x + state1;
                state1 = coefficients.B1 * x - coefficients.A1 * y + state2;
                state2 = coefficients.B2 * x - coefficients.A2 * y;
                result[index] = y;
            }
            return result;
        }

    private:
        /// <summary>归一化角频率（限制在 Nyquist 内）。</summary>
        /// <param name="frequency">频率（Hz）。</param>
        /// <param name="sampleRate">采样率（Hz）。</param>
        /// <returns>角频率。</returns>
        [[nodiscard]] static Float64 Angular(Float64 frequency, Float64 sampleRate) noexcept
        {
            const Float64 rate = sampleRate > 0.0 ? sampleRate : 1.0;
            const Float64 normalized = std::fmin(std::fmax(frequency / rate, 1e-9), 0.499999);
            return 6.283185307179586476925286766559 * normalized;
        }

        /// <summary>按 a0 归一化并整理成差分方程形式。</summary>
        /// <param name="b0">b0。</param>
        /// <param name="b1">b1。</param>
        /// <param name="b2">b2。</param>
        /// <param name="a0">a0。</param>
        /// <param name="a1">a1。</param>
        /// <param name="a2">a2。</param>
        /// <returns>归一化系数。</returns>
        [[nodiscard]] static BiquadCoefficients Normalize(Float64 b0, Float64 b1, Float64 b2,
                                                          Float64 a0, Float64 a1, Float64 a2) noexcept
        {
            BiquadCoefficients result;
            if (std::fabs(a0) < 1e-30)
            {
                result.B0 = 1.0;
                return result;
            }
            result.B0 = b0 / a0;
            result.B1 = b1 / a0;
            result.B2 = b2 / a0;
            result.A1 = a1 / a0;
            result.A2 = a2 / a0;
            return result;
        }
    };
}  // namespace ASL::SignalProcessing
