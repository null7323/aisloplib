// ============================================================================
//  第 365 批：Numerics 的 *Kernels.h 按族合并（22 → 3）
//  图像族 6 个、信号族 7 个、线性代数族 8 个；MfccKernels 因依赖 RealFft 单独保留。
//  本测试逐类验证合并后仍可用，并覆盖新增的窗表 API。
// ============================================================================
#include "../ASL/Numerics/ImageKernels.h"
#include "../ASL/Numerics/SignalKernels.h"
#include "../ASL/Numerics/LinearAlgebraKernels.h"

// 转发头必须仍可用
#include "../ASL/Numerics/CannyKernels.h"
#include "../ASL/Numerics/EdgeKernels.h"
#include "../ASL/Numerics/MorphologyKernels.h"
#include "../ASL/Numerics/HistogramKernels.h"
#include "../ASL/Numerics/NoiseKernels.h"
#include "../ASL/Numerics/NormalizationKernels.h"
#include "../ASL/Numerics/DctKernels.h"
#include "../ASL/Numerics/FftKernels.h"
#include "../ASL/Numerics/SpectrumKernels.h"
#include "../ASL/Numerics/WindowKernels.h"
#include "../ASL/Numerics/ResampleKernels.h"
#include "../ASL/Numerics/PitchKernels.h"
#include "../ASL/Numerics/SignalStatsKernels.h"
#include "../ASL/Numerics/MatrixKernels.h"
#include "../ASL/Numerics/MatrixMultiplyKernels.h"
#include "../ASL/Numerics/TransposeKernels.h"
#include "../ASL/Numerics/VectorDistanceKernels.h"
#include "../ASL/Numerics/SparseKernels.h"
#include "../ASL/Numerics/BitPackKernels.h"
#include "../ASL/Numerics/QuantizeKernels.h"
#include "../ASL/Numerics/InterpolationKernels.h"

#include <cmath>
#include <vector>

