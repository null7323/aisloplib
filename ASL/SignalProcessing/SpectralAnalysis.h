#pragma once

// ============================================================================
//  ASL/SignalProcessing/SpectralAnalysis.h
//  功率谱密度估计：周期图 / Welch、频带功率积分、谱峰拾取与谱统计量
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//    Transforms.h 只给「幅度谱」（按正弦幅度归一化），Fourier.h 只给 |X[k]|²
//    与频率轴，两者都不含窗函数的归一化常数。想要「单位²/Hz」或「单位²/频点」
//    必须自己写 1/(fs·Σw²) 或 1/(Σw)²——写错不会抛异常，只会把整条曲线乘上
//    一个常数因子。本头把 scipy.signal.periodogram / welch 的约定固定下来，
//    并补齐频带积分、谱峰、质心 / 展宽 / 滚降 / 分贝换算这些谱统计量。
//
//  归一化约定（与 scipy.signal 逐位一致，探针已对拍）
//  --------------------------------------------------------------------------
//    * 单边谱：频点 k = 0..N/2；除 k = 0 以及 N 为偶数时的 k = N/2 之外，
//      功率都乘以 2，把负频率那一半补回来；
//    * PsdScaling::Density  → 乘 1/(fs·Σw[n]²)，单位是「单位²/Hz」；
//    * PsdScaling::Spectrum → 乘 1/(Σw[n])²，单位是「单位²/频点」；
//    * 窗函数一律用「周期窗」（DFT-even，分母取 N）。谱估计必须用周期窗，
//      因为相邻段的频点正交性依赖它；Windows.h 里的窗是对称窗（分母 N-1），
//      服务于 FIR 设计，混用会让 Hann 窗的相干增益差 1/N 量级。
//      本头的 PeriodicWindow 就是周期版本，供调用方复核归一化常数。
//    * Detrend 为 true 时每个分段先减去自身均值，再加窗（与 scipy 的
//      detrend='constant' 顺序一致：先去趋势、后加窗）。
//
//  失败语义
//  --------------------------------------------------------------------------
//    * 采样率非正或非有限、信号为空、信号短于一个分段、样本含 NaN/inf、
//      重叠非法、输出会因此失准 —— 一律返回 false 并把输出列表清空，
//      绝不留半成品、绝不返回静默乘错常数因子的结果；
//    * 所有下标访问都先做边界检查，任何输入都不会越界读取。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Mathematics/Fourier.h"
#include "Windows.h"

#include <cmath>

namespace ASL::SignalProcessing
{
    /// <summary>功率谱的缩放方式，语义与 scipy 的 <c>scaling</c> 参数完全一致。</summary>
    enum class PsdScaling : UInt8
    {
        /// <summary>功率谱密度，单位「单位²/Hz」，归一化因子 1/(fs·Σw²)。</summary>
        Density = 0,
        /// <summary>功率谱（每频点），单位「单位²/频点」，归一化因子 1/(Σw)²。</summary>
        Spectrum = 1,
    };

    /// <summary>单段周期图的选项。</summary>
    struct PeriodogramOptions final
    {
        /// <summary>窗类型，默认 Hann（scipy 的默认是矩形窗；矩形窗的谱泄漏最大，这里不取它）。</summary>
        WindowType Window = WindowType::Hann;
        /// <summary>缩放方式，默认功率谱密度（单位²/Hz）。</summary>
        PsdScaling Scaling = PsdScaling::Density;
        /// <summary>是否在加窗前减去分段均值（对应 scipy 的 detrend='constant'，默认开启）。</summary>
        bool Detrend = true;
        /// <summary>Kaiser 窗的 beta 或 Gaussian 窗的 sigma 比例，其他窗忽略此值。</summary>
        Float64 WindowParameter = 0.0;
    };

    /// <summary>Welch 平均周期图的选项（在周期图选项之上增加分段与重叠）。</summary>
    struct WelchOptions final
    {
        /// <summary>窗类型，默认 Hann。</summary>
        WindowType Window = WindowType::Hann;
        /// <summary>缩放方式，默认功率谱密度（单位²/Hz）。</summary>
        PsdScaling Scaling = PsdScaling::Density;
        /// <summary>是否在每个分段上加窗前减去该段均值，默认开启。</summary>
        bool Detrend = true;
        /// <summary>Kaiser 窗的 beta 或 Gaussian 窗的 sigma 比例，其他窗忽略此值。</summary>
        Float64 WindowParameter = 0.0;
        /// <summary>分段长度；为 0 时自动取 min(256, 信号长度)。必须不大于信号长度。</summary>
        SizeType SegmentLength = 0;
        /// <summary>相邻分段的重叠样本数；为负时取默认的 50%（即 <c>SegmentLength / 2</c>）。须小于分段长度。</summary>
        Int32 Overlap = -1;
    };

