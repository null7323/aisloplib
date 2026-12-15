#pragma once

// ============================================================================
//  ASL/SignalProcessing/CepstralAnalysis.h
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里有 FFT / STFT / DCT（Transforms.h），也有窗函数与滤波器（Windows.h、
//  Filters.h），但没有倒谱这一族 —— 而它是两个常见任务的唯一实用手段：
//
//  * 语音的**基频与声道分离**：浊音的频谱是「激励的谐波梳」乘以「声道的包络」，
//    取对数后两者变成相加，再做一次逆变换就把它们分到倒频域的两端：低倒频是包络，
//    高倒频是基频。这就是实倒谱（real cepstrum）。
//  * 语音识别的前端：Mel 滤波器组 + 对数 + DCT 得到 MFCC，它比裸频谱更抗信道差异。
//
//  这两件在已有头文件里都没有，且无法由它们「顺手拼出来」——
//  倒谱的定义是「对幅度谱再变换一次」，中间的对数与折叠必须显式写。
//
//  复用分析
//  --------------------------------------------------------------------------
//  * Transforms::Dct / Idct：MFCC 的最后一层与倒谱的 DCT 变体。
//  * Transforms::Stft：分帧加窗后的短时谱，本文件不重复实现分帧。
//  * 窗函数不重复实现：调用方自己传入已加窗的帧。
//
//  约定
//  --------------------------------------------------------------------------
//  * 输入都是实数序列。实倒谱 = IFFT(log|FFT(x)|) 的实部，本实现直接按定义做。
//  * 只使用幅度谱（不用相位）：倒谱之所以能分离激励与声道，正因为
//    相位在取对数前已被丢弃，这一点在文档里写明，避免被误用于相位敏感场景。
//  * 频率单位统一为 rad/sample；Mel 刻度按 HTK 惯例（mel = 2595·log10(1+f/700)）。
//
//  明确不支持
//  --------------------------------------------------------------------------
//  * 复倒谱（complex cepstrum）：需要相位展开，数值上远比实倒谱脆弱。
//  * 相位敏感的重建：本模块能重建幅度，不保证相位（实倒谱本身就没有相位信息）。
//  * 自适应 Mel 滤波器组学习：滤波器组按固定规则生成，不做训练。
//  * 增量/流式处理：每次调用独立计算，无跨帧状态。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Mathematics/Matrix.h"
#include "Transforms.h"

#include <cmath>

namespace ASL
{
namespace SignalProcessing
{
    /// <summary>Mel 滤波器的构造选项。</summary>
    struct MelOptions
    {
        /// <summary>采样率，仅用于把 Mel 刻度换算成赫兹；单位赫兹。</summary>
        Float64 SampleRate = 16000.0;

        /// <summary>FFT 点数（滤波器组的频率分辨率）。</summary>
        Int32 FftSize = 512;

        /// <summary>Mel 滤波器个数，通常 20~40。</summary>
        Int32 FilterCount = 26;

        /// <summary>最低截止频率（赫兹）。</summary>
        Float64 MinimumFrequency = 0.0;

        /// <summary>最高截止频率（赫兹）；≤0 表示取采样率的一半。</summary>
        Float64 MaximumFrequency = 0.0;
    };

    /// <summary>倒谱分析与 Mel 频率倒谱系数的结果。</summary>
    struct CepstralResult
    {
        /// <summary>倒谱系数（或 MFCC 分量）。</summary>
        Collections::List<Float64> Coefficients;

        /// <summary>倒谱上的显著峰位置（样点索引）；Reconstruct 之外的诊断用。</summary>
        Collections::List<SizeType> Peaks;

        /// <summary>是否计算成功。</summary>
        bool Success = false;

        /// <summary>失败原因；成功时为空串。</summary>
        String Error;
    };

    /// <summary>
    /// 实倒谱、Mel 滤波器组与 MFCC。
    /// </summary>
    /// <remarks>
    /// 纯静态门面，无状态。所有频率参数单位为赫兹或 rad/sample，逐处注明。
    /// </remarks>
    class CepstralAnalysis final
    {
    public:
        /// <summary>把赫兹换算成 Mel（HTK 公式）。</summary>
        /// <param name="hertz">频率，赫兹。</param>
        /// <returns>Mel 刻度值。</returns>
        [[nodiscard]] static Float64 HertzToMel(Float64 hertz)
        {
            const Float64 shifted = hertz / 700.0;
            return 2595.0 * std::log10(1.0 + (shifted > 0.0 ? shifted : 0.0));
        }

