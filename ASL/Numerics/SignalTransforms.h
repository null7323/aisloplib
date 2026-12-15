#pragma once

// ============================================================================
//  ASL/Numerics/SignalTransforms.h
//  信号变换与编码：FftConvolution / RealFft / MelFilterBank / MfccKernels / SoaTransforms
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  五种变换都把信号从一种表示换到另一种：FFT 卷积、实数 FFT、Mel 滤波器组、MFCC 特征、AoS/SoA 布局转换。
//  共享「定长缓冲 + 无隐藏分配 + 可选 SIMD」骨架。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "FftKernels.h"
#include "WindowKernels.h"

#include <cmath>
#include <emmintrin.h>

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define ASL_SOA_SSE2 1
#else
#define ASL_SOA_SSE2 0
#endif

namespace ASL::Numerics
{
    // ========================================================================
    //  //  ASL/Numerics/FftConvolution.h
    //  //  基于 FFT 的线性卷积（重叠相加，overlap-add）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  直算 1D 卷积是 O(L·K)：长信号配中等核时（例如 64K 采样 × 512 抽头）
    //  //  要几亿次乘加。FFT 卷积把它降到 O(L·log L)：核只变换一次，信号分块变换，
    //  //  频域相乘后逆变换并重叠相加。本模块不分配内存，所有临时缓冲由调用方提供。
    //  //
    //  //  规则
    //  //  * 输出长度 = signalLength + kernelLength - 1；
    //  //  * 块大小 hop = FFT 长度 - kernelLength + 1，FFT 长度取 >= 2*kernel 的 2 的幂；
    //  //  * 每个块变换后与核谱逐点复数相乘，逆变换后累加到输出的对应位置；
    //  //  * 结果与直算卷积在 1e-3 内一致（浮点结合顺序不同）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空、长度为 0 或输出容量不足时返回 false 且不写输出；
    //  //  scratch 至少需要的 float 数由 RequiredScratch 给出（4 个 FFT 长度）。
    // ========================================================================


    /// <summary>FFT 卷积（重叠相加）。</summary>
    class FftConvolution final
    {
    public:
        /// <summary>构造 <c>FftConvolution</c>：按参数初始化实例。</summary>
        FftConvolution() = delete;

        /// <summary>线性卷积输出长度。</summary>
        [[nodiscard]] static constexpr SizeType OutputLength(SizeType signalLength,
                                                              SizeType kernelLength) noexcept
        {
            if (signalLength == 0 || kernelLength == 0) { return 0; }
            return signalLength + kernelLength - 1;
        }

        /// <summary>FFT 长度（>= 2 * kernelLength 的 2 的幂）。</summary>
        [[nodiscard]] static constexpr SizeType TransformLength(SizeType kernelLength) noexcept
        {
            return FftKernels::NextPowerOfTwo(kernelLength * 2);
        }

        /// <summary>所需 scratch 的 float 数。</summary>
        [[nodiscard]] static constexpr SizeType RequiredScratch(SizeType kernelLength) noexcept
        {
            return TransformLength(kernelLength) * 4;
        }