    /// <summary>一个谱峰。</summary>
    struct SpectralPeak final
    {
        /// <summary>峰值所在的频点下标（对应输入 freqs / psd 的索引）。</summary>
        SizeType BinIndex = 0;
        /// <summary>峰值频率（与输入 freqs 同单位，通常为 Hz）。</summary>
        Float64 Frequency = 0.0;
        /// <summary>峰值处的谱值（与输入 psd 同单位，不取对数）。</summary>
        Float64 Power = 0.0;
        /// <summary>峰值突出度，单位与 psd 相同（峰高减去两侧鞍部中较高者）。</summary>
        Float64 Prominence = 0.0;
    };

    /// <summary>
    /// 功率谱密度估计与谱统计量。全部是静态函数，无状态；
    /// 归一化常数按 scipy.signal 的 periodogram / welch 约定固定，调用方
    /// 不需要自己再乘任何因子。
    /// </summary>
    class SpectralAnalysis final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        SpectralAnalysis() = delete;

        /// <summary>Welch 在 SegmentLength 为 0 时采用的默认分段长度。</summary>
        static constexpr SizeType DefaultSegmentLength = 256;

        /// <summary>
        /// 生成长度为 length 的周期窗（DFT-even，分母取 length 而不是 length-1）。
        /// </summary>
        /// <param name="type">窗类型。</param>
        /// <param name="length">窗长度，0 返回空列表，1 返回 {1.0}。</param>
        /// <param name="parameter">Kaiser 的 beta 或 Gaussian 的 sigma 比例，其他窗忽略。</param>
        /// <returns>长度为 length 的窗系数；长度 0 时为空列表。</returns>
        /// <remarks>
        /// 与 <see cref="ASL::SignalProcessing::Windows::Create"/> 的区别只在分母：
        /// 周期窗满足 w[n] = w[n + length]，谱估计用它；对称窗满足端点相等，
        /// FIR 设计用它。Hann / Hamming / Blackman / Blackman-Harris 的系数与
        /// scipy 的 <c>get_window(..., fftbins=True)</c> 相同；Bartlett、FlatTop、
        /// Kaiser、Gaussian 沿用本库 Windows.h 的参数化方式，与 scipy 的同名窗
        /// 只差系数的细微约定（归一化仍按实际窗系数计算，因此不会失准）。
        /// </remarks>
        [[nodiscard]] static Collections::List<Float64> PeriodicWindow(WindowType type, SizeType length,
                                                                      Float64 parameter = 0.0)
        {
            Collections::List<Float64> shape;
            if (length == 0)
            {
                return shape;
            }
            shape.Resize(length, 1.0);
            if (length == 1)
            {
                return shape;
            }
            const Float64 period = static_cast<Float64>(length);
            const Float64 twoPi = 6.283185307179586476925286766559;
            const Float64 beta = parameter;
            const Float64 sigma = parameter > 0.0 ? parameter : 0.4;
            const Float64 i0Beta = Windows::BesselI0(beta);
            for (SizeType index = 0; index < length; ++index)
            {
                const Float64 n = static_cast<Float64>(index);
                const Float64 phase = twoPi * n / period;
                Float64 value = 1.0;
                switch (type)
                {
                case WindowType::Bartlett:
                    value = 1.0 - std::fabs((2.0 * n - period) / period);
                    break;
                case WindowType::Hann:
                    value = 0.5 - 0.5 * std::cos(phase);
                    break;
                case WindowType::Hamming:
                    value = 0.54 - 0.46 * std::cos(phase);
                    break;
                case WindowType::Blackman:
                    value = 0.42 - 0.5 * std::cos(phase) + 0.08 * std::cos(2.0 * phase);
                    break;
                case WindowType::BlackmanHarris:
                    value = 0.35875 - 0.48829 * std::cos(phase) +
                            0.14128 * std::cos(2.0 * phase) -
                            0.01168 * std::cos(3.0 * phase);
                    break;
                case WindowType::FlatTop:
                    value = (1.0 - 1.93 * std::cos(phase) + 1.29 * std::cos(2.0 * phase) -
                             0.388 * std::cos(3.0 * phase) + 0.028 * std::cos(4.0 * phase)) /
                            4.636;
                    break;
                case WindowType::Kaiser:
                {
                    const Float64 ratio = (2.0 * n - period) / period;
                    value = Windows::BesselI0(beta * std::sqrt(std::fmax(0.0, 1.0 - ratio * ratio))) /
                            i0Beta;
                    break;
                }
                case WindowType::Gaussian:
                {
                    const Float64 centered = (n - period * 0.5) / (sigma * period * 0.5);
                    value = std::exp(-0.5 * centered * centered);
                    break;
                }
                case WindowType::Rectangular:
                default:
                    value = 1.0;
                    break;
                }
                shape[index] = value;
            }
            return shape;
        }

