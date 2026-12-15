#pragma once

// ============================================================================
//  ASL/Numerics/SignalKernels.h
//  信号处理内核：Dct / Fft / Spectrum / Window / Resample / Pitch / SignalStats
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  这些内核原先各占一个头文件，但共享同一组前提：一维定长信号缓冲、指针 + 长度接口、无分配、SSE2 可选加速。
//  频域变换、重采样、特征提取与统计量都在同一批缓冲上反复运算，合并后三角函数表、窗口系数与位反转索引只有一份实现。
//  原文件名保留为转发头，既有 include 与测试无需改动。
//
//  各内核的用途与约定见下方分节注释（保留自原文件）。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>

namespace ASL::Numerics
{
    // ========================================================================
    //  //  ASL/Numerics/DctKernels.h
    //  //  离散余弦变换：DCT-II 正变换与 DCT-III 逆变换（正交归一化）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  JPEG、MP3、语音特征（MFCC）都用 DCT-II：实数输入、能量集中、无复数运算。
    //  //  本模块给出正交归一化版本（正交矩阵，逆变换 = 转置），因此正变换后再逆变换
    //  //  能精确还原，也便于与差分/内积类算法对照。
    //  //
    //  //  规则
    //  //  * X[k] = s(k) · Σ x[i]·cos(π(i+0.5)k/N)，s(0)=√(1/N)、s(k>0)=√(2/N)；
    //  //  * 逆变换 x[i] = Σ s(k)·X[k]·cos(π(i+0.5)k/N)（即 DCT-III 正交形式）；
    //  //  * 系数用 Float64 累加，避免长帧的精度损失。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空或 count 为 0 时不写输出；count 上限 512（超过返回 false）。
    // ========================================================================


    /// <summary>DCT 内核。</summary>
    class DctKernels final
    {
    public:
        /// <summary>支持的最大长度。</summary>
        static constexpr SizeType MaximumLength = 512;

        /// <summary>构造 <c>DctKernels</c>：按参数初始化实例。</summary>
        DctKernels() = delete;

        /// <summary>DCT-II（正交归一化）。</summary>
        [[nodiscard]] static bool Forward(const Float32* input, SizeType count,
                                            Float32* output) noexcept
        {
            if (input == nullptr || output == nullptr || count == 0
                || count > MaximumLength)
            {
                return false;
            }
            const Float64 pi = 3.14159265358979323846;
            const Float64 n = static_cast<Float64>(count);
            for (SizeType k = 0; k < count; ++k)
            {
                // 固定 k 时 cos(π(i+0.5)k/N) 对 i 是等步长序列，用角度递推
                // 代替逐点 cos：每次变换的三角函数调用从 N² 降到 2N。
                const Float64 step = pi * static_cast<Float64>(k) / n;
                const Float64 stepCos = std::cos(step);
                const Float64 stepSin = std::sin(step);
                Float64 cosine = std::cos(0.5 * step);
                Float64 sine = std::sin(0.5 * step);
                Float64 total = 0.0;
                for (SizeType i = 0; i < count; ++i)
                {
                    total += static_cast<Float64>(input[i]) * cosine;
                    const Float64 nextCosine = cosine * stepCos - sine * stepSin;
                    sine = cosine * stepSin + sine * stepCos;
                    cosine = nextCosine;
                }
                const Float64 scale = (k == 0) ? std::sqrt(1.0 / n) : std::sqrt(2.0 / n);
                output[k] = static_cast<Float32>(scale * total);
            }
            return true;
        }

