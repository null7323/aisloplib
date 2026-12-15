// ============================================================================
//  第 294 轮：DCT（1 文件 / 2 能力，本体 Numerics）
//  oracle：tools/round294_oracle.py
//  正交归一化：正变换后再逆变换精确还原。
// ============================================================================
#include "../ASL/Numerics/DctKernels.h"

#include <cmath>

void TestRound294()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体294 / DCT 与逆变换对拍");
    for (const auto& c : Dc294Cases)
    {
        const SizeType count = static_cast<SizeType>(c.n);
        Float32 transformed[16] = {};
        Float32 restored[16] = {};
        CHECK(DctKernels::Forward(c.input, count, transformed));
        for (int k = 0; k < c.n; ++k)
        {
            CHECK(std::fabs(transformed[k] - c.dct[k]) < 0.001f);
        }
        CHECK(DctKernels::Inverse(transformed, count, restored));
        for (int i = 0; i < c.n; ++i)
        {
            CHECK(std::fabs(restored[i] - c.input[i]) < 0.001f);
        }
    }

    CHECK_SECTION("本体294 / 能量守恒与非法输入");
    {
        const Float32 data[4] = {1, 2, 3, 4};
        Float32 transformed[4] = {};
        CHECK(DctKernels::Forward(data, 4, transformed));
        // 正交变换保持能量
        Float32 inputEnergy = 0.0f;
        Float32 outputEnergy = 0.0f;
        for (int i = 0; i < 4; ++i)
        {
            inputEnergy += data[i] * data[i];
            outputEnergy += transformed[i] * transformed[i];
        }
        CHECK(std::fabs(inputEnergy - outputEnergy) < 0.001f);

        // 常数信号的 DC 系数 = 常数 × √N
        const Float32 constant[4] = {2, 2, 2, 2};
        CHECK(DctKernels::Forward(constant, 4, transformed));
        CHECK(std::fabs(transformed[0] - 4.0f) < 0.001f);
        for (int k = 1; k < 4; ++k) { CHECK(std::fabs(transformed[k]) < 0.001f); }

        Float32 untouched[4] = {9, 9, 9, 9};
        CHECK(!DctKernels::Forward(nullptr, 4, untouched));
        CHECK(!DctKernels::Forward(data, 0, untouched));
        CHECK(!DctKernels::Inverse(data, 4, nullptr));
        for (int i = 0; i < 4; ++i) { CHECK(untouched[i] == 9.0f); }
    }
}