        /// <summary>
        /// 单段周期图（整段信号一个分段），给出单边功率谱密度或功率谱。
        /// </summary>
        /// <param name="signal">时域信号，长度至少 1。</param>
        /// <param name="sampleRate">采样率（Hz），必须为正且有限。</param>
        /// <param name="options">窗、缩放方式与去趋势选项。</param>
        /// <param name="freqs">输出频率轴，长度 N/2+1，单位为 Hz。</param>
        /// <param name="psd">输出功率谱，长度与 <paramref name="freqs"/> 相同。</param>
        /// <returns>成功为 true；采样率非正/非有限、信号为空、样本含 NaN 或 inf、
        /// 窗能量为 0 时为 false，此时 <paramref name="freqs"/> 与 <paramref name="psd"/> 均为空。</returns>
        /// <remarks>
        /// 归一化与 scipy.signal.periodogram 的单分段路径等价：
        /// 先去趋势（可选）再加窗，做实数 FFT，|X[k]|² 乘缩放因子，
        /// 除直流与非偶数长度下的末点外，其余频点功率乘以 2。
        /// </remarks>
        [[nodiscard]] static bool Periodogram(const Collections::List<Float64>& signal, Float64 sampleRate,
                                             const PeriodogramOptions& options,
                                             Collections::List<Float64>& freqs, Collections::List<Float64>& psd)
        {
            freqs.Clear();
            psd.Clear();
            const SizeType length = signal.Count();
            if (length == 0 || !IsUsableSampleRate(sampleRate) || !AllFinite(signal))
            {
                return false;
            }
            const Collections::List<Float64> shape =
                PeriodicWindow(options.Window, length, options.WindowParameter);
            if (shape.Count() != length)
            {
                return false;
            }
            Float64 windowSum = 0.0;
            Float64 windowEnergy = 0.0;
            WindowMoments(shape, windowSum, windowEnergy);

            Collections::List<Float64> powers;
            if (!ComputePowers(signal, 0, length, shape, options.Detrend, powers))
            {
                return false;
            }
            if (!FinalizeSpectrum(length, sampleRate, windowSum, windowEnergy, options.Scaling, 1, powers,
                                  freqs, psd))
            {
                freqs.Clear();
                psd.Clear();
                return false;
            }
            return true;
        }