        /// <summary>把 Mel 换算回赫兹（HTK 公式的逆）。</summary>
        /// <param name="mel">Mel 刻度值。</param>
        /// <returns>频率，赫兹。</returns>
        [[nodiscard]] static Float64 MelToHertz(Float64 mel)
        {
            return 700.0 * (std::pow(10.0, mel / 2595.0) - 1.0);
        }

        /// <summary>实倒谱：对 log|FFT(x)| 再做逆变换。</summary>
        /// <param name="frame">一帧已加窗的实信号。</param>
        /// <returns>倒谱系数（长度等于输入长度）；失败时 Success=false。</returns>
        /// <remarks>
        /// 实现按 DCT 形式（与逆 FFT 的实部等价），避免引入复数容器。
        /// 系数的物理含义：c[0] 是平均对数能量，c[k] 对应「每 k 个样点一个周期」的
        /// 谱包络起伏。基频的倒频位置约等于采样率/基频（以样点为单位）。
        ///
        /// 输入全零或长度为 0 时返回失败：log(0) 无处可去，静默返回 -inf 会让
        /// 上层拿到看起来合法的数值。
        /// </remarks>
        [[nodiscard]] static CepstralResult RealCepstrum(const Collections::List<Float64>& frame)
        {
            CepstralResult result;
            const SizeType count = frame.Count();
            if (count < 4)
            {
                result.Error = String("RealCepstrum: frame must have at least 4 samples.");
                return result;
            }

            Float64 energy = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                energy += frame[index] * frame[index];
            }
            if (!(energy > 0.0))
            {
                result.Error = String("RealCepstrum: frame is all zeros; log spectrum is undefined.");
                return result;
            }

            // 幅度谱：直接按定义算 |X[k]|，k = 0..count-1。
            // 代价 O(n²)，与 Transforms::Dft 同量级；本模块的定位是「小帧的精确实现」。
            Collections::List<Float64> logMagnitude;
            logMagnitude.Resize(count, 0.0);
            const Float64 twoPi = 6.283185307179586476925286766559;
            for (SizeType k = 0; k < count; ++k)
            {
                Float64 real = 0.0;
                Float64 imag = 0.0;
                for (SizeType n = 0; n < count; ++n)
                {
                    const Float64 angle = -twoPi * static_cast<Float64>(k * n)
                        / static_cast<Float64>(count);
                    real += frame[n] * std::cos(angle);
                    imag += frame[n] * std::sin(angle);
                }
                const Float64 magnitude = std::sqrt(real * real + imag * imag);
                // 幅度下限：谱零点处的 log 必须有界，取相对能量的小量。
                const Float64 floor = 1e-12 * std::sqrt(energy);
                logMagnitude[k] = std::log(magnitude > floor ? magnitude : floor);
            }

            // 倒谱 = 逆 DFT 的实部。因为 logMagnitude 是实偶序列，
            // 逆变换的虚部为 0，实部就是余弦变换。
            result.Coefficients.Resize(count, 0.0);
            for (SizeType q = 0; q < count; ++q)
            {
                Float64 sum = 0.0;
                for (SizeType k = 0; k < count; ++k)
                {
                    sum += logMagnitude[k]
                        * std::cos(twoPi * static_cast<Float64>(q * k) / static_cast<Float64>(count));
                }
                result.Coefficients[q] = sum / static_cast<Float64>(count);
            }

            result.Success = true;
            return result;
        }