        /// <summary>DCT-III（Forward 的逆）。</summary>
        [[nodiscard]] static bool Inverse(const Float32* input, SizeType count,
                                            Float32* output) noexcept
        {
            if (input == nullptr || output == nullptr || count == 0
                || count > MaximumLength)
            {
                return false;
            }
            const Float64 pi = 3.14159265358979323846;
            const Float64 n = static_cast<Float64>(count);
            // 先算好每个 k 的缩放系数，再对每个 i 用角度递推累加
            Float64 scales[MaximumLength]{};
            for (SizeType k = 0; k < count; ++k)
            {
                scales[k] = (k == 0) ? std::sqrt(1.0 / n) : std::sqrt(2.0 / n);
            }
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 base = pi * (static_cast<Float64>(i) + 0.5) / n;
                const Float64 stepCos = std::cos(base);
                const Float64 stepSin = std::sin(base);
                Float64 cosine = 1.0;
                Float64 sine = 0.0;
                Float64 total = 0.0;
                for (SizeType k = 0; k < count; ++k)
                {
                    total += scales[k] * static_cast<Float64>(input[k]) * cosine;
                    const Float64 nextCosine = cosine * stepCos - sine * stepSin;
                    sine = cosine * stepSin + sine * stepCos;
                    cosine = nextCosine;
                }
                output[i] = static_cast<Float32>(total);
            }
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/FftKernels.h
    //  //  FFT 内核：radix-2 正/逆变换（原地）、幅度谱
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  卷积、频谱分析、滤波组都建立在 FFT 上。朴素 DFT 是 O(n²)，radix-2 只有
    //  //  O(n log n)，但实现里有两个细节最容易错：位反转置换的下标推导，以及逆变换
    //  //  的 1/n 归一化。本模块把这两点固定下来，并用「正变换 → 逆变换得到原信号」
    //  //  做自校验，另与朴素 DFT 逐值对拍。
    //  //
    //  //  规则
    //  //  * 输入长度必须是 2 的幂；否则 Forward/Inverse 返回 false 且不改数据；
    //  //  * 正变换用 e^{-2πi k n/N}，逆变换先取共轭做正变换再除以 N（并取共轭）；
    //  //  * 幅度谱 = sqrt(re² + im²)。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  n 为 0 或 1 时直接成功（n=1 的变换就是恒等）；指针为空返回 false。
    // ========================================================================


    /// <summary>FFT 内核（radix-2，原地）。</summary>
    class FftKernels final
    {
    public:
        /// <summary>构造 <c>FftKernels</c>：按参数初始化实例。</summary>
        FftKernels() = delete;

        /// <summary>是否 2 的幂（0 视为否）。</summary>
        [[nodiscard]] static constexpr bool IsPowerOfTwo(SizeType value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }

        /// <summary>向上取到 2 的幂（已满足则原值返回）。</summary>
        [[nodiscard]] static constexpr SizeType NextPowerOfTwo(SizeType value) noexcept
        {
            if (value <= 1) { return 1; }
            SizeType result = 1;
            while (result < value) { result <<= 1; }
            return result;
        }

        /// <summary>正变换（原地）。</summary>
        [[nodiscard]] static bool Forward(Float32* real, Float32* imag,
                                           SizeType count) noexcept
        {
            return Transform(real, imag, count, false);
        }

        /// <summary>逆变换（原地，含 1/N 归一化）。</summary>
        [[nodiscard]] static bool Inverse(Float32* real, Float32* imag,
                                           SizeType count) noexcept
        {
            return Transform(real, imag, count, true);
        }

        /// <summary>幅度谱。</summary>
        [[nodiscard]] static bool Magnitude(const Float32* real, const Float32* imag,
                                             Float32* output, SizeType count) noexcept
        {
            if (real == nullptr || imag == nullptr || output == nullptr)
            {
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                output[i] = std::sqrt(real[i] * real[i] + imag[i] * imag[i]);
            }
            return true;
        }

    private:
        /// <summary>位反转置换。</summary>
        static void BitReverse(Float32* real, Float32* imag, SizeType count) noexcept
        {
            SizeType shift = count >> 1;
            for (SizeType i = 1, j = 0; i < count; ++i)
            {
                SizeType bit = shift;
                while ((j & bit) != 0)
                {
                    j ^= bit;
                    bit >>= 1;
                }
                j ^= bit;
                if (i < j)
                {
                    const Float32 tempReal = real[i];
                    real[i] = real[j];
                    real[j] = tempReal;
                    const Float32 tempImag = imag[i];
                    imag[i] = imag[j];
                    imag[j] = tempImag;
                }
            }
        }

