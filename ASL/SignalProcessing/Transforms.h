#pragma once

// ============================================================================
//  ASL/SignalProcessing/Transforms.h
//  频谱与小波变换：Goertzel 单频检测、正交 DCT-II/III、幅度谱、STFT、
//  正交 Haar 离散小波（单层 / 多层 / 逆变换）
//
//  约定
//  --------------------------------------------------------------------------
//    * DCT 与 Haar 都采用正交归一化，满足 Parseval 能量守恒，便于用性质探针
//      验证实现而不是逐点硬编码；
//    * 幅度谱按单边正弦幅度归一化（直流除外），因此幅值为 1 的纯正弦
//      在对应频点读数约为 1；
//    * Haar 的奇数长度用「末样本配对 0」处理，能量仍守恒，逆变换按
//      originalCount 裁剪即可还原。
// ============================================================================

#include "Windows.h"

#include <cmath>

namespace ASL::SignalProcessing
{
    /// <summary>短时傅里叶变换结果（扁平存储的幅度矩阵）。</summary>
    struct StftResult final
    {
        /// <summary>帧数。</summary>
        SizeType FrameCount = 0;
        /// <summary>每帧频点数（frameSize / 2 + 1）。</summary>
        SizeType BinCount = 0;
        /// <summary>按行优先存放的幅度，长度 FrameCount * BinCount。</summary>
        Collections::List<Float64> Magnitudes;
    };

    /// <summary>频谱与小波变换。</summary>
    class Transforms final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        Transforms() = delete;

