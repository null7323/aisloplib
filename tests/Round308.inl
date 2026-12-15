// ============================================================================
//  第 308 轮：Canny 双阈值 + 滞后连接（1 文件 / 3 能力，本体 Numerics）
//  oracle：tools/round308_oracle.py
//  三态：0 背景、1 弱边、2 强边；弱边经 8 邻域与强边连通则升级。
// ============================================================================
#include "../ASL/Numerics/CannyKernels.h"

void TestRound308()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体308 / 双阈值与滞后对拍");
    for (const auto& c : Cn308Cases)
    {
        const SizeType width = static_cast<SizeType>(c.width);
        const SizeType height = static_cast<SizeType>(c.height);
        UInt8 states[36] = {};
        UInt8 binary[36] = {};
        CannyKernels::DoubleThreshold(c.thinned, width, height, c.low, c.high, states);
        for (SizeType i = 0; i < width * height; ++i)
        {
            CHECK(states[i] == c.edges[i]);
        }
        CannyKernels::Hysteresis(states, width, height);
        for (SizeType i = 0; i < width * height; ++i)
        {
            CHECK(states[i] == c.final[i]);
        }
        CannyKernels::ToBinary(states, width, height, binary);
        for (SizeType i = 0; i < width * height; ++i)
        {
            CHECK(binary[i] == ((c.final[i] == CannyKernels::Strong) ? 255 : 0));
        }
    }

    CHECK_SECTION("本体308 / 孤立弱边、连通弱边与空输入");
    {
        // 孤立弱边被丢弃；与强边相邻的弱边保留
        const Float32 values[9] = {0, 0, 0,
                                    0, 10, 40,
                                    0, 0, 0};
        UInt8 states[9] = {};
        UInt8 binary[9] = {};
        CannyKernels::DoubleThreshold(values, 3, 3, 5.0f, 20.0f, states);
        CHECK(states[4] == CannyKernels::Weak);
        CHECK(states[5] == CannyKernels::Strong);
        CannyKernels::Hysteresis(states, 3, 3);
        CHECK(states[4] == CannyKernels::Strong);   // 对角相邻也算连通
        CHECK(states[5] == CannyKernels::Strong);
        CannyKernels::ToBinary(states, 3, 3, binary);
        CHECK(binary[4] == 255 && binary[5] == 255 && binary[0] == 0);

        const Float32 isolated[9] = {0, 0, 0,
                                     0, 10, 0,
                                     0, 0, 0};
        CannyKernels::DoubleThreshold(isolated, 3, 3, 5.0f, 20.0f, states);
        CannyKernels::Hysteresis(states, 3, 3);
        CHECK(states[4] == CannyKernels::Weak);    // 没有强边 → 保持弱边
        CannyKernels::ToBinary(states, 3, 3, binary);
        CHECK(binary[4] == 0);

        // low > high 时钳到 high；空输入不写
        const Float32 flat[4] = {5, 10, 15, 20};
        UInt8 untouched[4] = {9, 9, 9, 9};
        CannyKernels::DoubleThreshold(flat, 2, 2, 50.0f, 10.0f, states);
        // low 被钳到 high(10)：只有 5 是背景，其余都 >= high，全是强边
        CHECK(states[0] == CannyKernels::Background);
        for (int i = 1; i < 4; ++i) { CHECK(states[i] == CannyKernels::Strong); }
        CannyKernels::DoubleThreshold(nullptr, 2, 2, 1.0f, 2.0f, untouched);
        CannyKernels::Hysteresis(nullptr, 2, 2);
        CannyKernels::ToBinary(nullptr, 2, 2, untouched);
        for (int i = 0; i < 4; ++i) { CHECK(untouched[i] == 9); }
    }
}