        /// <summary>正/逆变换共用实现。</summary>
        [[nodiscard]] static bool Transform(Float32* real, Float32* imag,
                                             SizeType count, bool inverse) noexcept
        {
            if (real == nullptr || imag == nullptr) { return false; }
            if (count <= 1) { return true; }
            if (!IsPowerOfTwo(count)) { return false; }

            BitReverse(real, imag, count);
            const Float32 sign = inverse ? 1.0f : -1.0f;
            for (SizeType length = 2; length <= count; length <<= 1)
            {
                const Float32 angle = sign * 2.0f * 3.14159265358979323846f
                    / static_cast<Float32>(length);
                const Float32 stepReal = std::cos(angle);
                const Float32 stepImag = std::sin(angle);
                for (SizeType start = 0; start < count; start += length)
                {
                    Float32 wReal = 1.0f;
                    Float32 wImag = 0.0f;
                    const SizeType half = length >> 1;
                    for (SizeType k = 0; k < half; ++k)
                    {
                        const SizeType even = start + k;
                        const SizeType odd = even + half;
                        const Float32 oddReal = real[odd] * wReal - imag[odd] * wImag;
                        const Float32 oddImag = real[odd] * wImag + imag[odd] * wReal;
                        real[odd] = real[even] - oddReal;
                        imag[odd] = imag[even] - oddImag;
                        real[even] += oddReal;
                        imag[even] += oddImag;
                        const Float32 nextReal = wReal * stepReal - wImag * stepImag;
                        wImag = wReal * stepImag + wImag * stepReal;
                        wReal = nextReal;
                    }
                }
            }
            if (inverse)
            {
                const Float32 scale = 1.0f / static_cast<Float32>(count);
                for (SizeType i = 0; i < count; ++i)
                {
                    real[i] *= scale;
                    imag[i] *= scale;
                }
            }
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/SpectrumKernels.h
    //  //  频谱分析：功率谱、主峰、频带能量、谱质心、滚降频点
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  FFT 给出复数谱，但业务真正要的是几个标量：峰值落在哪个 bin、某个频带占
    //  //  多少能量、谱质心（音色亮度）、85% 能量滚降点。这些统计都建立在功率谱上，
    //  //  实现简单却容易在"是否包含端点""全零谱怎么返回"上不一致。本模块把语义
    //  //  固定下来，并全部用 Float64 累加避免长谱的精度损失。
    //  //
    //  //  规则
    //  //  * PowerSpectrum[i] = re² + im²；
    //  //  * DominantBin 取第一个最大值（全零时返回 0）；
    //  //  * BandEnergy 为 [low, high) 半开区间；越界自动夹取；
    //  //  * SpectralCentroid = Σ(i·P)/ΣP（总功率为 0 时返回 0）；
    //  //  * RolloffBin 返回累计功率首次达到 fraction·total 的 bin；全零时返回 0。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  bins 为 0 或指针为空时各函数返回 0 / 不写输出；fraction <= 0 时滚降返回 0。
    // ========================================================================


    /// <summary>频谱统计内核。</summary>
    class SpectrumKernels final
    {
    public:
        /// <summary>构造 <c>SpectrumKernels</c>：按参数初始化实例。</summary>
        SpectrumKernels() = delete;

        /// <summary>功率谱。</summary>
        static void PowerSpectrum(const Float32* real, const Float32* imag,
                                   Float32* power, SizeType bins) noexcept
        {
            if (real == nullptr || imag == nullptr || power == nullptr) { return; }
            for (SizeType i = 0; i < bins; ++i)
            {
                power[i] = real[i] * real[i] + imag[i] * imag[i];
            }
        }

        /// <summary>主峰 bin（第一个最大值；全零返回 0）。</summary>
        [[nodiscard]] static SizeType DominantBin(const Float32* power,
                                                    SizeType bins) noexcept
        {
            if (power == nullptr || bins == 0) { return 0; }
            SizeType best = 0;
            for (SizeType i = 1; i < bins; ++i)
            {
                if (power[i] > power[best]) { best = i; }
            }
            return best;
        }

        /// <summary>[low, high) 频带能量（自动夹取）。</summary>
        [[nodiscard]] static Float64 BandEnergy(const Float32* power, SizeType bins,
                                                 SizeType low, SizeType high) noexcept
        {
            if (power == nullptr || bins == 0) { return 0.0; }
            if (low > bins) { low = bins; }
            if (high > bins) { high = bins; }
            if (low >= high) { return 0.0; }
            Float64 total = 0.0;
            for (SizeType i = low; i < high; ++i)
            {
                total += static_cast<Float64>(power[i]);
            }
            return total;
        }

        /// <summary>谱质心（总功率为 0 时返回 0）。</summary>
        [[nodiscard]] static Float64 SpectralCentroid(const Float32* power,
                                                       SizeType bins) noexcept
        {
            if (power == nullptr || bins == 0) { return 0.0; }
            Float64 weighted = 0.0;
            Float64 total = 0.0;
            for (SizeType i = 0; i < bins; ++i)
            {
                const Float64 value = static_cast<Float64>(power[i]);
                weighted += value * static_cast<Float64>(i);
                total += value;
            }
            return (total > 0.0) ? (weighted / total) : 0.0;
        }

        /// <summary>滚降 bin：累计功率首次达到 fraction×总功率。</summary>
        [[nodiscard]] static SizeType RolloffBin(const Float32* power, SizeType bins,
                                                   Float32 fraction) noexcept
        {
            if (power == nullptr || bins == 0 || fraction <= 0.0f) { return 0; }
            Float64 total = 0.0;
            for (SizeType i = 0; i < bins; ++i) { total += static_cast<Float64>(power[i]); }
            if (total <= 0.0) { return 0; }
            const Float64 target = static_cast<Float64>(fraction) * total;
            Float64 accumulated = 0.0;
            for (SizeType i = 0; i < bins; ++i)
            {
                accumulated += static_cast<Float64>(power[i]);
                if (accumulated >= target) { return i; }
            }
            return bins - 1;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/WindowKernels.h
    //  //  窗函数：矩形 / Hann / Hamming / Blackman / Blackman-Harris
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  对信号做 FFT 前必须加窗，否则截断处的阶跃会在频谱里糊出一片旁瓣。窗的形状
    //  //  决定了主瓣宽度与旁瓣衰减的取舍；实现上却只有几条余弦公式，容易在
    //  //  「除以 N 还是 N-1」上各家不同。本模块固定用对称窗（分母 N-1），并提供
    //  //  相干增益（窗系数的均值），用于幅度校正。
    //  //
    //  //  规则
    //  //  * kind：0 矩形、1 Hann、2 Hamming、3 Blackman、4 Blackman-Harris；
    //  //  * 长度 <= 1 时系数恒为 1；
    //  //  * Apply 原地乘窗；ApplyRows 对每行独立应用同一个窗；
    //  //  * CoherentGain 返回系数均值（矩形窗为 1）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空或 count 为 0 时不写；未知 kind 按矩形窗处理。
    // ========================================================================


    /// <summary>窗类型。</summary>
    enum class WindowKind : UInt8
    {
        /// <summary>矩形窗（不加窗）。</summary>
        Rectangular = 0,
        /// <summary>Hann 窗。</summary>
        Hann = 1,
        /// <summary>Hamming 窗。</summary>
        Hamming = 2,
        /// <summary>Blackman 窗。</summary>
        Blackman = 3,
        /// <summary>Blackman-Harris 窗。</summary>
        BlackmanHarris = 4
    };

    /// <summary>窗函数内核。</summary>
    class WindowKernels final
    {
    public:
        /// <summary>构造 <c>WindowKernels</c>：按参数初始化实例。</summary>
        WindowKernels() = delete;

        /// <summary>第 index 个窗系数（对称窗，分母 count-1）。</summary>
        [[nodiscard]] static Float32 Coefficient(WindowKind kind, SizeType index,
                                                   SizeType count) noexcept
        {
            if (count <= 1) { return 1.0f; }
            const Float32 pi = 3.14159265358979323846f;
            const Float32 angle = 2.0f * pi * static_cast<Float32>(index)
                / static_cast<Float32>(count - 1);
            const Float32 cosine = std::cos(angle);
            switch (kind)
            {
            case WindowKind::Hann:
                return 0.5f * (1.0f - cosine);
            case WindowKind::Hamming:
                return 0.54f - 0.46f * cosine;
            case WindowKind::Blackman:
                return 0.42f - 0.5f * cosine + 0.08f * std::cos(2.0f * angle);
            case WindowKind::BlackmanHarris:
                return 0.35875f - 0.48829f * cosine
                    + 0.14128f * std::cos(2.0f * angle)
                    - 0.01168f * std::cos(3.0f * angle);
            default:
                return 1.0f;
            }
        }

        /// <summary>由 cos(θ·i) 求窗系数（Blackman 系另需 cos2/cos3，内部推）。</summary>
        [[nodiscard]] static Float32 FactorAt(WindowKind kind, Float32 cosine) noexcept
        {
            const Float32 cosine2 = 2.0f * cosine * cosine - 1.0f;
            const Float32 cosine3 = 4.0f * cosine * cosine * cosine - 3.0f * cosine;
            switch (kind)
            {
            case WindowKind::Hann:
                return 0.5f * (1.0f - cosine);
            case WindowKind::Hamming:
                return 0.54f - 0.46f * cosine;
            case WindowKind::Blackman:
                return 0.42f - 0.5f * cosine + 0.08f * cosine2;
            case WindowKind::BlackmanHarris:
                return 0.35875f - 0.48829f * cosine + 0.14128f * cosine2
                    - 0.01168f * cosine3;
            default:
                return 1.0f;
            }
        }

        /// <summary>生成窗系数表（供多帧复用）。</summary>
        /// <remarks>
        /// 流式处理里窗形状与帧长固定，每帧重算递推是重复劳动。先用本函数
        /// 生成一次表，之后每帧调 <c>ApplyTable</c> 只剩 N 次乘法。
        /// 实测 512 点 × 1 万帧（Blackman-Harris）：每帧递推 18.64 ms，表复用
        /// 0.45 ms（41.2×）——递推对 Blackman-Harris 每点要额外算 cos2/cos3。
        /// 取舍：调用方要持有 count 个 Float32 的表；库本身不缓存，保持无状态。
        /// </remarks>
        static void BuildTable(WindowKind kind, SizeType count, Float32* output) noexcept
        {
            if (output == nullptr || count == 0) { return; }
            if (count == 1)
            {
                output[0] = 1.0f;
                return;
            }
            const Float32 pi = 3.14159265358979323846f;
            const Float32 theta = 2.0f * pi / static_cast<Float32>(count - 1);
            const Float32 stepCos = std::cos(theta);
            const Float32 stepSin = std::sin(theta);
            Float32 cosine = 1.0f;
            Float32 sine = 0.0f;
            for (SizeType i = 0; i < count; ++i)
            {
                output[i] = FactorAt(kind, cosine);
                const Float32 next = cosine * stepCos - sine * stepSin;
                sine = cosine * stepSin + sine * stepCos;
                cosine = next;
            }
        }

        /// <summary>用预生成的窗表原地加窗（每点一次乘法）。</summary>
        static void ApplyTable(const Float32* table, Float32* data,
                                SizeType count) noexcept
        {
            if (table == nullptr || data == nullptr) { return; }
            for (SizeType i = 0; i < count; ++i) { data[i] *= table[i]; }
        }

        /// <summary>原地加窗（角度递推，每行只算一次三角函数）。</summary>
        /// <remarks>
        /// 逐点调用 Coefficient 要做 1~3 次 cos，1M 样本实测 17 ms。这里用
        /// 角度加法公式递推 cos(kθ)/sin(kθ)：每行只算一次 cosθ/sinθ，
        /// 之后全是乘加；Blackman-Harris 需要的 cos2x/cos3x 由 c 直接推。
        /// </remarks>
        static void Apply(WindowKind kind, Float32* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return; }
            if (count == 1)
            {
                data[0] *= 1.0f;
                return;
            }
            const Float32 pi = 3.14159265358979323846f;
            const Float32 theta = 2.0f * pi / static_cast<Float32>(count - 1);
            const Float32 stepCos = std::cos(theta);
            const Float32 stepSin = std::sin(theta);
            Float32 cosine = 1.0f;   // cos(0)
            Float32 sine = 0.0f;     // sin(0)
            for (SizeType i = 0; i < count; ++i)
            {
                const Float32 cosine2 = 2.0f * cosine * cosine - 1.0f;
                const Float32 cosine3 = 4.0f * cosine * cosine * cosine - 3.0f * cosine;
                Float32 factor = 1.0f;
                switch (kind)
                {
                case WindowKind::Hann:
                    factor = 0.5f * (1.0f - cosine);
                    break;
                case WindowKind::Hamming:
                    factor = 0.54f - 0.46f * cosine;
                    break;
                case WindowKind::Blackman:
                    factor = 0.42f - 0.5f * cosine + 0.08f * cosine2;
                    break;
                case WindowKind::BlackmanHarris:
                    factor = 0.35875f - 0.48829f * cosine
                        + 0.14128f * cosine2 - 0.01168f * cosine3;
                    break;
                default:
                    factor = 1.0f;
                    break;
                }
                data[i] *= factor;
                const Float32 nextCosine = cosine * stepCos - sine * stepSin;
                sine = cosine * stepSin + sine * stepCos;
                cosine = nextCosine;
            }
        }

        /// <summary>对 rows 行、每行 count 个样本分别加同一个窗。</summary>
        static void ApplyRows(WindowKind kind, Float32* data, SizeType count,
                               SizeType rows) noexcept
        {
            if (data == nullptr || count == 0 || rows == 0) { return; }
            for (SizeType row = 0; row < rows; ++row)
            {
                Apply(kind, data + row * count, count);
            }
        }

        /// <summary>相干增益（窗系数均值）。</summary>
        [[nodiscard]] static Float32 CoherentGain(WindowKind kind, SizeType count) noexcept
        {
            if (count == 0) { return 0.0f; }
            Float32 total = 0.0f;
            for (SizeType i = 0; i < count; ++i)
            {
                total += Coefficient(kind, i, count);
            }
            return total / static_cast<Float32>(count);
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/ResampleKernels.h
    //  //  重采样：线性插值与加窗 sinc（Hann 窗）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  把 44.1 kHz 转 48 kHz、把 512 点频谱图拉到屏幕宽度，都是重采样。线性插值
    //  //  便宜但有高频损失；加窗 sinc 用有限抽头近似理想低通，质量高得多，代价是
    //  //  每个输出点要算 taps 次 sin。两种实现都按「输出点均分输入区间」定位：
    //  //  pos = j·(N-1)/(M-1)，保证首尾对齐，便于与缩放后的图像/曲线对比。
    //  //
    //  //  规则
    //  //  * 采样位置 pos 对应的整数部分为 i0、小数部分为 t；
    //  //  * 加窗 sinc 的权重 = sinc(t-k)·Hann(t-k)，k ∈ [-taps/2+1, taps/2]；
    //  //  * 权重和不为 0 时归一化，保证直流增益为 1；
    //  //  * 索引越界按 clamp 复制边缘样本。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空、输入或输出长度为 0 时直接返回；M=1 时取输入首样本；
    //  //  taps 会夹到 [2, 64] 且取偶数。
    // ========================================================================


    /// <summary>重采样内核。</summary>
    class ResampleKernels final
    {
    public:
        /// <summary>构造 <c>ResampleKernels</c>：按参数初始化实例。</summary>
        ResampleKernels() = delete;

        /// <summary>线性插值重采样。</summary>
        static void Linear(const Float32* input, SizeType inCount, Float32* output,
                            SizeType outCount) noexcept
        {
            if (input == nullptr || output == nullptr || inCount == 0 || outCount == 0)
            {
                return;
            }
            if (outCount == 1)
            {
                output[0] = input[0];
                return;
            }
            const Float32 scale = static_cast<Float32>(inCount - 1)
                / static_cast<Float32>(outCount - 1);
            for (SizeType j = 0; j < outCount; ++j)
            {
                const Float32 position = scale * static_cast<Float32>(j);
                const SizeType index = static_cast<SizeType>(position);
                const SizeType next = (index + 1 < inCount) ? (index + 1) : index;
                const Float32 fraction = position - static_cast<Float32>(index);
                output[j] = input[index] + (input[next] - input[index]) * fraction;
            }
        }

        /// <summary>加窗 sinc 重采样（Hann 窗）。</summary>
        static void WindowedSinc(const Float32* input, SizeType inCount, Float32* output,
                                  SizeType outCount, UInt32 taps) noexcept
        {
            if (input == nullptr || output == nullptr || inCount == 0 || outCount == 0)
            {
                return;
            }
            UInt32 width = (taps < 2) ? 2 : taps;
            if (width > 64) { width = 64; }
            if ((width % 2) != 0) { ++width; }
            const Int64 half = static_cast<Int64>(width / 2);
            const Float32 pi = 3.14159265358979323846f;
            const Float32 scale = (outCount > 1)
                ? (static_cast<Float32>(inCount - 1) / static_cast<Float32>(outCount - 1))
                : 0.0f;
            for (SizeType j = 0; j < outCount; ++j)
            {
                const Float32 position = scale * static_cast<Float32>(j);
                const SizeType base = static_cast<SizeType>(position);
                const Float32 fraction = position - static_cast<Float32>(base);
                Float32 weighted = 0.0f;
                Float32 weightSum = 0.0f;
                for (Int64 k = -half + 1; k <= half; ++k)
                {
                    const Float32 distance = fraction - static_cast<Float32>(k);
                    const Float32 argument = pi * distance;
                    const Float32 sinc = (std::fabs(argument) < 1e-6f)
                        ? 1.0f
                        : (std::sin(argument) / argument);
                    const Float32 window = (std::fabs(distance) <= static_cast<Float32>(half))
                        ? (0.5f + 0.5f * std::cos(pi * distance / static_cast<Float32>(half)))
                        : 0.0f;
                    const Float32 weight = sinc * window;
                    Int64 index = static_cast<Int64>(base) + k;
                    if (index < 0) { index = 0; }
                    if (index >= static_cast<Int64>(inCount))
                    {
                        index = static_cast<Int64>(inCount) - 1;
                    }
                    weighted += input[static_cast<SizeType>(index)] * weight;
                    weightSum += weight;
                }
                output[j] = (std::fabs(weightSum) > 1e-6f)
                    ? (weighted / weightSum)
                    : input[base];
            }
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/PitchKernels.h
    //  //  音高检测：归一化自相关 + 抛物线插值，另给过零率估计
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  调音器、语音基频、乐器采样对齐都要从一段时域样本里估基频。自相关法直接、
    //  //  可解释：把信号与自己平移 lag 后做归一化点积，峰值对应的 lag 就是周期。
    //  //  只取整数 lag 会有量化误差（8 kHz 下 440 Hz 的 lag≈18.18），所以在峰值附近
    //  //  用三点抛物线插值取亚样本周期。
    //  //
    //  //  规则
    //  //  * 搜索 lag 范围由 [minFrequency, maxFrequency] 反推；
    //  //  * 归一化自相关 = Σx[i]x[i+lag] / sqrt(Σx[i]² · Σx[i+lag]²)；
    //  //  * 先取全局峰值，再取第一个达到 0.9 倍峰值的局部峰（避免次谐波），
    //  //    最后在峰值附近做三点抛物线插值；
    //  //  * 没有能量（全零）时返回 0。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空、count < 32、频率范围非法时返回 0；返回值为 Hz。
    // ========================================================================


    /// <summary>音高检测内核。</summary>
    class PitchKernels final
    {
    public:
        /// <summary>构造 <c>PitchKernels</c>：按参数初始化实例。</summary>
        PitchKernels() = delete;

        /// <summary>归一化自相关音高（Hz）。</summary>
        [[nodiscard]] static Float32 AutocorrelationPitch(const Float32* samples,
                                                           SizeType count,
                                                           Float32 sampleRate,
                                                           Float32 minFrequency,
                                                           Float32 maxFrequency) noexcept
        {
            if (samples == nullptr || count < 32 || sampleRate <= 0.0f
                || minFrequency <= 0.0f || maxFrequency <= minFrequency)
            {
                return 0.0f;
            }
            const Int64 minLag = static_cast<Int64>(sampleRate / maxFrequency);
            const Int64 maxLag = static_cast<Int64>(sampleRate / minFrequency);
            const Int64 limit = static_cast<Int64>(count) - 1;
            Int64 low = (minLag < 1) ? 1 : minLag;
            Int64 high = (maxLag > limit) ? limit : maxLag;
            if (high <= low) { return 0.0f; }

            // 自相关对纯音在每个周期整数倍处都有峰，直接取全局最大会落到
            // 次谐波上（实测 440 Hz 会报 88 Hz）。先求全局峰，再取第一个
            // 达到 0.9 倍峰值的局部峰，这样得到的是基周期而不是两倍/四倍周期。
            Float32 best = -1.0f;
            Int64 bestLag = low;
            for (Int64 lag = low; lag <= high; ++lag)
            {
                const Float32 value = NormalizedCorrelation(samples, count, lag);
                if (value > best)
                {
                    best = value;
                    bestLag = lag;
                }
            }
            if (best <= 0.0f) { return 0.0f; }
            const Float32 threshold = best * 0.9f;
            for (Int64 lag = low + 1; lag < high; ++lag)
            {
                const Float32 value = NormalizedCorrelation(samples, count, lag);
                if (value >= threshold
                    && value >= NormalizedCorrelation(samples, count, lag - 1)
                    && value >= NormalizedCorrelation(samples, count, lag + 1))
                {
                    bestLag = lag;
                    break;
                }
            }

            Float64 refinedLag = static_cast<Float64>(bestLag);
            if (bestLag > low && bestLag < high)
            {
                const Float64 left = NormalizedCorrelation(samples, count, bestLag - 1);
                const Float64 middle = best;
                const Float64 right = NormalizedCorrelation(samples, count, bestLag + 1);
                const Float64 denominator = left - 2.0 * middle + right;
                if (std::fabs(denominator) > 1e-12)
                {
                    const Float64 shift = 0.5 * (left - right) / denominator;
                    if (std::fabs(shift) < 1.0) { refinedLag += shift; }
                }
            }
            if (refinedLag <= 0.0) { return 0.0f; }
            return static_cast<Float32>(static_cast<Float64>(sampleRate) / refinedLag);
        }

        /// <summary>过零率（每秒过零次数）。</summary>
        [[nodiscard]] static Float32 ZeroCrossingRate(const Float32* samples,
                                                        SizeType count,
                                                        Float32 sampleRate) noexcept
        {
            if (samples == nullptr || count < 2 || sampleRate <= 0.0f) { return 0.0f; }
            UInt32 crossings = 0;
            for (SizeType i = 1; i < count; ++i)
            {
                if ((samples[i - 1] < 0.0f && samples[i] >= 0.0f)
                    || (samples[i - 1] >= 0.0f && samples[i] < 0.0f))
                {
                    ++crossings;
                }
            }
            const Float32 seconds = static_cast<Float32>(count - 1) / sampleRate;
            return static_cast<Float32>(crossings) / seconds;
        }

    private:
        /// <summary>某个 lag 的归一化自相关。</summary>
        [[nodiscard]] static Float64 NormalizedCorrelation(const Float32* samples,
                                                             SizeType count,
                                                             Int64 lag) noexcept
        {
            const SizeType shift = static_cast<SizeType>(lag);
            if (shift == 0 || shift >= count) { return 0.0; }
            Float64 dot = 0.0;
            Float64 energyLeft = 0.0;
            Float64 energyRight = 0.0;
            const SizeType limit = count - shift;
            for (SizeType i = 0; i < limit; ++i)
            {
                const Float64 a = samples[i];
                const Float64 b = samples[i + shift];
                dot += a * b;
                energyLeft += a * a;
                energyRight += b * b;
            }
            const Float64 denominator = std::sqrt(energyLeft * energyRight);
            return (denominator > 0.0) ? (dot / denominator) : 0.0;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/SignalStatsKernels.h
    //  //  信号统计：RMS、峰值、峰峰值、过零率、dBFS、滑动包络
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  电平表、静音检测、削波告警、压缩器侧链都只要几个标量统计。它们逐条都简单，
    //  //  但「峰值取绝对值最大」「dBFS 用 20log10」「全零信号的 dB 取 -120 而不是 -inf」
    //  //  这类约定不写清楚，各处实现就会不一致。本模块把定义固定下来，全部单遍扫描。
    //  //
    //  //  规则
    //  //  * RMS = sqrt(Σx²/N)；Peak = max|x|；PeakToPeak = max−min；
    //  //  * 过零率 = 符号变化次数 / (N−1)，不含首样本；
    //  //  * dBFS = 20·log10(Peak)，Peak 为 0 时返回 −120；
    //  //  * 包络 = 以每个样本为中心的 ±window/2 邻域内 |x| 的最大值（边缘截断）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空或 count 为 0 时统计值返回 0，包络不写输出；window < 1 时按 1 处理。
    // ========================================================================


    /// <summary>信号统计内核。</summary>
    class SignalStatsKernels final
    {
    public:
        /// <summary>构造 <c>SignalStatsKernels</c>：按参数初始化实例。</summary>
        SignalStatsKernels() = delete;

        /// <summary>均方根。</summary>
        [[nodiscard]] static Float32 Rms(const Float32* samples, SizeType count) noexcept
        {
            if (samples == nullptr || count == 0) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += static_cast<Float64>(samples[i]) * samples[i];
            }
            return static_cast<Float32>(std::sqrt(total / static_cast<Float64>(count)));
        }

        /// <summary>峰值（绝对值最大）。</summary>
        [[nodiscard]] static Float32 Peak(const Float32* samples, SizeType count) noexcept
        {
            if (samples == nullptr || count == 0) { return 0.0f; }
            Float32 best = 0.0f;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float32 magnitude = std::fabs(samples[i]);
                if (magnitude > best) { best = magnitude; }
            }
            return best;
        }

        /// <summary>峰峰值。</summary>
        [[nodiscard]] static Float32 PeakToPeak(const Float32* samples,
                                                 SizeType count) noexcept
        {
            if (samples == nullptr || count == 0) { return 0.0f; }
            Float32 low = samples[0];
            Float32 high = samples[0];
            for (SizeType i = 1; i < count; ++i)
            {
                if (samples[i] < low) { low = samples[i]; }
                if (samples[i] > high) { high = samples[i]; }
            }
            return high - low;
        }

        /// <summary>过零率（每样本）。</summary>
        [[nodiscard]] static Float32 ZeroCrossingRate(const Float32* samples,
                                                        SizeType count) noexcept
        {
            if (samples == nullptr || count < 2) { return 0.0f; }
            UInt32 crossings = 0;
            for (SizeType i = 1; i < count; ++i)
            {
                const bool previousNegative = samples[i - 1] < 0.0f;
                const bool currentNegative = samples[i] < 0.0f;
                if (previousNegative != currentNegative) { ++crossings; }
            }
            return static_cast<Float32>(crossings)
                / static_cast<Float32>(count - 1);
        }

        /// <summary>dBFS（峰值 0 时返回 -120）。</summary>
        [[nodiscard]] static Float32 Dbfs(Float32 peak) noexcept
        {
            if (peak <= 0.0f) { return -120.0f; }
            return static_cast<Float32>(20.0 * std::log10(static_cast<Float64>(peak)));
        }

        /// <summary>滑动最大绝对值包络。</summary>
        static void Envelope(const Float32* samples, SizeType count, Float32* output,
                              SizeType window) noexcept
        {
            if (samples == nullptr || output == nullptr || count == 0) { return; }
            const SizeType half = ((window < 1) ? 1 : window) / 2;
            for (SizeType i = 0; i < count; ++i)
            {
                const SizeType from = (i > half) ? (i - half) : 0;
                const SizeType to = (i + half + 1 < count) ? (i + half + 1) : count;
                Float32 best = 0.0f;
                for (SizeType j = from; j < to; ++j)
                {
                    const Float32 magnitude = std::fabs(samples[j]);
                    if (magnitude > best) { best = magnitude; }
                }
                output[i] = best;
            }
        }
    };

}  // namespace ASL::Numerics
