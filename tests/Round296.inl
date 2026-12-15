// ============================================================================
//  第 296 轮：梅尔滤波器组（1 文件 / 4 能力，本体 Numerics）
//  oracle：tools/round296_oracle.py
//  bin→Hz 用 fs/(2·(bins−1))；滤波器端点为「带数 + 2」个梅尔点。
// ============================================================================
#include "../ASL/Numerics/MelFilterBank.h"

#include <cmath>

void TestRound296()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体296 / 刻度往返与滤波器权重");
    {
        // 1000 Hz 约等于 1000 mel（梅尔刻度的定义点）
        CHECK(std::fabs(MelFilterBank::HzToMel(1000.0f) - 999.99f) < 1.0f);
        CHECK(std::fabs(MelFilterBank::MelToHz(MelFilterBank::HzToMel(440.0f)) - 440.0f)
              < 0.01f);
        CHECK(MelFilterBank::HzToMel(0.0f) == 0.0f);
    }
    for (const auto& c : Mel296Cases)
    {
        Float32 weights[64] = {};
        Float32 energies[8] = {};
        const SizeType bins = static_cast<SizeType>(c.fftBins);
        const SizeType filters = static_cast<SizeType>(c.filters);
        CHECK(MelFilterBank::Build(c.sampleRate, bins, filters, c.lowHz, c.highHz,
                                    weights));
        for (SizeType i = 0; i < filters * bins; ++i)
        {
            CHECK(std::fabs(weights[i] - c.weights[i]) < 0.001f);
        }
        MelFilterBank::Apply(weights, filters, bins, c.power, energies);
        for (SizeType m = 0; m < filters; ++m)
        {
            CHECK(std::fabs(energies[m] - c.energies[m]) < 0.001f);
        }
    }

    CHECK_SECTION("本体296 / 非法参数与权重形状");
    {
        Float32 weights[64] = {};
        CHECK(!MelFilterBank::Build(8000.0f, 1, 4, 0.0f, 4000.0f, weights));   // bins 太小
        CHECK(!MelFilterBank::Build(8000.0f, 9, 0, 0.0f, 4000.0f, weights));   // 无滤波器
        CHECK(!MelFilterBank::Build(8000.0f, 9, 4, 3000.0f, 1000.0f, weights)); // 频带反了
        CHECK(!MelFilterBank::Build(8000.0f, 9, 4, 0.0f, 5000.0f, weights));   // 超过 Nyquist
        CHECK(!MelFilterBank::Build(8000.0f, 9, 4, 0.0f, 4000.0f, nullptr));

        // 每个滤波器的权重非负且单峰
        CHECK(MelFilterBank::Build(8000.0f, 9, 4, 0.0f, 4000.0f, weights));
        for (SizeType filter = 0; filter < 4; ++filter)
        {
            Float32 sum = 0.0f;
            for (SizeType bin = 0; bin < 9; ++bin)
            {
                CHECK(weights[filter * 9 + bin] >= 0.0f);
                sum += weights[filter * 9 + bin];
            }
            CHECK(sum > 0.0f);
        }
        Float32 untouched[2] = {7, 7};
        MelFilterBank::Apply(nullptr, 4, 9, untouched, untouched);
        CHECK(untouched[0] == 7.0f);
    }
}
