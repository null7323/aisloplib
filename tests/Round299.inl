// ============================================================================
//  第 299 轮：噪声生成（1 文件 / 5 能力，本体 Numerics）
//  oracle：tools/round299_oracle.py
//  xorshift32 序列只由种子决定，跨平台一致。
// ============================================================================
#include "../ASL/Numerics/NoiseKernels.h"

#include <cmath>

void TestRound299()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体299 / 白噪声与粉噪声对拍");
    for (const auto& c : Nz299Cases)
    {
        Float32 white[16] = {};
        Float32 pink[16] = {};
        (void)NoiseKernels::White(c.seed, white, static_cast<SizeType>(c.count), c.amplitude);
        (void)NoiseKernels::Pink(c.seed, pink, static_cast<SizeType>(c.count), c.amplitude);
        for (int i = 0; i < c.count; ++i)
        {
            CHECK(std::fabs(white[i] - c.white[i]) < 0.0005f);
            CHECK(std::fabs(pink[i] - c.pink[i]) < 0.0005f);
        }
        Float32 normalized[16] = {};
        for (int i = 0; i < c.count; ++i) { normalized[i] = white[i]; }
        NoiseKernels::RmsNormalize(normalized, static_cast<SizeType>(c.count), 1.0f);
        for (int i = 0; i < c.count; ++i)
        {
            CHECK(std::fabs(normalized[i] - c.normalized[i]) < 0.002f);
        }
        CHECK(std::fabs(c.rmsAfter - 1.0f) < 0.01f);
    }

    CHECK_SECTION("本体299 / 可复现、零状态与边界");
    {
        Float32 first[8] = {};
        Float32 second[8] = {};
        (void)NoiseKernels::White(12345u, first, 8, 1.0f);
        (void)NoiseKernels::White(12345u, second, 8, 1.0f);
        for (int i = 0; i < 8; ++i) { CHECK(first[i] == second[i]); }

        // 不同种子应给出不同序列
        Float32 other[8] = {};
        (void)NoiseKernels::White(54321u, other, 8, 1.0f);
        bool differs = false;
        for (int i = 0; i < 8; ++i) { if (first[i] != other[i]) { differs = true; } }
        CHECK(differs);

        // 种子 0 会被替换，不应产生全零
        Float32 zeroSeed[8] = {};
        (void)NoiseKernels::White(0u, zeroSeed, 8, 1.0f);
        Float32 total = 0.0f;
        for (int i = 0; i < 8; ++i) { total += std::fabs(zeroSeed[i]); }
        CHECK(total > 0.0f);

        // 幅度为 0 → 全零；空指针与零长度不写
        Float32 silent[8] = {9, 9, 9, 9, 9, 9, 9, 9};
        (void)NoiseKernels::White(1u, silent, 8, 0.0f);
        for (int i = 0; i < 8; ++i) { CHECK(silent[i] == 0.0f); }
        Float32 untouched[2] = {7, 7};
        (void)NoiseKernels::White(1u, nullptr, 4, 1.0f);
        (void)NoiseKernels::Pink(1u, untouched, 0, 1.0f);
        CHECK(untouched[0] == 7.0f);

        // 全零信号归一化不改变数据（避免除零）
        Float32 zeros[4] = {};
        NoiseKernels::RmsNormalize(zeros, 4, 1.0f);
        for (int i = 0; i < 4; ++i) { CHECK(zeros[i] == 0.0f); }
    }
}