void TestRound365()
{
    using namespace ::ASL;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体365 / 图像族 6 个内核可用");
    {
        // Histogram
        const Float32 samples[8] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f};
        UInt32 bins[4] = {};
        CHECK(HistogramKernels::BuildHistogram(samples, 8, 1.0f, 8.0f, bins, 4) == 8);
        CHECK(bins[0] + bins[1] + bins[2] + bins[3] == 8);
        CHECK(HistogramKernels::BinCenter(0.0f, 4.0f, 4, 0) == 0.5f);

        // Normalization
        const Float32 vec[4] = {1.0f, 2.0f, 3.0f, 4.0f};
        CHECK(NormalizationKernels::MaxOf(vec, 4) == 4.0f);
        CHECK(std::fabs(NormalizationKernels::Mean(vec, 4) - 2.5f) < 1e-6f);
        CHECK(std::fabs(NormalizationKernels::Variance(vec, 4, 2.5f) - 1.25f) < 1e-6f);
        Float32 softmax[4] = {};
        NormalizationKernels::Softmax(vec, softmax, 4);
        CHECK(std::fabs(softmax[0] + softmax[1] + softmax[2] + softmax[3] - 1.0f) < 1e-5f);

        // Edge：常量图梯度为 0
        constexpr SizeType W = 5, H = 5;
        Float32 gray[W * H] = {};
        for (SizeType i = 0; i < W * H; ++i) { gray[i] = 3.0f; }
        Float32 gx[W * H] = {}, gy[W * H] = {}, mag[W * H] = {};
        EdgeKernels::Sobel(gray, W, H, gx, gy, mag);
        CHECK(std::fabs(gx[W * 2 + 2]) < 1e-6f);
        CHECK(std::fabs(mag[W * 2 + 2]) < 1e-6f);

        // Canny：阈值 + 滞后
        Float32 thinned[W * H] = {};
        thinned[W * 2 + 2] = 10.0f;
        UInt8 states[W * H] = {};
        CannyKernels::DoubleThreshold(thinned, W, H, 1.0f, 5.0f, states);
        CHECK(states[W * 2 + 2] == CannyKernels::Strong);
        CHECK(states[W * 2 + 1] == CannyKernels::Background);
        CannyKernels::Hysteresis(states, W, H);
        CHECK(states[W * 2 + 2] == CannyKernels::Strong);
        UInt8 binary[W * H] = {};
        CannyKernels::ToBinary(states, W, H, binary);
        CHECK(binary[W * 2 + 2] == 255);

        // Morphology：膨胀把孤立点扩成 3×3
        Float32 source[W * H] = {};
        source[W * 2 + 2] = 1.0f;
        Float32 scratch[W * H] = {};
        Float32 dilated[W * H] = {};
        MorphologyKernels::Dilate(source, W, H, 1, dilated, scratch);
        CHECK(dilated[W * 2 + 2] == 1.0f);
        CHECK(dilated[W * 1 + 2] == 1.0f);
        Float32 eroded[W * H] = {};
        MorphologyKernels::Erode(dilated, W, H, 1, eroded, scratch);
        CHECK(eroded[W * 2 + 2] == 1.0f);

        // Noise：确定性 LCG
        CHECK(NoiseKernels::Next(12345u) != 12345u);
        const UInt32 next = NoiseKernels::Next(7u);
        CHECK(NoiseKernels::Next(7u) == next);   // 同种子同结果
        Float32 noise[16] = {};
        CHECK(NoiseKernels::White(42u, noise, 16, 1.0f) != 0u);
        Float32 rms[16] = {};
        for (int i = 0; i < 16; ++i) { rms[i] = 1.0f; }
        NoiseKernels::RmsNormalize(rms, 16, 0.5f);
        CHECK(std::fabs(rms[0] - 0.5f) < 1e-4f);
    }

    CHECK_SECTION("本体365 / 信号族 7 个内核 + 窗表");
    {
        // DCT 往返
        constexpr SizeType L = 16;
        Float32 signal[L] = {};
        for (SizeType i = 0; i < L; ++i) { signal[i] = std::sin(0.3f * i); }
        Float32 spectrum[L] = {}, restored[L] = {};
        CHECK(DctKernels::Forward(signal, L, spectrum));
        CHECK(DctKernels::Inverse(spectrum, L, restored));
        for (SizeType i = 0; i < L; ++i)
        {
            CHECK(std::fabs(restored[i] - signal[i]) < 1e-4f);
        }

        // FFT
        CHECK(FftKernels::IsPowerOfTwo(64));
        CHECK(!FftKernels::IsPowerOfTwo(48));
        CHECK(FftKernels::NextPowerOfTwo(48) == 64);
        Float32 real[8] = {1, 0, 0, 0, 0, 0, 0, 0};
        Float32 imag[8] = {};
        CHECK(FftKernels::Forward(real, imag, 8));
        CHECK(std::fabs(real[0] - 1.0f) < 1e-5f);   // 冲激 → 全 1 实部

        // Spectrum
        const Float32 power[4] = {1.0f, 4.0f, 9.0f, 16.0f};
        CHECK(SpectrumKernels::DominantBin(power, 4) == 3);
        CHECK(std::fabs(SpectrumKernels::BandEnergy(power, 4, 1, 3) - 13.0f) < 1e-6);

        // Window：Coefficient / FactorAt / BuildTable / ApplyTable 一致
        for (int k = 0; k <= 4; ++k)
        {
            const auto kind = static_cast<WindowKind>(k);
            Float32 table[L] = {};
            WindowKernels::BuildTable(kind, L, table);
            Float32 viaApply[L] = {}, viaTable[L] = {};
            for (SizeType i = 0; i < L; ++i)
            {
                viaApply[i] = 1.0f;
                viaTable[i] = 1.0f;
                CHECK(std::fabs(table[i]
                                - WindowKernels::Coefficient(kind, i, L)) < 2e-5f);
            }
            WindowKernels::Apply(kind, viaApply, L);
            WindowKernels::ApplyTable(table, viaTable, L);
            for (SizeType i = 0; i < L; ++i)
            {
                CHECK(std::fabs(viaApply[i] - viaTable[i]) < 1e-6f);
            }
        }
        // Hann 两端为 0、中心为 1
        Float32 hann[9] = {};
        WindowKernels::BuildTable(WindowKind::Hann, 9, hann);
        CHECK(std::fabs(hann[0]) < 1e-6f);
        CHECK(std::fabs(hann[4] - 1.0f) < 1e-6f);
        CHECK(WindowKernels::CoherentGain(WindowKind::Rectangular, 8) > 0.0f);

        // Resample：同长度恒等
        const Float32 source[4] = {1, 2, 3, 4};
        Float32 resampled[4] = {};
        ResampleKernels::Linear(source, 4, resampled, 4);
        for (int i = 0; i < 4; ++i) { CHECK(resampled[i] == source[i]); }
        Float32 sinc[4] = {};
        ResampleKernels::WindowedSinc(source, 4, sinc, 4, 8);

        // Pitch
        Float32 tone[64] = {};
        for (int i = 0; i < 64; ++i) { tone[i] = std::sin(0.4f * i); }
        CHECK(PitchKernels::ZeroCrossingRate(tone, 64, 8000.0f) > 0.0f);
        CHECK(PitchKernels::AutocorrelationPitch(tone, 64, 8000.0f, 50.0f, 2000.0f) >= 0.0f);

        // SignalStats
        const Float32 stats[4] = {1.0f, -2.0f, 3.0f, -4.0f};
        CHECK(SignalStatsKernels::Peak(stats, 4) == 4.0f);
        CHECK(SignalStatsKernels::PeakToPeak(stats, 4) == 7.0f);
        CHECK(std::fabs(SignalStatsKernels::Rms(stats, 4)
                        - std::sqrt(30.0f / 4.0f)) < 1e-5f);
        CHECK(SignalStatsKernels::ZeroCrossingRate(stats, 4) > 0.0f);
        CHECK(SignalStatsKernels::Dbfs(1.0f) == 0.0f);
        Float32 envelope[4] = {};
        SignalStatsKernels::Envelope(stats, 4, envelope, 4);
        CHECK(envelope[3] == 4.0f);
    }

    CHECK_SECTION("本体365 / 线性代数族 8 个内核");
    {
        // 矩阵乘三种实现结果一致
        constexpr SizeType N = 4;
        Float32 a[N * N], b[N * N];
        for (SizeType i = 0; i < N * N; ++i)
        {
            a[i] = static_cast<Float32>(i % 3) + 1.0f;
            b[i] = static_cast<Float32>(i % 5) + 0.5f;
        }
        Float32 naive[N * N] = {}, blocked[N * N] = {}, simd[N * N] = {};
        MatrixKernels::NaiveMultiply(a, b, naive, N, N, N);
        MatrixKernels::BlockedMultiply(a, b, blocked, N, N, N);
        MatrixKernels::SimdMultiply(a, b, simd, N, N, N);
        for (SizeType i = 0; i < N * N; ++i)
        {
            CHECK(std::fabs(naive[i] - blocked[i]) < 1e-4f);
            CHECK(std::fabs(naive[i] - simd[i]) < 1e-4f);
        }
        Float32 tiled[N * N] = {};
        MatrixMultiplyKernels::MultiplyTiled(a, b, tiled, N, N, N);
        for (SizeType i = 0; i < N * N; ++i)
        {
            CHECK(std::fabs(naive[i] - tiled[i]) < 1e-4f);
        }

        // 转置四种实现一致
        Float32 transScalar[N * N] = {}, transSimd[N * N] = {};
        Float32 transBlocked[N * N] = {}, transBlockedSimd[N * N] = {};
        TransposeKernels::Scalar(a, N, N, transScalar);
        TransposeKernels::Blocked(a, N, N, transBlocked);
        TransposeKernels::Simd(a, N, N, transSimd);
        TransposeKernels::BlockedSimd(a, N, N, transBlockedSimd);
        for (SizeType i = 0; i < N * N; ++i)
        {
            CHECK(transScalar[i] == transBlocked[i]);
            CHECK(transScalar[i] == transSimd[i]);
            CHECK(transScalar[i] == transBlockedSimd[i]);
        }

        // 距离
        const Float32 p[3] = {1, 2, 2};
        const Float32 q[3] = {0, 0, 0};
        CHECK(std::fabs(VectorDistanceKernels::SquaredL2(p, q, 3) - 9.0f) < 1e-5f);
        CHECK(std::fabs(VectorDistanceKernels::L1(p, q, 3) - 5.0f) < 1e-5f);
        CHECK(std::fabs(VectorDistanceKernels::Dot(p, q, 3)) < 1e-6f);
        CHECK(std::fabs(VectorDistanceKernels::CosineSimilarity(p, p, 3) - 1.0f) < 1e-5f);

        // 稀疏：2×2 单位阵 SpMV
        const Float64 csrValues[2] = {1.0, 1.0};
        const UInt32 csrColumns[2] = {0, 1};
        const UInt64 rowPointers[3] = {0, 1, 2};
        UInt64 nonZeros = 0;
        CHECK(SparseKernels::NonZeros(rowPointers, 2, nonZeros));
        CHECK(nonZeros == 2);
        const Float64 x[2] = {3.0, 4.0};
        Float64 y[2] = {};
        // Validate 是内部校验（private），外部用 SpMV 的返回值覆盖同一路径
        CHECK(SparseKernels::SpMV(csrValues, csrColumns, rowPointers, 2, 2, x, y));
        CHECK(y[0] == 3.0 && y[1] == 4.0);

        // 位打包
        const UInt32 packSource[4] = {1, 2, 3, 4};
        unsigned char packed[8] = {};
        BitPackKernels::Pack(packSource, 4, 3, packed);
        UInt32 unpacked[4] = {};
        BitPackKernels::Unpack(packed, 4, 3, unpacked);
        for (int i = 0; i < 4; ++i) { CHECK(unpacked[i] == packSource[i]); }
        CHECK(BitPackKernels::PackedBytes(4, 3) == 2);

        // 量化
        const Float32 scale = QuantizeKernels::ComputeScale(-1.0f, 1.0f);
        const Int8 quantized = QuantizeKernels::Quantize(0.5f, scale);
        CHECK(std::fabs(QuantizeKernels::Dequantize(quantized, scale) - 0.5f) < 0.05f);

        // 插值
        CHECK(InterpolationKernels::Lerp(0.0f, 10.0f, 0.25f) == 2.5f);
        const Float32 left[4] = {0, 0, 0, 0};
        const Float32 right[4] = {4, 4, 4, 4};
        Float32 mixed[4] = {};
        InterpolationKernels::LerpArray(left, right, 0.5f, mixed, 4);
        CHECK(mixed[0] == 2.0f);
        CHECK(InterpolationKernels::Smoothstep(0.0f, 1.0f, 0.0f) == 0.0f);
        CHECK(InterpolationKernels::Smoothstep(0.0f, 1.0f, 1.0f) == 1.0f);
    }

    CHECK_SECTION("本体365 / 合并后的边界");
    {
        // 空指针 / 零长度不崩
        UInt32 bins[2] = {};
        CHECK(HistogramKernels::BuildHistogram(nullptr, 8, 0.0f, 1.0f, bins, 2) == 0);
        Float32 table[4] = {9, 9, 9, 9};
        WindowKernels::BuildTable(WindowKind::Hann, 0, table);
        CHECK(table[0] == 9.0f);   // count 为 0 不写
        WindowKernels::ApplyTable(nullptr, table, 4);
        CHECK(table[0] == 9.0f);
        CHECK(DctKernels::Forward(nullptr, 8, table) == false);
        CHECK(!FftKernels::Forward(nullptr, table, 8));
        Float32 identity[4] = {1, 2, 3, 4};
        ResampleKernels::Linear(nullptr, 4, identity, 4);
        CHECK(identity[0] == 1.0f);
    }
}