        /// <summary>Goertzel 算法：测单一频率的正弦幅度。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="sampleRate">采样率（Hz）。</param>
        /// <param name="frequency">目标频率（Hz）。</param>
        /// <returns>归一化幅度；输入为空时返回 0。</returns>
        [[nodiscard]] static Float64 Goertzel(const Collections::List<Float64>& input,
                                              Float64 sampleRate, Float64 frequency)
        {
            const SizeType count = input.Count();
            if (count == 0 || sampleRate <= 0.0)
            {
                return 0.0;
            }
            const Float64 normalized = std::fmin(std::fmax(frequency / sampleRate, 0.0), 0.5);
            const Float64 omega = 6.283185307179586476925286766559 * normalized;
            const Float64 coefficient = 2.0 * std::cos(omega);
            Float64 previous = 0.0;
            Float64 previousPrevious = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 current = input[index] + coefficient * previous - previousPrevious;
                previousPrevious = previous;
                previous = current;
            }
            const Float64 power = previous * previous + previousPrevious * previousPrevious -
                                  coefficient * previous * previousPrevious;
            // 与 AmplitudeSpectrum 同理：DC 与 Nyquist 是自镜像边，不得乘 2。
            // normalized 已被 clamp 到 [0, 0.5]，等于 0 或 0.5 就是这两条边。
            const bool selfMirrored = normalized == 0.0 || normalized == 0.5;
            return (selfMirrored ? 1.0 : 2.0) *
                   std::sqrt(std::fmax(power, 0.0)) / static_cast<Float64>(count);
        }

        /// <summary>正交 DCT-II。</summary>
        /// <param name="input">时域信号。</param>
        /// <returns>频域系数（长度与输入相同）。</returns>
        [[nodiscard]] static Collections::List<Float64> Dct(const Collections::List<Float64>& input)
        {
            const SizeType count = input.Count();
            Collections::List<Float64> result;
            result.Resize(count, 0.0);
            if (count == 0)
            {
                return result;
            }
            const Float64 pi = 3.141592653589793238462643383279;
            const Float64 dcScale = 1.0 / std::sqrt(static_cast<Float64>(count));
            const Float64 acScale = std::sqrt(2.0 / static_cast<Float64>(count));
            for (SizeType k = 0; k < count; ++k)
            {
                Float64 sum = 0.0;
                for (SizeType n = 0; n < count; ++n)
                {
                    sum += input[n] * std::cos(pi * (static_cast<Float64>(n) + 0.5) *
                                               static_cast<Float64>(k) /
                                               static_cast<Float64>(count));
                }
                result[k] = sum * (k == 0 ? dcScale : acScale);
            }
            return result;
        }

        /// <summary>正交 DCT-III（DCT-II 的逆）。</summary>
        /// <param name="spectrum">频域系数。</param>
        /// <returns>时域信号。</returns>
        [[nodiscard]] static Collections::List<Float64> Idct(
            const Collections::List<Float64>& spectrum)
        {
            const SizeType count = spectrum.Count();
            Collections::List<Float64> result;
            result.Resize(count, 0.0);
            if (count == 0)
            {
                return result;
            }
            const Float64 pi = 3.141592653589793238462643383279;
            const Float64 dcScale = 1.0 / std::sqrt(static_cast<Float64>(count));
            const Float64 acScale = std::sqrt(2.0 / static_cast<Float64>(count));
            for (SizeType n = 0; n < count; ++n)
            {
                Float64 sum = spectrum[0] * dcScale;
                for (SizeType k = 1; k < count; ++k)
                {
                    sum += acScale * spectrum[k] *
                           std::cos(pi * (static_cast<Float64>(n) + 0.5) *
                                    static_cast<Float64>(k) / static_cast<Float64>(count));
                }
                result[n] = sum;
            }
            return result;
        }

        /// <summary>单边幅度谱（直接 DFT，适合中小规模信号）。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="bins">频点个数，0 表示取 count/2+1。</param>
        /// <returns>归一化幅度序列。</returns>
        [[nodiscard]] static Collections::List<Float64> AmplitudeSpectrum(
            const Collections::List<Float64>& input, SizeType bins = 0)
        {
            const SizeType count = input.Count();
            Collections::List<Float64> result;
            if (count == 0)
            {
                return result;
            }
            const SizeType maximum = count / 2 + 1;
            const SizeType total = (bins == 0 || bins > maximum) ? maximum : bins;
            result.Resize(total, 0.0);
            const Float64 twoPi = 6.283185307179586476925286766559;
            for (SizeType k = 0; k < total; ++k)
            {
                Float64 real = 0.0;
                Float64 imaginary = 0.0;
                for (SizeType n = 0; n < count; ++n)
                {
                    const Float64 angle = twoPi * static_cast<Float64>(k) *
                                          static_cast<Float64>(n) / static_cast<Float64>(count);
                    real += input[n] * std::cos(angle);
                    imaginary -= input[n] * std::sin(angle);
                }
                const Float64 magnitude = std::sqrt(real * real + imaginary * imaginary);
                // 单边谱的 ×2 是为了把 bin N−k 的能量折到 bin k。
                // 但 k = 0 与 k = N/2（N 为偶数）是自镜像的，本来就是完整幅度，
                // 再乘 2 就把幅度报成两倍（{1,-1,1,-1} 的 Nyquist 边应为 1，原来给 2）。
                const bool selfMirrored = k == 0 || (count % 2 == 0 && k == count / 2);
                result[k] = (selfMirrored ? 1.0 : 2.0) * magnitude /
                            static_cast<Float64>(count);
            }
            return result;
        }

        /// <summary>短时傅里叶变换的幅度谱图。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="frameSize">帧长度。</param>
        /// <param name="hopSize">帧移。</param>
        /// <param name="window">窗类型。</param>
        /// <returns>STFT 结果；参数非法时 FrameCount 为 0。</returns>
        [[nodiscard]] static StftResult Stft(const Collections::List<Float64>& input,
                                             SizeType frameSize, SizeType hopSize,
                                             WindowType window = WindowType::Hann)
        {
            StftResult result;
            if (frameSize == 0 || hopSize == 0 || input.Count() < frameSize)
            {
                return result;
            }
            result.BinCount = frameSize / 2 + 1;
            const SizeType frameCount = 1 + (input.Count() - frameSize) / hopSize;
            result.FrameCount = frameCount;
            result.Magnitudes.Resize(frameCount * result.BinCount, 0.0);
            const Collections::List<Float64> shape = Windows::Create(window, frameSize);
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                Collections::List<Float64> segment;
                segment.Resize(frameSize, 0.0);
                for (SizeType index = 0; index < frameSize; ++index)
                {
                    segment[index] = input[frame * hopSize + index] * shape[index];
                }
                const Collections::List<Float64> spectrum =
                    AmplitudeSpectrum(segment, result.BinCount);
                for (SizeType bin = 0; bin < result.BinCount; ++bin)
                {
                    result.Magnitudes[frame * result.BinCount + bin] = spectrum[bin];
                }
            }
            return result;
        }

        /// <summary>正交 Haar 单层分解。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="approximation">输出低频分量。</param>
        /// <param name="detail">输出高频分量。</param>
        static void HaarForward(const Collections::List<Float64>& input,
                                Collections::List<Float64>& approximation,
                                Collections::List<Float64>& detail)
        {
            const SizeType count = input.Count();
            const SizeType half = (count + 1) / 2;
            approximation.Resize(half, 0.0);
            detail.Resize(half, 0.0);
            const Float64 scale = 0.70710678118654752440084436210485;
            for (SizeType pair = 0; pair < half; ++pair)
            {
                const SizeType first = pair * 2;
                const Float64 left = input[first];
                const Float64 right = (first + 1 < count) ? input[first + 1] : 0.0;
                approximation[pair] = (left + right) * scale;
                detail[pair] = (left - right) * scale;
            }
        }

        /// <summary>正交 Haar 单层重构。</summary>
        /// <param name="approximation">低频分量。</param>
        /// <param name="detail">高频分量。</param>
        /// <param name="originalCount">原始信号长度（奇数时裁剪末样本）。</param>
        /// <returns>重构信号。</returns>
        [[nodiscard]] static Collections::List<Float64> HaarInverse(
            const Collections::List<Float64>& approximation,
            const Collections::List<Float64>& detail, SizeType originalCount)
        {
            Collections::List<Float64> result;
            result.Resize(originalCount, 0.0);
            const SizeType pairs = (approximation.Count() < detail.Count())
                                       ? approximation.Count()
                                       : detail.Count();
            const Float64 scale = 0.70710678118654752440084436210485;
            for (SizeType pair = 0; pair < pairs; ++pair)
            {
                const Float64 low = approximation[pair];
                const Float64 high = detail[pair];
                const SizeType first = pair * 2;
                if (first < originalCount)
                {
                    result[first] = (low + high) * scale;
                }
                if (first + 1 < originalCount)
                {
                    result[first + 1] = (low - high) * scale;
                }
            }
            return result;
        }

        /// <summary>正交 Haar 多层分解（金字塔布局）。</summary>
        /// <param name="input">输入信号。</param>
        /// <param name="levels">分解层数（按长度自动截短）。</param>
        /// <returns>布局为「最深低频 + 由深到浅的各层高频」，总长度与输入相同。</returns>
        [[nodiscard]] static Collections::List<Float64> HaarMultiLevel(
            const Collections::List<Float64>& input, SizeType levels)
        {
            Collections::List<Float64> current = input;
            Collections::List<Collections::List<Float64>> details;
            for (SizeType level = 0; level < levels && current.Count() > 1; ++level)
            {
                Collections::List<Float64> approximation;
                Collections::List<Float64> detail;
                HaarForward(current, approximation, detail);
                details.PushBack(detail);
                current = approximation;
            }
            Collections::List<Float64> result = current;
            for (SizeType index = details.Count(); index > 0; --index)
            {
                const Collections::List<Float64>& detail = details[index - 1];
                for (SizeType i = 0; i < detail.Count(); ++i)
                {
                    result.PushBack(detail[i]);
                }
            }
            return result;
        }

        /// <summary>正交 Haar 多层重构。</summary>
        /// <param name="packed">HaarMultiLevel 的输出。</param>
        /// <param name="originalCount">原始信号长度。</param>
        /// <param name="levels">分解时使用的层数。</param>
        /// <returns>重构信号。</returns>
        [[nodiscard]] static Collections::List<Float64> HaarMultiLevelInverse(
            const Collections::List<Float64>& packed, SizeType originalCount, SizeType levels)
        {
            if (packed.IsEmpty() || originalCount == 0)
            {
                return Collections::List<Float64>();
            }
            // 逐级尺寸：第 1 级近似长度 ceil(n/2)，第 L 级 ceil(n/2^L)
            Collections::List<SizeType> approximationSizes;
            SizeType size = originalCount;
            SizeType usedLevels = 0;
            for (SizeType level = 0; level < levels && size > 1; ++level)
            {
                size = (size + 1) / 2;
                approximationSizes.PushBack(size);
                ++usedLevels;
            }
            const SizeType deepest = approximationSizes.Count() > 0
                                         ? approximationSizes[approximationSizes.Count() - 1]
                                         : originalCount;
            if (packed.Count() < deepest)
            {
                return Collections::List<Float64>();
            }

            Collections::List<Float64> current;
            current.Resize(deepest, 0.0);
            for (SizeType index = 0; index < deepest; ++index)
            {
                current[index] = packed[index];
            }
            SizeType cursor = deepest;
            for (SizeType level = usedLevels; level > 0; --level)
            {
                const SizeType detailSize = approximationSizes[level - 1];
                // 上一级近似的长度是 a(level-1)；最外层（level==1）还原到原始长度
                const SizeType targetCount = (level == 1)
                                                 ? originalCount
                                                 : approximationSizes[level - 2];
                if (cursor + detailSize > packed.Count())
                {
                    return Collections::List<Float64>();
                }
                Collections::List<Float64> detail;
                detail.Resize(detailSize, 0.0);
                for (SizeType index = 0; index < detailSize; ++index)
                {
                    detail[index] = packed[cursor + index];
                }
                cursor += detailSize;
                current = HaarInverse(current, detail, targetCount);
            }
            return current;
        }
    };
}  // namespace ASL::SignalProcessing