        /// <summary>
        /// Welch 平均周期图：分段 → 去趋势 → 加窗 → FFT → 缩放 → 逐点取平均。
        /// </summary>
        /// <param name="signal">时域信号，长度必须不小于一个分段。</param>
        /// <param name="sampleRate">采样率（Hz），必须为正且有限。</param>
        /// <param name="options">分段长度、重叠、窗与缩放方式。</param>
        /// <param name="freqs">输出频率轴，长度 SegmentLength/2+1，单位为 Hz。</param>
        /// <param name="psd">输出平均后的功率谱，长度与 <paramref name="freqs"/> 相同。</param>
        /// <returns>成功为 true；采样率非正/非有限、信号为空或短于一个分段、样本含 NaN 或 inf、
        /// 重叠为负以外的非法值或重叠不小于分段长度时为 false，输出列表为空。</returns>
        /// <remarks>
        /// 只使用完整分段（分段数 = 1 + (N - SegmentLength) / 步进），不会为凑整段而
        /// 在尾部补零——补零会让最后一段被零稀释、把平均值拉低。重叠为负时取 50%，
        /// 与 scipy.signal.welch 的 noverlap=None 一致。分段不等于 2 的幂时内部走
        /// Bluestein 变换，结果仍然正确。
        /// </remarks>
        [[nodiscard]] static bool Welch(const Collections::List<Float64>& signal, Float64 sampleRate,
                                       const WelchOptions& options, Collections::List<Float64>& freqs,
                                       Collections::List<Float64>& psd)
        {
            freqs.Clear();
            psd.Clear();
            const SizeType available = signal.Count();
            if (available == 0 || !IsUsableSampleRate(sampleRate) || !AllFinite(signal))
            {
                return false;
            }
            SizeType segmentLength = options.SegmentLength;
            if (segmentLength == 0)
            {
                segmentLength = (available < DefaultSegmentLength) ? available : DefaultSegmentLength;
            }
            if (segmentLength == 0 || segmentLength > available)
            {
                return false;
            }
            SizeType overlap = 0;
            if (options.Overlap < 0)
            {
                overlap = segmentLength / 2;
            }
            else
            {
                overlap = static_cast<SizeType>(options.Overlap);
            }
            if (overlap >= segmentLength)
            {
                return false;
            }
            const SizeType step = segmentLength - overlap;
            const SizeType segmentCount = 1 + (available - segmentLength) / step;
            if (segmentCount == 0)
            {
                return false;
            }

            const Collections::List<Float64> shape =
                PeriodicWindow(options.Window, segmentLength, options.WindowParameter);
            if (shape.Count() != segmentLength)
            {
                return false;
            }
            Float64 windowSum = 0.0;
            Float64 windowEnergy = 0.0;
            WindowMoments(shape, windowSum, windowEnergy);

            const SizeType bins = segmentLength / 2 + 1;
            Collections::List<Float64> accumulated;
            accumulated.Resize(bins, 0.0);
            Collections::List<Float64> powers;
            for (SizeType segment = 0; segment < segmentCount; ++segment)
            {
                if (!ComputePowers(signal, segment * step, segmentLength, shape, options.Detrend, powers))
                {
                    freqs.Clear();
                    psd.Clear();
                    return false;
                }
                for (SizeType bin = 0; bin < bins; ++bin)
                {
                    accumulated[bin] += powers[bin];
                }
            }
            if (!FinalizeSpectrum(segmentLength, sampleRate, windowSum, windowEnergy, options.Scaling,
                                  segmentCount, accumulated, freqs, psd))
            {
                freqs.Clear();
                psd.Clear();
                return false;
            }
            return true;
        }

        /// <summary>
        /// 在频率轴上对功率谱做梯形积分，得到 [lowHz, highHz] 内的总功率。
        /// </summary>
        /// <param name="freqs">单调递增的频率轴（Hz）。</param>
        /// <param name="psd">与 <paramref name="freqs"/> 等长的功率谱。</param>
        /// <param name="lowHz">积分下限（Hz）。</param>
        /// <param name="highHz">积分上限（Hz）。</param>
        /// <returns>频带功率；轴非法、长度不匹配、参数非有限或频带与轴不相交时返回 0。</returns>
        /// <remarks>
        /// <para>把 psd 视为频率的逐段线性函数，逐区间做梯形积分，因此部分覆盖的
        /// 频点按线性插值计入，而不是整点取舍；积分区间先被裁剪到频率轴范围，
        /// 无重叠时返回 0。</para>
        /// <para><paramref name="lowHz"/> 大于 <paramref name="highHz"/> 时按上下限
        /// 交换处理（不报错），方便直接传「先大后小」的区间。</para>
        /// </remarks>
        [[nodiscard]] static Float64 BandPower(const Collections::List<Float64>& freqs,
                                             const Collections::List<Float64>& psd, Float64 lowHz,
                                             Float64 highHz) noexcept
        {
            const SizeType count = freqs.Count();
            if (count < 2 || psd.Count() != count || !std::isfinite(lowHz) || !std::isfinite(highHz))
            {
                return 0.0;
            }
            Float64 lower = lowHz;
            Float64 upper = highHz;
            if (lower > upper)
            {
                const Float64 temporary = lower;
                lower = upper;
                upper = temporary;
            }
            if (!(upper > lower))
            {
                return 0.0;
            }
            const Float64 firstFrequency = freqs[0];
            const Float64 lastFrequency = freqs[count - 1];
            if (upper <= firstFrequency || lower >= lastFrequency)
            {
                return 0.0;
            }
            const Float64 clippedLow = (lower < firstFrequency) ? firstFrequency : lower;
            const Float64 clippedHigh = (upper > lastFrequency) ? lastFrequency : upper;
            if (!(clippedHigh > clippedLow))
            {
                return 0.0;
            }

            Float64 total = 0.0;
            for (SizeType index = 0; index + 1 < count; ++index)
            {
                const Float64 leftFrequency = freqs[index];
                const Float64 rightFrequency = freqs[index + 1];
                const Float64 span = rightFrequency - leftFrequency;
                if (!(span > 0.0))
                {
                    continue;
                }
                if (rightFrequency <= clippedLow || leftFrequency >= clippedHigh)
                {
                    continue;
                }
                const Float64 left = (leftFrequency < clippedLow) ? clippedLow : leftFrequency;
                const Float64 right = (rightFrequency > clippedHigh) ? clippedHigh : rightFrequency;
                if (!(right > left))
                {
                    continue;
                }
                const Float64 slope = (psd[index + 1] - psd[index]) / span;
                const Float64 valueLeft = psd[index] + slope * (left - leftFrequency);
                const Float64 valueRight = psd[index] + slope * (right - leftFrequency);
                total += 0.5 * (valueLeft + valueRight) * (right - left);
            }
            return total;
        }

