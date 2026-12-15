// ============================================================================
//  第 292 轮：重采样（1 文件 / 2 能力，本体 Numerics）
//  oracle：tools/round292_oracle.py
//  线性与加窗 sinc；sinc 权重和归一化保证直流增益为 1。
// ============================================================================
#include "../ASL/Numerics/ResampleKernels.h"

#include <cmath>

void TestRound292()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体292 / 两种重采样对拍");
    for (const auto& c : Rs292Cases)
    {
        const SizeType inCount = static_cast<SizeType>(c.inCount);
        const SizeType outCount = static_cast<SizeType>(c.outCount);
        Float32 linear[32] = {};
        Float32 sinc[32] = {};
        ResampleKernels::Linear(c.input, inCount, linear, outCount);
        ResampleKernels::WindowedSinc(c.input, inCount, sinc, outCount,
                                       static_cast<UInt32>(c.taps));
        for (int j = 0; j < c.outCount; ++j)
        {
            CHECK(std::fabs(linear[j] - c.linear[j]) < 0.001f);
            CHECK(std::fabs(sinc[j] - c.sinc[j]) < 0.001f);
        }
    }

    CHECK_SECTION("本体292 / 恒等重采样与边界");
    {
        const Float32 data[4] = {1.0f, 2.0f, 3.0f, 4.0f};
        Float32 same[4] = {};
        ResampleKernels::Linear(data, 4, same, 4);
        for (int i = 0; i < 4; ++i) { CHECK(std::fabs(same[i] - data[i]) < 0.0001f); }

        // 输出 1 点取首样本
        Float32 single[1] = {};
        ResampleKernels::Linear(data, 4, single, 1);
        CHECK(single[0] == 1.0f);
        ResampleKernels::WindowedSinc(data, 4, single, 1, 4);
        CHECK(single[0] == 1.0f);

        // 上采样后首尾保持
        Float32 up[8] = {};
        ResampleKernels::Linear(data, 4, up, 8);
        CHECK(std::fabs(up[0] - 1.0f) < 0.0001f);
        CHECK(std::fabs(up[7] - 4.0f) < 0.0001f);

        // 空指针与零长度
        Float32 untouched[4] = {9, 9, 9, 9};
        ResampleKernels::Linear(nullptr, 4, untouched, 4);
        ResampleKernels::Linear(data, 0, untouched, 4);
        ResampleKernels::WindowedSinc(data, 4, untouched, 0, 4);
        for (int i = 0; i < 4; ++i) { CHECK(untouched[i] == 9.0f); }
    }
}