        /// <summary>重叠相加卷积；scratch 由调用方提供。</summary>
        [[nodiscard]] static bool Convolve(const Float32* signal, SizeType signalLength,
                                            const Float32* kernel, SizeType kernelLength,
                                            Float32* output, SizeType outputCapacity,
                                            Float32* scratch, SizeType scratchFloats) noexcept
        {
            const SizeType outputLength = OutputLength(signalLength, kernelLength);
            if (signal == nullptr || kernel == nullptr || output == nullptr
                || scratch == nullptr || outputLength == 0)
            {
                return false;
            }
            if (outputCapacity < outputLength) { return false; }
            const SizeType fftLength = TransformLength(kernelLength);
            if (scratchFloats < RequiredScratch(kernelLength)) { return false; }

            Float32* kernelReal = scratch;
            Float32* kernelImag = scratch + fftLength;
            Float32* blockReal = scratch + fftLength * 2;
            Float32* blockImag = scratch + fftLength * 3;

            for (SizeType i = 0; i < outputLength; ++i) { output[i] = 0.0f; }

            // 核谱只算一次
            for (SizeType i = 0; i < fftLength; ++i)
            {
                kernelReal[i] = (i < kernelLength) ? kernel[i] : 0.0f;
                kernelImag[i] = 0.0f;
            }
            if (!FftKernels::Forward(kernelReal, kernelImag, fftLength)) { return false; }

            const SizeType hop = fftLength - kernelLength + 1;
            for (SizeType start = 0; start < signalLength; start += hop)
            {
                const SizeType blockCount =
                    (start + hop <= signalLength) ? hop : (signalLength - start);
                for (SizeType i = 0; i < fftLength; ++i)
                {
                    blockReal[i] = (i < blockCount) ? signal[start + i] : 0.0f;
                    blockImag[i] = 0.0f;
                }
                if (!FftKernels::Forward(blockReal, blockImag, fftLength)) { return false; }
                for (SizeType i = 0; i < fftLength; ++i)
                {
                    const Float32 real = blockReal[i] * kernelReal[i]
                        - blockImag[i] * kernelImag[i];
                    const Float32 imag = blockReal[i] * kernelImag[i]
                        + blockImag[i] * kernelReal[i];
                    blockReal[i] = real;
                    blockImag[i] = imag;
                }
                if (!FftKernels::Inverse(blockReal, blockImag, fftLength)) { return false; }
                const SizeType limit = (start + fftLength <= outputLength)
                    ? fftLength : (outputLength - start);
                for (SizeType i = 0; i < limit; ++i)
                {
                    output[start + i] += blockReal[i];
                }
            }
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/RealFft.h
    //  //  实数 FFT：N 点实信号 → N/2+1 个复数频点（省一半计算）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  音频、振动、雷达的信号都是实数。直接套复数 FFT 会让虚部恒为 0，白算一半：
    //  //  把偶数样本当实部、奇数样本当虚部打包成 N/2 点复数，做一次 N/2 点 FFT，
    //  //  再用对称性拆出 N/2+1 个频点，运算量约为复数版的一半。
    //  //
    //  //  规则
    //  //  * 输入长度必须是 >= 4 的 2 的幂（N/2 也要是 2 的幂）；
    //  //  * 输出 bins = N/2 + 1，对应频率 k·fs/N，k = 0..N/2；
    //  //  * 逆变换由这 bins 个频点重建 N 点实信号（丢掉虚部残差）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空或长度非法时返回 false 且不写输出。内部暂存固定 512 点，
    //  //  因此 N 上限为 1024（N/2 = 512）；需要更长帧时请改用 FftConvolution 那种
    //  //  「scratch 由调用方提供」的形式。
    // ========================================================================


    /// <summary>实数 FFT 内核。</summary>
    class RealFft final
    {
    public:
        /// <summary>构造 <c>RealFft</c>：按参数初始化实例。</summary>
        RealFft() = delete;

        /// <summary>频点数（N/2 + 1）。</summary>
        [[nodiscard]] static constexpr SizeType BinCount(SizeType count) noexcept
        {
            return (count < 2) ? 0 : (count / 2 + 1);
        }

        /// <summary>支持的最大长度。</summary>
        static constexpr SizeType MaximumLength = 1024;

        /// <summary>正变换：N 点实信号 → N/2+1 频点。</summary>
        [[nodiscard]] static bool Forward(const Float32* input, SizeType count,
                                            Float32* outReal, Float32* outImag) noexcept
        {
            if (input == nullptr || outReal == nullptr || outImag == nullptr) { return false; }
            if (count < 4 || count > 1024 || !FftKernels::IsPowerOfTwo(count))
            {
                return false;
            }
            const SizeType half = count / 2;

            Float32 packedReal[512];
            Float32 packedImag[512];
            if (half > 512) { return false; }
            for (SizeType i = 0; i < half; ++i)
            {
                packedReal[i] = input[i * 2];
                packedImag[i] = input[i * 2 + 1];
            }
            if (!FftKernels::Forward(packedReal, packedImag, half)) { return false; }

            const Float32 pi = 3.14159265358979323846f;
            // 逐 bin 调 cos/sin 会吃掉一半收益（实测只快 6%）；旋转因子按
            // e^{-2πi/N} 递推，每个 bin 只剩乘加。
            const Float32 stepAngle = -2.0f * pi / static_cast<Float32>(count);
            const Float32 stepReal = std::cos(stepAngle);
            const Float32 stepImag = std::sin(stepAngle);
            Float32 wr = 1.0f;
            Float32 wi = 0.0f;
            for (SizeType k = 0; k <= half; ++k)
            {
                const SizeType mirror = (half - k) % half;
                const Float32 zr = packedReal[k % half];
                const Float32 zi = packedImag[k % half];
                const Float32 mr = packedReal[mirror];
                const Float32 mi = -packedImag[mirror];

                const Float32 evenReal = 0.5f * (zr + mr);
                const Float32 evenImag = 0.5f * (zi + mi);
                const Float32 oddReal = 0.5f * (zi - mi);
                const Float32 oddImag = -0.5f * (zr - mr);

                outReal[k] = evenReal + (oddReal * wr - oddImag * wi);
                outImag[k] = evenImag + (oddReal * wi + oddImag * wr);
                const Float32 nextReal = wr * stepReal - wi * stepImag;
                wi = wr * stepImag + wi * stepReal;
                wr = nextReal;
            }
            return true;
        }

        /// <summary>逆变换：N/2+1 频点 → N 点实信号（需 bins = N/2+1）。</summary>
        [[nodiscard]] static bool Inverse(const Float32* inReal, const Float32* inImag,
                                           SizeType bins, Float32* output,
                                           SizeType count) noexcept
        {
            if (inReal == nullptr || inImag == nullptr || output == nullptr) { return false; }
            if (count < 4 || count > 1024 || !FftKernels::IsPowerOfTwo(count))
            {
                return false;
            }
            if (bins != BinCount(count)) { return false; }
            const SizeType half = count / 2;
            const Float32 pi = 3.14159265358979323846f;
            const Float32 stepAngle = 2.0f * pi / static_cast<Float32>(count);
            const Float32 stepReal = std::cos(stepAngle);
            const Float32 stepImag = std::sin(stepAngle);
            Float32 wr = 1.0f;
            Float32 wi = 0.0f;

            Float32 packedReal[512];
            Float32 packedImag[512];
            if (half > 512) { return false; }
            for (SizeType k = 0; k < half; ++k)
            {
                // k = 0 时配对的是 Nyquist 频点 X[M]（不是 X[0]），
                // 否则 DC 会丢掉虚部、重建信号整体偏移。
                const SizeType mirror = (k == 0) ? half : (half - k);
                const Float32 xr = inReal[k];
                const Float32 xi = inImag[k];
                const Float32 yr = inReal[mirror];
                const Float32 yi = -inImag[mirror];

                const Float32 evenReal = 0.5f * (xr + yr);
                const Float32 evenImag = 0.5f * (xi + yi);
                const Float32 oddReal = 0.5f * (xi - yi);
                const Float32 oddImag = -0.5f * (xr - yr);

                const Float32 rotatedReal = oddReal * wr - oddImag * wi;
                const Float32 rotatedImag = oddReal * wi + oddImag * wr;

                // Z = E + i·O，其中 O = 0.5·conj(W)·(X[k] − conj(X[M-k]))；
                // 展开后 i·O 的实部是 −rotatedReal、虚部是 −rotatedImag。
                packedReal[k] = evenReal - rotatedReal;
                packedImag[k] = evenImag - rotatedImag;
                const Float32 nextReal = wr * stepReal - wi * stepImag;
                wi = wr * stepImag + wi * stepReal;
                wr = nextReal;
            }
            if (!FftKernels::Inverse(packedReal, packedImag, half)) { return false; }
            for (SizeType i = 0; i < half; ++i)
            {
                output[i * 2] = packedReal[i];
                output[i * 2 + 1] = packedImag[i];
            }
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/MelFilterBank.h
    //  //  梅尔刻度与三角滤波器组（MFCC 的第二步）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  人耳对低频的分辨率远高于高频，所以语音特征要在梅尔刻度上均匀分带，而不是
    //  //  在赫兹上。做法是把频谱的功率谱按三角窗加权求和成若干个带能量。
    //  //  实现上有两个容易错的点：滤波器组端点要用「滤波器数 + 2」个梅尔点（首尾是
    //  //  0 权重的边界），以及 bin→Hz 的映射必须用 fs/N 而不是 fs/(2·bins)。
    //  //
    //  //  规则
    //  //  * 梅尔刻度：mel = 2595·log10(1 + f/700)，逆变换 700·(10^(mel/2595) − 1)；
    //  //  * 第 m 个滤波器以 points[m+1] 为中心，points[m] / points[m+2] 为左右零点；
    //  //  * bin b 对应频率 b·fs/(2·(bins−1))（bins = N/2+1）；
    //  //  * 权重矩阵按行主序存放：weights[m·bins + b]。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  filterCount 上限 64、bins 上限 512；参数非法时 Build 返回 false 且不写权重。
    // ========================================================================


    /// <summary>梅尔滤波器组。</summary>
    class MelFilterBank final
    {
    public:
        /// <summary>最多滤波器数。</summary>
        static constexpr SizeType MaximumFilters = 64;
        /// <summary>最多频点数。</summary>
        static constexpr SizeType MaximumBins = 512;

        /// <summary>构造 <c>MelFilterBank</c>：按参数初始化实例。</summary>
        MelFilterBank() = delete;

        /// <summary>赫兹 → 梅尔。</summary>
        [[nodiscard]] static Float32 HzToMel(Float32 hertz) noexcept
        {
            const Float64 value = 1.0 + static_cast<Float64>(hertz) / 700.0;
            return static_cast<Float32>(2595.0 * std::log10(value));
        }

        /// <summary>梅尔 → 赫兹。</summary>
        [[nodiscard]] static Float32 MelToHz(Float32 mel) noexcept
        {
            const Float64 value = std::pow(10.0, static_cast<Float64>(mel) / 2595.0);
            return static_cast<Float32>(700.0 * (value - 1.0));
        }

        /// <summary>构建三角滤波器组权重（行主序 filterCount × bins）。</summary>
        [[nodiscard]] static bool Build(Float32 sampleRate, SizeType bins,
                                         SizeType filterCount, Float32 lowHz,
                                         Float32 highHz, Float32* weights) noexcept
        {
            if (weights == nullptr || bins < 2 || bins > MaximumBins
                || filterCount == 0 || filterCount > MaximumFilters
                || sampleRate <= 0.0f || highHz <= lowHz || lowHz < 0.0f
                || highHz > sampleRate * 0.5f)
            {
                return false;
            }
            const Float32 melLow = HzToMel(lowHz);
            const Float32 melHigh = HzToMel(highHz);
            Float32 points[MaximumFilters + 2] = {};
            for (SizeType i = 0; i < filterCount + 2; ++i)
            {
                const Float32 ratio = static_cast<Float32>(i)
                    / static_cast<Float32>(filterCount + 1);
                points[i] = MelToHz(melLow + (melHigh - melLow) * ratio);
            }
            for (SizeType index = 0; index < filterCount * bins; ++index)
            {
                weights[index] = 0.0f;
            }
            for (SizeType filter = 0; filter < filterCount; ++filter)
            {
                const Float32 left = points[filter];
                const Float32 center = points[filter + 1];
                const Float32 right = points[filter + 2];
                Float32* row = weights + filter * bins;
                for (SizeType bin = 0; bin < bins; ++bin)
                {
                    const Float32 hertz = static_cast<Float32>(bin) * sampleRate
                        / (2.0f * static_cast<Float32>(bins - 1));
                    if (hertz > left && hertz < center)
                    {
                        row[bin] = (hertz - left) / (center - left);
                    }
                    else if (hertz >= center && hertz < right)
                    {
                        row[bin] = (right - hertz) / (right - center);
                    }
                }
            }
            return true;
        }

        /// <summary>把功率谱投影成各带能量。</summary>
        static void Apply(const Float32* weights, SizeType filterCount, SizeType bins,
                           const Float32* power, Float32* energies) noexcept
        {
            if (weights == nullptr || power == nullptr || energies == nullptr) { return; }
            for (SizeType filter = 0; filter < filterCount; ++filter)
            {
                const Float32* row = weights + filter * bins;
                Float64 total = 0.0;
                for (SizeType bin = 0; bin < bins; ++bin)
                {
                    total += static_cast<Float64>(row[bin]) * power[bin];
                }
                energies[filter] = static_cast<Float32>(total);
            }
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/MfccKernels.h
    //  //  MFCC 特征链：Hann 窗 → 实数 FFT → 梅尔带能量 → log → DCT + 一阶差分
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  语音识别的经典前端是「分帧 → 加窗 → 频谱 → 梅尔滤波器组 → 取对数 → DCT」。
    //  //  每一步都能单独验证，但串起来时最怕"某一级的形状或归一化和下一级不匹配"
    //  //  （例如梅尔带数当成频点数、log 底数不一致、DCT 是否正交）。本模块把整条链
    //  //  固定成一种约定，并允许调用方传入 scratch，模块内部零分配。
    //  //
    //  //  约定
    //  //  * 帧长必须是 2 的幂且不超过 1024（受 RealFft 限制）；
    //  //  * 窗为对称 Hann（分母 frameLength−1）；
    //  //  * 梅尔带能量下限夹到 1e-10 再取自然对数；
    //  //  * cepstralCount 取 DCT-II 的前若干项，正交归一化（k=0 用 √(1/F)）；
    //  //  * 一阶差分为标准回归公式：d(t) = Σ n·(c(t+n) − c(t−n)) / (2Σn²)。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  样本数不足一帧返回 false；参数非法返回 false 且不写输出。
    // ========================================================================


    /// <summary>MFCC 配置。</summary>
    struct MfccConfig final
    {
        /// <summary>采样率。</summary>
        Float32 SampleRate = 16000.0f;
        /// <summary>帧长（2 的幂，最大 1024）。</summary>
        SizeType FrameLength = 512;
        /// <summary>帧移。</summary>
        SizeType HopLength = 160;
        /// <summary>梅尔滤波器数。</summary>
        SizeType FilterCount = 26;
        /// <summary>倒谱系数个数。</summary>
        SizeType CepstralCount = 13;
        /// <summary>最低频率。</summary>
        Float32 LowHz = 0.0f;
        /// <summary>最高频率。</summary>
        Float32 HighHz = 8000.0f;
    };

    /// <summary>MFCC 内核。</summary>
    class MfccKernels final
    {
    public:
        /// <summary>构造 <c>MfccKernels</c>：按参数初始化实例。</summary>
        MfccKernels() = delete;

        /// <summary>可产生的帧数。</summary>
        [[nodiscard]] static SizeType FrameCount(SizeType count,
                                                   const MfccConfig& config) noexcept
        {
            if (count < config.FrameLength || config.HopLength == 0) { return 0; }
            return (count - config.FrameLength) / config.HopLength + 1;
        }

        /// <summary>所需 scratch 的 float 数。</summary>
        [[nodiscard]] static SizeType RequiredScratch(const MfccConfig& config) noexcept
        {
            // 窗后帧 + 实部 + 虚部 + 功率 + 梅尔权重 + 梅尔能量
            return config.FrameLength + 3 * (config.FrameLength / 2 + 1)
                + config.FilterCount * (config.FrameLength / 2 + 1) + config.FilterCount;
        }

        /// <summary>计算 MFCC（frames × cepstra，行主序）。</summary>
        [[nodiscard]] static bool Compute(const Float32* samples, SizeType count,
                                           const MfccConfig& config, Float32* features,
                                           Float32* scratch, SizeType scratchFloats) noexcept
        {
            const SizeType bins = config.FrameLength / 2 + 1;
            if (samples == nullptr || features == nullptr || scratch == nullptr)
            {
                return false;
            }
            if (config.FrameLength < 4 || config.FrameLength > RealFft::MaximumLength
                || config.HopLength == 0 || config.FilterCount == 0
                || config.CepstralCount == 0
                || config.CepstralCount > config.FilterCount)
            {
                return false;
            }
            if (scratchFloats < RequiredScratch(config)) { return false; }
            const SizeType frames = FrameCount(count, config);
            if (frames == 0) { return false; }

            Float32* windowed = scratch;
            Float32* real = windowed + config.FrameLength;
            Float32* imag = real + bins;
            Float32* power = imag + bins;
            Float32* weights = power + bins;
            Float32* mel = weights + config.FilterCount * bins;
            if (!MelFilterBank::Build(config.SampleRate, bins, config.FilterCount,
                                       config.LowHz, config.HighHz, weights))
            {
                return false;
            }

            for (SizeType frame = 0; frame < frames; ++frame)
            {
                const SizeType start = frame * config.HopLength;
                for (SizeType i = 0; i < config.FrameLength; ++i)
                {
                    windowed[i] = samples[start + i];
                }
                WindowKernels::Apply(WindowKind::Hann, windowed, config.FrameLength);
                if (!RealFft::Forward(windowed, config.FrameLength, real, imag))
                {
                    return false;
                }
                for (SizeType bin = 0; bin < bins; ++bin)
                {
                    power[bin] = real[bin] * real[bin] + imag[bin] * imag[bin];
                }
                MelFilterBank::Apply(weights, config.FilterCount, bins, power, mel);
                for (SizeType filter = 0; filter < config.FilterCount; ++filter)
                {
                    mel[filter] = static_cast<Float32>(
                        std::log(static_cast<Float64>((mel[filter] < 1e-10f)
                            ? 1e-10f : mel[filter])));
                }
                Float32* row = features + frame * config.CepstralCount;
                const Float64 pi = 3.14159265358979323846;
                const Float64 n = static_cast<Float64>(config.FilterCount);
                for (SizeType k = 0; k < config.CepstralCount; ++k)
                {
                    // 与 DctKernels 相同的角度递推，避免逐点 cos
                    const Float64 step = pi * static_cast<Float64>(k) / n;
                    const Float64 stepCos = std::cos(step);
                    const Float64 stepSin = std::sin(step);
                    Float64 cosine = std::cos(0.5 * step);
                    Float64 sine = std::sin(0.5 * step);
                    Float64 total = 0.0;
                    for (SizeType filter = 0; filter < config.FilterCount; ++filter)
                    {
                        total += static_cast<Float64>(mel[filter]) * cosine;
                        const Float64 next = cosine * stepCos - sine * stepSin;
                        sine = cosine * stepSin + sine * stepCos;
                        cosine = next;
                    }
                    const Float64 scale = (k == 0)
                        ? std::sqrt(1.0 / n) : std::sqrt(2.0 / n);
                    row[k] = static_cast<Float32>(scale * total);
                }
            }
            return true;
        }

        /// <summary>一阶差分（回归公式），输出与输入同形。</summary>
        static void Deltas(const Float32* features, SizeType frames, SizeType dims,
                            UInt32 width, Float32* output) noexcept
        {
            if (features == nullptr || output == nullptr || frames == 0 || dims == 0)
            {
                return;
            }
            const UInt32 span = (width == 0) ? 2 : width;
            for (SizeType t = 0; t < frames; ++t)
            {
                for (SizeType d = 0; d < dims; ++d)
                {
                    Float64 numerator = 0.0;
                    UInt32 denominator = 0;
                    for (UInt32 n = 1; n <= span; ++n)
                    {
                        const SizeType forward = (t + n < frames) ? (t + n) : (frames - 1);
                        const SizeType backward = (t >= n) ? (t - n) : 0;
                        numerator += static_cast<Float64>(n)
                            * (features[forward * dims + d] - features[backward * dims + d]);
                        denominator += 2 * n * n;
                    }
                    output[t * dims + d] = (denominator == 0)
                        ? 0.0f : static_cast<Float32>(numerator / denominator);
                }
            }
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/SoaTransforms.h
    //  //  AoS↔SoA 变换（Vec3/Vec4）与 4x4 矩阵转置（SSE2）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  粒子/顶点数据常以 AoS（xyz, xyz, ...）存储，而 SIMD 计算需要 SoA
    //  //  （xxxx, yyyy, zzzz）。手写转置既容易把分量顺序写错，又容易漏掉尾部元素。
    //  //  本模块提供确定性的批量变换：3/4 分量两组互逆操作，加上 4x4 矩阵转置。
    //  //  SoA 输出按"先分量、后元素"排布，即 plane[c * count + i]。
    //  //
    //  //  规则
    //  //  * AosToSoa3/4 与 SoaToAos3/4 互为逆变换（相同 count）；
    //  //  * Transpose4x4 读写都是行主序；
    //  //  * SSE2 可用时 4x4 转置用 _MM_TRANSPOSE4_PS，其余走标量。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空、count 为 0 时不做任何写；count 不被 4 整除时尾部走标量。
    // ========================================================================


    /// <summary>布局变换内核。</summary>
    class SoaTransforms final
    {
    public:
        /// <summary>构造 <c>SoaTransforms</c>：按参数初始化实例。</summary>
        SoaTransforms() = delete;

        /// <summary>当前编译单元是否启用 SSE2 转置。</summary>
        [[nodiscard]] static constexpr bool HasSse2() noexcept
        {
#if ASL_SOA_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>AoS(xyz) → SoA(xxx... yyy... zzz...)。</summary>
        static void AosToSoa3(const Float32* aos, Float32* soa, SizeType count) noexcept
        {
            if (aos == nullptr || soa == nullptr) { return; }
            for (SizeType i = 0; i < count; ++i)
            {
                soa[i] = aos[i * 3];
                soa[count + i] = aos[i * 3 + 1];
                soa[count * 2 + i] = aos[i * 3 + 2];
            }
        }

        /// <summary>SoA(xyz) → AoS。</summary>
        static void SoaToAos3(const Float32* soa, Float32* aos, SizeType count) noexcept
        {
            if (soa == nullptr || aos == nullptr) { return; }
            for (SizeType i = 0; i < count; ++i)
            {
                aos[i * 3] = soa[i];
                aos[i * 3 + 1] = soa[count + i];
                aos[i * 3 + 2] = soa[count * 2 + i];
            }
        }

        /// <summary>AoS(xyzw) → SoA(xxxx yyyy zzzz wwww)。</summary>
        static void AosToSoa4(const Float32* aos, Float32* soa, SizeType count) noexcept
        {
            if (aos == nullptr || soa == nullptr) { return; }
            SizeType i = 0;
#if ASL_SOA_SSE2
            for (; i + 4 <= count; i += 4)
            {
                const __m128 r0 = _mm_loadu_ps(aos + i * 4);
                const __m128 r1 = _mm_loadu_ps(aos + i * 4 + 4);
                const __m128 r2 = _mm_loadu_ps(aos + i * 4 + 8);
                const __m128 r3 = _mm_loadu_ps(aos + i * 4 + 12);
                // 四行各取一个分量，拼成 4 个连续 Float32
                __m128 c0 = _mm_unpacklo_ps(r0, r1);
                __m128 c1 = _mm_unpacklo_ps(r2, r3);
                __m128 c2 = _mm_unpackhi_ps(r0, r1);
                __m128 c3 = _mm_unpackhi_ps(r2, r3);
                _mm_storeu_ps(soa + i,
                    _mm_movelh_ps(c0, c1));
                _mm_storeu_ps(soa + count + i,
                    _mm_movehl_ps(c1, c0));
                _mm_storeu_ps(soa + count * 2 + i,
                    _mm_movelh_ps(c2, c3));
                _mm_storeu_ps(soa + count * 3 + i,
                    _mm_movehl_ps(c3, c2));
            }
#endif
            for (; i < count; ++i)
            {
                soa[i] = aos[i * 4];
                soa[count + i] = aos[i * 4 + 1];
                soa[count * 2 + i] = aos[i * 4 + 2];
                soa[count * 3 + i] = aos[i * 4 + 3];
            }
        }

        /// <summary>SoA(xyzw) → AoS。</summary>
        static void SoaToAos4(const Float32* soa, Float32* aos, SizeType count) noexcept
        {
            if (soa == nullptr || aos == nullptr) { return; }
            SizeType i = 0;
#if ASL_SOA_SSE2
            for (; i + 4 <= count; i += 4)
            {
                const __m128 x = _mm_loadu_ps(soa + i);
                const __m128 y = _mm_loadu_ps(soa + count + i);
                const __m128 z = _mm_loadu_ps(soa + count * 2 + i);
                const __m128 w = _mm_loadu_ps(soa + count * 3 + i);
                __m128 r0 = _mm_unpacklo_ps(x, y);
                __m128 r1 = _mm_unpacklo_ps(z, w);
                __m128 r2 = _mm_unpackhi_ps(x, y);
                __m128 r3 = _mm_unpackhi_ps(z, w);
                _mm_storeu_ps(aos + i * 4, _mm_movelh_ps(r0, r1));
                _mm_storeu_ps(aos + i * 4 + 4, _mm_movehl_ps(r1, r0));
                _mm_storeu_ps(aos + i * 4 + 8, _mm_movelh_ps(r2, r3));
                _mm_storeu_ps(aos + i * 4 + 12, _mm_movehl_ps(r3, r2));
            }
#endif
            for (; i < count; ++i)
            {
                aos[i * 4] = soa[i];
                aos[i * 4 + 1] = soa[count + i];
                aos[i * 4 + 2] = soa[count * 2 + i];
                aos[i * 4 + 3] = soa[count * 3 + i];
            }
        }

        /// <summary>4x4 行主序矩阵转置（SSE2 可用时用 _MM_TRANSPOSE4_PS）。</summary>
        static void Transpose4x4(const Float32* src, Float32* dst) noexcept
        {
            if (src == nullptr || dst == nullptr) { return; }
#if ASL_SOA_SSE2
            __m128 row0 = _mm_loadu_ps(src);
            __m128 row1 = _mm_loadu_ps(src + 4);
            __m128 row2 = _mm_loadu_ps(src + 8);
            __m128 row3 = _mm_loadu_ps(src + 12);
            _MM_TRANSPOSE4_PS(row0, row1, row2, row3);
            _mm_storeu_ps(dst, row0);
            _mm_storeu_ps(dst + 4, row1);
            _mm_storeu_ps(dst + 8, row2);
            _mm_storeu_ps(dst + 12, row3);
#else
            for (SizeType row = 0; row < 4; ++row)
            {
                for (SizeType column = 0; column < 4; ++column)
                {
                    dst[row * 4 + column] = src[column * 4 + row];
                }
            }
#endif
        }
    };

}  // namespace ASL::Numerics