        /// <summary>
        /// 拾取谱峰：局部极大值 + 突出度（prominence）过滤，按峰高降序输出。
        /// </summary>
        /// <param name="freqs">单调递增的频率轴（Hz）。</param>
        /// <param name="psd">与 <paramref name="freqs"/> 等长的功率谱。</param>
        /// <param name="minProminence">最小突出度（与 psd 同单位），小于它的峰被丢弃。</param>
        /// <param name="maxPeaks">最多返回的峰数；为 0 表示不限制。</param>
        /// <param name="peaks">输出峰列表，从高到低排列（峰高相同则低频在前）。</param>
        /// <returns>长度不匹配、频点少于 3 个、<paramref name="minProminence"/> 为 NaN 时返回 false
        /// （输出清空）；只是没找到峰时返回 true 且输出为空。</returns>
        /// <remarks>
        /// <para>与 <c>scipy.signal.find_peaks</c> 的判定完全一致，可以直接对拍：
        /// 端点（首尾频点）永远不算峰；一个局部极大点是「严格高于左邻」且
        /// 「严格高于右侧平台的下一项」；若极大值是一段连续相等的平台，
        /// 只报一个峰，下标取平台中点 <c>(平台首 + 平台尾) / 2</c>
        /// （整除，与 scipy 相同）。因此长度为 n 的序列至少需要 3 个频点。</para>
        /// <para>突出度用 <c>scipy.signal.peak_prominences</c> 的地形学定义：
        /// 从峰值分别向左右下坡，直到遇到严格高于峰值的样本或数组边界；
        /// 两侧各自记下沿途最低值（谷底），突出度 = 峰高 - max(左谷底, 右谷底)。
        /// 滚出数组边界时该侧取扫过的整段最小值，与 scipy 的边界处理相同。
        /// 复杂度 O(峰数 × 轴长)。</para>
        /// <para>输出按峰高降序（峰高相同则低频在前），<paramref name="maxPeaks"/>
        /// 只保留前若干个。</para>
        /// </remarks>
        [[nodiscard]] static bool FindPeaks(const Collections::List<Float64>& freqs,
                                          const Collections::List<Float64>& psd, Float64 minProminence,
                                          SizeType maxPeaks, Collections::List<SpectralPeak>& peaks)
        {
            peaks.Clear();
            const SizeType count = freqs.Count();
            if (count != psd.Count() || count < 3 || std::isnan(minProminence))
            {
                return false;
            }
            const Float64 threshold = (minProminence > 0.0) ? minProminence : 0.0;
            for (SizeType index = 1; index + 1 < count; ++index)
            {
                // 端点不参与；左邻必须严格更低，右邻取平台的右端之后那一项
                if (!(psd[index] > psd[index - 1]))
                {
                    continue;
                }
                SizeType plateauEnd = index;
                while (plateauEnd + 1 < count && psd[plateauEnd + 1] == psd[index])
                {
                    ++plateauEnd;
                }
                if (plateauEnd + 1 >= count)
                {
                    // 平台一直延伸到末频点，端点不算峰
                    continue;
                }
                if (!(psd[index] > psd[plateauEnd + 1]))
                {
                    continue;
                }
                // 平台中点（与 scipy 的整除语义一致）
                const SizeType reported = index + (plateauEnd - index) / 2;
                const Float64 height = psd[index];
                // 左侧：从平台左端往左扫到严格更高处或数组边界
                Float64 leftBase = height;
                for (SizeType probe = index; probe > 0; --probe)
                {
                    const Float64 value = psd[probe - 1];
                    if (value > height)
                    {
                        break;
                    }
                    if (value < leftBase)
                    {
                        leftBase = value;
                    }
                }
                // 右侧：从平台右端往右扫
                Float64 rightBase = height;
                for (SizeType probe = plateauEnd + 1; probe < count; ++probe)
                {
                    const Float64 value = psd[probe];
                    if (value > height)
                    {
                        break;
                    }
                    if (value < rightBase)
                    {
                        rightBase = value;
                    }
                }
                const Float64 base = (leftBase > rightBase) ? leftBase : rightBase;
                const Float64 prominence = height - base;
                if (!(prominence >= threshold))
                {
                    continue;
                }

                SpectralPeak peak;
                peak.BinIndex = reported;
                peak.Frequency = freqs[reported];
                peak.Power = height;
                peak.Prominence = prominence;
                peaks.PushBack(peak);
                index = plateauEnd;
            }
            peaks.Sort([](const SpectralPeak& left, const SpectralPeak& right)
                       {
                           if (left.Power != right.Power)
                           {
                               return left.Power > right.Power;
                           }
                           return left.Frequency < right.Frequency;
                       });
            if (maxPeaks != 0 && peaks.Count() > maxPeaks)
            {
                peaks.Resize(maxPeaks);
            }
            return true;
        }

