// ============================================================================
//  第 293 轮：信号统计（1 文件 / 6 能力，本体 Numerics）
//  oracle：tools/round293_oracle.py
//  全零信号的 dBFS 取 -120，不返回 -inf。
// ============================================================================
#include "../ASL/Numerics/SignalStatsKernels.h"

#include <cmath>

void TestRound293()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体293 / 统计量对拍");
    for (const auto& c : Sg293Cases)
    {
        const SizeType count = static_cast<SizeType>(c.count);
        CHECK(std::fabs(SignalStatsKernels::Rms(c.samples, count) - c.rms) < 0.001f);
        CHECK(std::fabs(SignalStatsKernels::Peak(c.samples, count) - c.peak) < 0.001f);
        CHECK(std::fabs(SignalStatsKernels::PeakToPeak(c.samples, count) - c.peakToPeak)
              < 0.001f);
        CHECK(std::fabs(SignalStatsKernels::ZeroCrossingRate(c.samples, count) - c.zcr)
              < 0.001f);
        CHECK(std::fabs(SignalStatsKernels::Dbfs(c.peak) - c.dbfs) < 0.01f);
        Float32 envelope[16] = {};
        SignalStatsKernels::Envelope(c.samples, count, envelope,
                                      static_cast<SizeType>(c.window));
        for (int i = 0; i < c.count; ++i)
        {
            CHECK(std::fabs(envelope[i] - c.envelope[i]) < 0.001f);
        }
    }

    CHECK_SECTION("本体293 / 全零、单样本与空指针");
    {
        const Float32 zeros[4] = {0, 0, 0, 0};
        CHECK(SignalStatsKernels::Rms(zeros, 4) == 0.0f);
        CHECK(SignalStatsKernels::Peak(zeros, 4) == 0.0f);
        CHECK(SignalStatsKernels::Dbfs(0.0f) == -120.0f);
        CHECK(SignalStatsKernels::Dbfs(1.0f) == 0.0f);
        CHECK(std::fabs(SignalStatsKernels::Dbfs(0.5f) - (-6.0206f)) < 0.001f);
        CHECK(SignalStatsKernels::ZeroCrossingRate(zeros, 4) == 0.0f);

        const Float32 single[1] = {0.5f};
        CHECK(SignalStatsKernels::PeakToPeak(single, 1) == 0.0f);
        CHECK(SignalStatsKernels::Rms(single, 1) == 0.5f);

        CHECK(SignalStatsKernels::Rms(nullptr, 4) == 0.0f);
        CHECK(SignalStatsKernels::Peak(nullptr, 4) == 0.0f);
        // 空指针不写输出
        Float32 untouched[4] = {7, 7, 7, 7};
        SignalStatsKernels::Envelope(nullptr, 4, untouched, 2);
        for (int i = 0; i < 4; ++i) { CHECK(untouched[i] == 7.0f); }

        // window 为 0 时按 1 处理（邻域只有自己），全零信号包络即为 0
        Float32 zeroWindow[4] = {7, 7, 7, 7};
        SignalStatsKernels::Envelope(zeros, 4, zeroWindow, 0);
        for (int i = 0; i < 4; ++i) { CHECK(zeroWindow[i] == 0.0f); }
    }
}