        /// <summary>构造 Mel 三角滤波器组。</summary>
        /// <param name="options">采样率、FFT 点数与滤波器个数。</param>
        /// <returns>FilterCount×(FftSize/2+1) 的矩阵，第 i 行是第 i 个滤波器的权重。</returns>
        /// <remarks>
        /// 三角滤波器的中心频率在 Mel 刻度上等间隔，覆盖
        /// [MinimumFrequency, MaximumFrequency]。每行权重和为 1（在连续理想情况下；
        /// 离散化后允许 &lt; 1，因为窄滤波器可能只覆盖一个频点）。
        /// 列数取 FftSize/2+1，与单边幅度谱对齐。
        /// </remarks>
        [[nodiscard]] static Mathematics::Matrix<Float64> MelFilterBank(const MelOptions& options)
        {
            Mathematics::Matrix<Float64> bank;
            Int32 filterCount = options.FilterCount;
            Int32 fftSize = options.FftSize;
            if (filterCount < 1) { filterCount = 1; }
            if (fftSize < 4) { fftSize = 4; }
            if (fftSize % 2 != 0) { ++fftSize; }

            const Float64 sampleRate = options.SampleRate > 0.0 ? options.SampleRate : 16000.0;
            const Float64 nyquist = sampleRate / 2.0;
            Float64 high = options.MaximumFrequency > 0.0 ? options.MaximumFrequency : nyquist;
            if (high > nyquist) { high = nyquist; }
            Float64 low = options.MinimumFrequency > 0.0 ? options.MinimumFrequency : 0.0;
            if (low >= high) { low = 0.0; high = nyquist; }

            const SizeType bins = static_cast<SizeType>(fftSize / 2 + 1);
            bank = Mathematics::Matrix<Float64>(static_cast<SizeType>(filterCount), bins);

            // 在 Mel 刻度上等分，转回赫兹得到 filterCount+2 个边界。
            const Float64 melLow = HertzToMel(low);
            const Float64 melHigh = HertzToMel(high);
            Collections::List<Float64> edges;
            edges.Resize(static_cast<SizeType>(filterCount + 2), 0.0);
            for (Int32 index = 0; index < filterCount + 2; ++index)
            {
                const Float64 ratio = static_cast<Float64>(index) / static_cast<Float64>(filterCount + 1);
                edges[static_cast<SizeType>(index)] = MelToHertz(melLow + (melHigh - melLow) * ratio);
            }

            const Float64 binWidth = sampleRate / static_cast<Float64>(fftSize);
            for (Int32 filter = 0; filter < filterCount; ++filter)
            {
                const Float64 left = edges[static_cast<SizeType>(filter)];
                const Float64 center = edges[static_cast<SizeType>(filter + 1)];
                const Float64 right = edges[static_cast<SizeType>(filter + 2)];
                for (SizeType bin = 0; bin < bins; ++bin)
                {
                    const Float64 frequency = binWidth * static_cast<Float64>(bin);
                    Float64 weight = 0.0;
                    if (frequency > left && frequency < center && center > left)
                    {
                        weight = (frequency - left) / (center - left);
                    }
                    else if (frequency >= center && frequency < right && right > center)
                    {
                        weight = (right - frequency) / (right - center);
                    }
                    bank.At(static_cast<SizeType>(filter), bin) = weight;
                }
            }
            return bank;
        }

        /// <summary>计算 MFCC：Mel 滤波 → 对数 → DCT。</summary>
        /// <param name="frame">一帧已加窗的实信号。</param>
        /// <param name="options">Mel 滤波器组设置。</param>
        /// <param name="coefficientCount">保留的倒谱系数个数（含 c0）；≤0 表示全部保留。</param>
        /// <returns>MFCC 系数；失败时 Success=false。</returns>
        /// <remarks>
        /// 步骤严格按 HTK 惯例：
        /// 1. 单边幅度谱 |X[k]|，k = 0..FftSize/2；
        /// 2. 用 Mel 滤波器组加权求和（不是求平均：三角滤波器已归一到峰值 1）；
        /// 3. 取自然对数（HTK 用 log，不是 log10）；
        /// 4. DCT-II（正交归一化），取前 coefficientCount 个系数。
        ///
        /// 与 numpy/scipy 的对照实验在 tests 里，逐位比对 log 滤波能量与 DCT 输出。
        /// </remarks>
        [[nodiscard]] static CepstralResult MelFrequencyCepstrum(
            const Collections::List<Float64>& frame, const MelOptions& options,
            Int32 coefficientCount = 13)
        {
            CepstralResult result;
            const SizeType count = frame.Count();
            if (count < 4)
            {
                result.Error = String("MelFrequencyCepstrum: frame must have at least 4 samples.");
                return result;
            }

            const Mathematics::Matrix<Float64> bank = MelFilterBank(options);
            if (bank.RowCount() == 0)
            {
                result.Error = String("MelFrequencyCepstrum: mel filter bank is empty.");
                return result;
            }
            const SizeType bins = bank.ColumnCount();
            const SizeType fftSize = (bins - 1) * 2;

            // 幅度谱按 FFT 长度计算；帧长度可以小于 FFT 长度（其余补零）。
            Float64 energy = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                energy += frame[index] * frame[index];
            }
            if (!(energy > 0.0))
            {
                result.Error = String("MelFrequencyCepstrum: frame is all zeros.");
                return result;
            }