        /// <summary>谱质心：功率加权的平均频率。</summary>
        /// <param name="freqs">单调递增的频率轴（Hz）。</param>
        /// <param name="psd">与 <paramref name="freqs"/> 等长的功率谱。</param>
        /// <returns><c>Σ f·P / Σ P</c>；长度不匹配或总功率不大于 0 时返回 0。</returns>
        /// <remarks>与 librosa.feature.spectral_centroid 的定义相同（线性频率、功率加权）。</remarks>
        [[nodiscard]] static Float64 SpectralCentroid(const Collections::List<Float64>& freqs,
                                                     const Collections::List<Float64>& psd) noexcept
        {
            const SizeType count = freqs.Count();
            if (count == 0 || psd.Count() != count)
            {
                return 0.0;
            }
            Float64 weighted = 0.0;
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 weight = psd[index];
                weighted += freqs[index] * weight;
                total += weight;
            }
            if (!(total > 0.0) || !std::isfinite(weighted))
            {
                return 0.0;
            }
            return weighted / total;
        }

        /// <summary>谱展宽：功率加权频率分布的标准差。</summary>
        /// <param name="freqs">单调递增的频率轴（Hz）。</param>
        /// <param name="psd">与 <paramref name="freqs"/> 等长的功率谱。</param>
        /// <returns><c>sqrt(Σ (f-c)²·P / Σ P)</c>，<c>c</c> 为谱质心；长度不匹配或
        /// 总功率不大于 0 时返回 0。</returns>
        /// <remarks>与 librosa.feature.spectral_bandwidth（p=2、不做范数归一化）的定义相同，单位为 Hz。</remarks>
        [[nodiscard]] static Float64 SpectralSpread(const Collections::List<Float64>& freqs,
                                                   const Collections::List<Float64>& psd) noexcept
        {
            const SizeType count = freqs.Count();
            if (count == 0 || psd.Count() != count)
            {
                return 0.0;
            }
            Float64 weighted = 0.0;
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 weight = psd[index];
                weighted += freqs[index] * weight;
                total += weight;
            }
            if (!(total > 0.0) || !std::isfinite(weighted))
            {
                return 0.0;
            }
            const Float64 centroid = weighted / total;
            Float64 variance = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 offset = freqs[index] - centroid;
                variance += offset * offset * psd[index];
            }
            variance /= total;
            return (variance > 0.0) ? std::sqrt(variance) : 0.0;
        }

        /// <summary>谱滚降：累积功率首次达到总量给定比例处的频率。</summary>
        /// <param name="freqs">单调递增的频率轴（Hz）。</param>
        /// <param name="psd">与 <paramref name="freqs"/> 等长的功率谱。</param>
        /// <param name="fraction">比例，取值 (0, 1]；越界值会被夹到该区间。</param>
        /// <returns>滚降频率（Hz）；长度不匹配或总功率不大于 0 时返回 0。</returns>
        /// <remarks>
        /// 累积功率按频点值直接累加（矩形法，与 librosa.feature.spectral_rolloff 一致），
        /// 不用梯形法；频率轴足够密时两者差异可忽略。若累积永远到不了目标（例如
        /// <paramref name="fraction"/> 被夹到 1 但存在浮点尾差），返回最后一个频点。
        /// </remarks>
        [[nodiscard]] static Float64 SpectralRolloff(const Collections::List<Float64>& freqs,
                                                    const Collections::List<Float64>& psd,
                                                    Float64 fraction) noexcept
        {
            const SizeType count = freqs.Count();
            if (count == 0 || psd.Count() != count || std::isnan(fraction))
            {
                return 0.0;
            }
            Float64 target = fraction;
            if (!(target > 0.0))
            {
                target = 0.0;
            }
            if (target > 1.0)
            {
                target = 1.0;
            }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += psd[index];
            }
            if (!(total > 0.0))
            {
                return 0.0;
            }
            const Float64 goal = target * total;
            Float64 running = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                running += psd[index];
                if (running >= goal)
                {
                    return freqs[index];
                }
            }
            return freqs[count - 1];
        }

        /// <summary>把功率谱换算成 10·log10 的分贝值。</summary>
        /// <param name="psd">功率谱（线性值，非负）。</param>
        /// <param name="floorDb">下限（dB）；非正值或非有限输入都夹到这个值，避免出现 -inf。</param>
        /// <returns>与输入等长的分贝序列。</returns>
        /// <remarks>功率量用 10·log10（不是幅度用的 20·log10）；输入为 0 时返回
        /// <paramref name="floorDb"/>，因此结果里不会出现无穷大。</remarks>
        [[nodiscard]] static Collections::List<Float64> ToDecibels(const Collections::List<Float64>& psd,
                                                                  Float64 floorDb = -200.0)
        {
            const SizeType count = psd.Count();
            Collections::List<Float64> result;
            result.Resize(count, floorDb);
            const Float64 floor = std::isfinite(floorDb) ? floorDb : -200.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = psd[index];
                if (!(value > 0.0) || !std::isfinite(value))
                {
                    result[index] = floor;
                    continue;
                }
                const Float64 decibels = 10.0 * std::log10(value);
                result[index] = (decibels < floor) ? floor : decibels;
            }
            return result;
        }

    private:
        /// <summary>采样率必须为正且有限，否则任何谱估计都没有意义。</summary>
        /// <param name="sampleRate">待检查的采样率。</param>
        /// <returns>可用时为 true。</returns>
        [[nodiscard]] static bool IsUsableSampleRate(Float64 sampleRate) noexcept
        {
            return std::isfinite(sampleRate) && sampleRate > 0.0;
        }

        /// <summary>样本全部有限（无 NaN / inf）时才允许进入变换。</summary>
        /// <param name="values">待检查的样本序列。</param>
        /// <returns>全部有限时为 true；空序列也返回 true，长度由调用方单独检查。</returns>
        [[nodiscard]] static bool AllFinite(const Collections::List<Float64>& values) noexcept
        {
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                if (!std::isfinite(values[index]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>求窗系数的和与平方和（相干增益与噪声带宽的分子）。</summary>
        /// <param name="shape">窗系数。</param>
        /// <param name="windowSum">输出：Σw[n]。</param>
        /// <param name="windowEnergy">输出：Σw[n]²。</param>
        static void WindowMoments(const Collections::List<Float64>& shape, Float64& windowSum,
                                  Float64& windowEnergy) noexcept
        {
            Float64 sum = 0.0;
            Float64 energy = 0.0;
            for (SizeType index = 0; index < shape.Count(); ++index)
            {
                const Float64 value = shape[index];
                sum += value;
                energy += value * value;
            }
            windowSum = sum;
            windowEnergy = energy;
        }

        /// <summary>
        /// 取一段信号：可选去趋势 → 加窗 → 实数 FFT，输出未缩放、未加倍的 |X[k]|²。
        /// </summary>
        /// <param name="signal">完整信号。</param>
        /// <param name="offset">分段起点下标。</param>
        /// <param name="length">分段长度，须不小于 1。</param>
        /// <param name="shape">长度不小于 <paramref name="length"/> 的窗系数。</param>
        /// <param name="detrend">为 true 时先减去该段均值。</param>
        /// <param name="powers">输出：长度 length/2+1 的 |X[k]|²。</param>
        /// <returns>区间越界或长度为 0 时为 false。</returns>
        [[nodiscard]] static bool ComputePowers(const Collections::List<Float64>& signal, SizeType offset,
                                                SizeType length, const Collections::List<Float64>& shape,
                                                bool detrend, Collections::List<Float64>& powers)
        {
            const SizeType available = signal.Count();
            if (length == 0 || offset > available || length > available - offset || shape.Count() < length)
            {
                return false;
            }
            const SizeType bins = length / 2 + 1;
            powers.Resize(bins, 0.0);
            Collections::List<Float64> buffer;
            buffer.Resize(length, 0.0);
            Float64 mean = 0.0;
            if (detrend)
            {
                Float64 sum = 0.0;
                for (SizeType index = 0; index < length; ++index)
                {
                    sum += signal[offset + index];
                }
                mean = sum / static_cast<Float64>(length);
            }
            for (SizeType index = 0; index < length; ++index)
            {
                buffer[index] = (signal[offset + index] - mean) * shape[index];
            }
            if (length == 1)
            {
                powers[0] = buffer[0] * buffer[0];
                return true;
            }
            const Collections::List<Mathematics::ComplexValue<Float64>> spectrum =
                Mathematics::Fourier::RealFft(buffer.Data(), length);
            const SizeType produced = (spectrum.Count() < bins) ? spectrum.Count() : bins;
            for (SizeType bin = 0; bin < produced; ++bin)
            {
                const Float64 real = spectrum[bin].Real;
                const Float64 imaginary = spectrum[bin].Imaginary;
                powers[bin] = real * real + imaginary * imaginary;
            }
            return true;
        }

        /// <summary>
        /// 把累计的 |X[k]|² 变成最终的单边谱：乘缩放因子、补上负频率那一半、生成频率轴。
        /// </summary>
        /// <param name="length">分段长度（决定频点数与是否加倍末点）。</param>
        /// <param name="sampleRate">采样率（Hz）。</param>
        /// <param name="windowSum">窗系数和 Σw。</param>
        /// <param name="windowEnergy">窗系数平方和 Σw²。</param>
        /// <param name="scaling">缩放方式。</param>
        /// <param name="segmentCount">参与平均的分段数，周期图为 1。</param>
        /// <param name="powers">累计功率，长度必须等于 length/2+1。</param>
        /// <param name="freqs">输出频率轴。</param>
        /// <param name="psd">输出谱值。</param>
        /// <returns>归一化因子可用时为 true；窗能量或窗和为 0 时返回 false。</returns>
        [[nodiscard]] static bool FinalizeSpectrum(SizeType length, Float64 sampleRate, Float64 windowSum,
                                                   Float64 windowEnergy, PsdScaling scaling,
                                                   SizeType segmentCount,
                                                   const Collections::List<Float64>& powers,
                                                   Collections::List<Float64>& freqs,
                                                   Collections::List<Float64>& psd)
        {
            const SizeType bins = length / 2 + 1;
            if (length == 0 || segmentCount == 0 || powers.Count() != bins || !IsUsableSampleRate(sampleRate))
            {
                return false;
            }
            Float64 scale = 0.0;
            if (scaling == PsdScaling::Density)
            {
                if (!(windowEnergy > 0.0))
                {
                    return false;
                }
                scale = 1.0 / (sampleRate * windowEnergy);
            }
            else
            {
                const Float64 coherent = std::fabs(windowSum);
                if (!(coherent > 0.0))
                {
                    return false;
                }
                scale = 1.0 / (windowSum * windowSum);
            }
            scale /= static_cast<Float64>(segmentCount);

            freqs.Resize(bins, 0.0);
            psd.Resize(bins, 0.0);
            const bool evenLength = (length % 2) == 0;
            const Float64 inverseLength = 1.0 / static_cast<Float64>(length);
            for (SizeType bin = 0; bin < bins; ++bin)
            {
                freqs[bin] = sampleRate * static_cast<Float64>(bin) * inverseLength;
                Float64 value = powers[bin] * scale;
                if (bin != 0 && (!evenLength || bin + 1 < bins))
                {
                    value *= 2.0;
                }
                psd[bin] = value;
            }
            return true;
        }
    };
}  // namespace ASL::SignalProcessing
