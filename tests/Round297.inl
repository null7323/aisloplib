// ============================================================================
//  第 297 轮：MFCC（1 文件 / 3 能力，本体 Numerics）
//  oracle：tools/round297_oracle.py
//  串起 Hann 窗、实数 FFT、梅尔带、log、DCT 与一阶差分。
// ============================================================================
#include "../ASL/Numerics/MfccKernels.h"

#include <cmath>
#include <vector>

void TestRound297()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体297 / MFCC 与差分对拍");
    for (const auto& c : Mfcc297Cases)
    {
        MfccConfig config;
        config.SampleRate = c.sampleRate;
        config.FrameLength = static_cast<SizeType>(c.frameLength);
        config.HopLength = static_cast<SizeType>(c.hopLength);
        config.FilterCount = static_cast<SizeType>(c.filters);
        config.CepstralCount = static_cast<SizeType>(c.cepstra);
        config.LowHz = c.lowHz;
        config.HighHz = c.highHz;

        const SizeType frames = MfccKernels::FrameCount(static_cast<SizeType>(c.count),
                                                         config);
        CHECK(frames > 0);
        std::vector<Float32> features(frames * config.CepstralCount);
        std::vector<Float32> deltas(frames * config.CepstralCount);
        std::vector<Float32> scratch(MfccKernels::RequiredScratch(config));
        CHECK(MfccKernels::Compute(c.samples, static_cast<SizeType>(c.count), config,
                                    features.data(), scratch.data(), scratch.size()));
        MfccKernels::Deltas(features.data(), frames, config.CepstralCount, 2,
                             deltas.data());
        for (SizeType i = 0; i < features.size(); ++i)
        {
            CHECK(std::fabs(features[i] - c.features[i]) < 0.02f);
            CHECK(std::fabs(deltas[i] - c.deltas[i]) < 0.02f);
        }
    }

    CHECK_SECTION("本体297 / 参数校验与帧数");
    {
        MfccConfig config;
        config.FrameLength = 64;
        config.HopLength = 32;
        CHECK(MfccKernels::FrameCount(128, config) == 3);
        CHECK(MfccKernels::FrameCount(63, config) == 0);
        CHECK(MfccKernels::RequiredScratch(config) > 0);

        const Float32 samples[64] = {};
        Float32 output[8] = {};
        Float32 scratch[1024] = {};
        // 倒谱系数多于滤波器数 → 拒绝
        MfccConfig bad = config;
        bad.CepstralCount = 40;
        bad.FilterCount = 8;
        CHECK(!MfccKernels::Compute(samples, 64, bad, output, scratch, 1024));
        // scratch 不足 → 拒绝
        CHECK(!MfccKernels::Compute(samples, 64, config, output, scratch, 8));
        CHECK(!MfccKernels::Compute(nullptr, 64, config, output, scratch, 1024));
        CHECK(!MfccKernels::Compute(samples, 64, config, nullptr, scratch, 1024));

        // 全零输入的倒谱应为有限值（log 下限保护）
        MfccConfig tiny;
        tiny.FrameLength = 64;
        tiny.HopLength = 32;
        tiny.FilterCount = 4;
        tiny.CepstralCount = 2;
        std::vector<Float32> features(3 * 2);
        std::vector<Float32> workspace(MfccKernels::RequiredScratch(tiny));
        CHECK(MfccKernels::Compute(samples, 64, tiny, features.data(),
                                    workspace.data(), workspace.size()));
        for (SizeType i = 0; i < features.size(); ++i)
        {
            CHECK(std::isfinite(features[i]));
        }
        MfccKernels::Deltas(nullptr, 3, 2, 2, features.data());
        MfccKernels::Deltas(features.data(), 0, 2, 2, features.data());
    }
}