            Collections::List<Float64> logEnergies;
            logEnergies.Resize(bank.RowCount(), 0.0);
            const Float64 twoPi = 6.283185307179586476925286766559;
            const Float64 floor = 1e-12 * std::sqrt(energy);
            for (SizeType filter = 0; filter < bank.RowCount(); ++filter)
            {
                Float64 accumulated = 0.0;
                for (SizeType bin = 0; bin < bins; ++bin)
                {
                    const Float64 weight = bank.At(filter, bin);
                    if (!(weight > 0.0)) { continue; }
                    Float64 real = 0.0;
                    Float64 imag = 0.0;
                    for (SizeType n = 0; n < count; ++n)
                    {
                        const Float64 angle = -twoPi * static_cast<Float64>(bin * n)
                            / static_cast<Float64>(fftSize);
                        real += frame[n] * std::cos(angle);
                        imag += frame[n] * std::sin(angle);
                    }
                    accumulated += weight * std::sqrt(real * real + imag * imag);
                }
                logEnergies[filter] = std::log(accumulated > floor ? accumulated : floor);
            }

            // DCT 用 Transforms 里已有的实现，避免两处 DCT 定义漂移。
            const Collections::List<Float64> dct = Transforms::Dct(logEnergies);
            SizeType keep = dct.Count();
            if (coefficientCount > 0 && static_cast<SizeType>(coefficientCount) < keep)
            {
                keep = static_cast<SizeType>(coefficientCount);
            }
            result.Coefficients.Resize(keep, 0.0);
            for (SizeType index = 0; index < keep; ++index)
            {
                result.Coefficients[index] = dct[index];
            }
            result.Success = true;
            return result;
        }

        /// <summary>在倒谱上找显著峰（用于基频估计）。</summary>
        /// <param name="cepstrum">RealCepstrum 的输出。</param>
        /// <param name="minimumQuefrency">最小倒频（样点），通常取 2~3。</param>
        /// <param name="maximumQuefrency">最大倒频（样点）；0 表示取长度的一半。</param>
        /// <param name="peakCount">最多返回几个峰。</param>
        /// <returns>峰位置（倒频，单位样点），按幅度降序；失败时 Success=false。</returns>
        /// <remarks>
        /// 基频的倒频 = 采样率 / 基频（以样点计）。例如 16 kHz 采样、100 Hz 基频
        /// 对应倒频 160。峰的位置就是候选周期，调用方拿它取倒数即得基频。
        /// </remarks>
        [[nodiscard]] static CepstralResult FindPitchPeaks(const Collections::List<Float64>& cepstrum,
                                                           Int32 minimumQuefrency,
                                                           Int32 maximumQuefrency,
                                                           Int32 peakCount = 3)
        {
            CepstralResult result;
            const SizeType count = cepstrum.Count();
            if (count < 8)
            {
                result.Error = String("FindPitchPeaks: cepstrum is too short.");
                return result;
            }
            Int32 low = minimumQuefrency > 0 ? minimumQuefrency : 1;
            Int32 high = maximumQuefrency > 0 ? maximumQuefrency : static_cast<Int32>(count / 2);
            if (high >= static_cast<Int32>(count) - 1) { high = static_cast<Int32>(count) - 2; }
            if (low >= high)
            {
                result.Error = String("FindPitchPeaks: empty quefrency search range.");
                return result;
            }

            // 收集局部极大，按值降序取前 peakCount 个。
            Collections::List<Float64> values;
            Collections::List<SizeType> positions;
            for (Int32 index = low; index <= high; ++index)
            {
                const SizeType current = static_cast<SizeType>(index);
                const Float64 value = cepstrum[current];
                if (value > cepstrum[current - 1] && value >= cepstrum[current + 1])
                {
                    values.Add(value);
                    positions.Add(current);
                }
            }
            // 插入排序（峰数很少）。
            for (SizeType index = 1; index < values.Count(); ++index)
            {
                const Float64 keyValue = values[index];
                const SizeType keyPosition = positions[index];
                SizeType position = index;
                while (position > 0 && values[position - 1] < keyValue)
                {
                    values[position] = values[position - 1];
                    positions[position] = positions[position - 1];
                    --position;
                }
                values[position] = keyValue;
                positions[position] = keyPosition;
            }

            const SizeType keep = (peakCount > 0 && static_cast<SizeType>(peakCount) < positions.Count())
                ? static_cast<SizeType>(peakCount)
                : positions.Count();
            for (SizeType index = 0; index < keep; ++index)
            {
                result.Peaks.Add(positions[index]);
            }
            result.Success = true;
            return result;
        }
    };
}
}
