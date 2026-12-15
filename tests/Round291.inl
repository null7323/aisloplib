// ============================================================================
//  第 291 轮：音高检测（1 文件 / 2 能力，本体 Numerics）
//  oracle：tools/round291_oracle.py
//  纯音的自相关在每个周期倍数处都有峰，必须先选基周期（0.9 倍阈值）。
// ============================================================================
#include "../ASL/Numerics/PitchKernels.h"

#include <cmath>

void TestRound291()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体291 / 音高对拍与精度");
    for (const auto& c : Pt291Cases)
    {
        const Float32 detected = PitchKernels::AutocorrelationPitch(
            c.samples, static_cast<SizeType>(c.count), c.sampleRate,
            c.minHz, c.maxHz);
        CHECK(std::fabs(detected - c.detected) < 0.5f);
        // 与真值比：正弦信号应当落在 2% 以内
        CHECK(std::fabs(detected - c.trueHz) / c.trueHz < 0.02f);
    }

    CHECK_SECTION("本体291 / 过零率与非法输入");
    {
        // 8 个样本交替符号 → 每样本一次过零，8 kHz 下即 8000 次/秒
        const Float32 alternating[8] = {1, -1, 1, -1, 1, -1, 1, -1};
        CHECK(std::fabs(PitchKernels::ZeroCrossingRate(alternating, 8, 8000.0f) - 8000.0f)
              < 1.0f);
        const Float32 silence[32] = {};
        CHECK(PitchKernels::AutocorrelationPitch(silence, 32, 8000.0f, 80.0f, 2000.0f)
              == 0.0f);
        CHECK(PitchKernels::AutocorrelationPitch(nullptr, 32, 8000.0f, 80.0f, 2000.0f)
              == 0.0f);
        CHECK(PitchKernels::AutocorrelationPitch(alternating, 8, 8000.0f, 80.0f, 2000.0f)
              == 0.0f);   // count < 32
        CHECK(PitchKernels::AutocorrelationPitch(alternating, 32, 0.0f, 80.0f, 2000.0f)
              == 0.0f);
        CHECK(PitchKernels::ZeroCrossingRate(nullptr, 8, 8000.0f) == 0.0f);
        CHECK(PitchKernels::ZeroCrossingRate(alternating, 8, 0.0f) == 0.0f);
    }
}
