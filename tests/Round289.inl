// ============================================================================
//  第 289 轮：频谱分析内核（1 文件 / 6 能力，本体 Numerics）
//  oracle：tools/round289_oracle.py
//  频带为 [low, high)；累加用 Float64。
// ============================================================================
#include "../ASL/Numerics/SpectrumKernels.h"

#include <cmath>

void TestRound289()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体289 / 频谱统计对拍");
    for (const auto& c : Sp289Cases)
    {
        const SizeType bins = static_cast<SizeType>(c.bins);
        Float32 power[16] = {};
        SpectrumKernels::PowerSpectrum(c.re, c.im, power, bins);
        for (int i = 0; i < c.bins; ++i)
        {
            CHECK(std::fabs(power[i] - c.power[i]) < 0.001f);
        }
        CHECK(static_cast<int>(SpectrumKernels::DominantBin(power, bins)) == c.dominant);
        CHECK(std::fabs(static_cast<Float32>(SpectrumKernels::BandEnergy(
                  power, bins, static_cast<SizeType>(c.low),
                  static_cast<SizeType>(c.high))) - c.band) < 0.01f);
        CHECK(std::fabs(static_cast<Float32>(SpectrumKernels::SpectralCentroid(power, bins))
              - c.centroid) < 0.01f);
        CHECK(static_cast<int>(SpectrumKernels::RolloffBin(power, bins, c.fraction))
              == c.rolloff);
    }

    CHECK_SECTION("本体289 / 全零谱与越界");
    {
        const Float32 zeros[4] = {0, 0, 0, 0};
        CHECK(SpectrumKernels::DominantBin(zeros, 4) == 0);
        CHECK(SpectrumKernels::SpectralCentroid(zeros, 4) == 0.0);
        CHECK(SpectrumKernels::BandEnergy(zeros, 4, 0, 4) == 0.0);
        CHECK(SpectrumKernels::RolloffBin(zeros, 4, 0.85f) == 0);
        CHECK(SpectrumKernels::RolloffBin(zeros, 4, 0.0f) == 0);

        const Float32 ramp[4] = {1, 1, 1, 1};
        CHECK(SpectrumKernels::BandEnergy(ramp, 4, 2, 9) == 2.0);
        CHECK(SpectrumKernels::BandEnergy(ramp, 4, 3, 3) == 0.0);
        CHECK(SpectrumKernels::BandEnergy(ramp, 4, 9, 9) == 0.0);
        CHECK(SpectrumKernels::BandEnergy(nullptr, 4, 0, 4) == 0.0);
        CHECK(SpectrumKernels::DominantBin(nullptr, 4) == 0);
        CHECK(SpectrumKernels::RolloffBin(nullptr, 4, 0.5f) == 0);

        Float32 output[4] = {9, 9, 9, 9};
        SpectrumKernels::PowerSpectrum(nullptr, nullptr, output, 4);
        for (int i = 0; i < 4; ++i) { CHECK(output[i] == 9.0f); }
    }
}
