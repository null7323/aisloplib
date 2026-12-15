// ============================================================================
//  第 288 轮：窗函数内核（1 文件 / 5 能力，本体 Numerics）
//  oracle：tools/round288_oracle.py
//  对称窗（分母 count-1）；长度 <= 1 时系数为 1。
// ============================================================================
#include "../ASL/Numerics/WindowKernels.h"

#include <cmath>

void TestRound288()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体288 / 窗系数与加窗对拍");
    for (const auto& c : Wn288Cases)
    {
        const WindowKind kind = static_cast<WindowKind>(c.kind);
        const SizeType count = static_cast<SizeType>(c.count);
        Float32 data[16] = {};
        for (int i = 0; i < c.count; ++i) { data[i] = c.data[i]; }
        for (int i = 0; i < c.count; ++i)
        {
            CHECK(std::fabs(WindowKernels::Coefficient(kind, static_cast<SizeType>(i),
                                                        count) - c.coef[i]) < 0.0005f);
        }
        WindowKernels::Apply(kind, data, count);
        for (int i = 0; i < c.count; ++i)
        {
            CHECK(std::fabs(data[i] - c.applied[i]) < 0.0005f);
        }
        CHECK(std::fabs(WindowKernels::CoherentGain(kind, count) - c.coherentGain)
              < 0.0005f);
    }

    CHECK_SECTION("本体288 / 对称性与空输入");
    {
        // Hann 窗两端为 0，中心为 1
        CHECK(WindowKernels::Coefficient(WindowKind::Hann, 0, 9) == 0.0f);
        CHECK(std::fabs(WindowKernels::Coefficient(WindowKind::Hann, 4, 9) - 1.0f) < 0.0001f);
        CHECK(std::fabs(WindowKernels::Coefficient(WindowKind::Hann, 8, 9)) < 0.0001f);
        // 对称
        CHECK(std::fabs(WindowKernels::Coefficient(WindowKind::Blackman, 1, 9)
                        - WindowKernels::Coefficient(WindowKind::Blackman, 7, 9)) < 0.0001f);
        // 矩形窗恒为 1，相干增益 1
        CHECK(WindowKernels::Coefficient(WindowKind::Rectangular, 3, 16) == 1.0f);
        CHECK(WindowKernels::CoherentGain(WindowKind::Rectangular, 16) == 1.0f);

        // 行应用：两行各 4 个样本
        Float32 rows[8] = {1, 1, 1, 1, 2, 2, 2, 2};
        WindowKernels::ApplyRows(WindowKind::Hann, rows, 4, 2);
        CHECK(rows[0] == 0.0f && std::fabs(rows[1] - 0.75f) < 0.0001f);
        CHECK(rows[4] == 0.0f && std::fabs(rows[5] - 1.5f) < 0.0001f);

        Float32 untouched[4] = {5, 5, 5, 5};
        WindowKernels::Apply(WindowKind::Hann, nullptr, 4);
        WindowKernels::Apply(WindowKind::Hann, untouched, 0);
        CHECK(untouched[0] == 5.0f);
        CHECK(WindowKernels::CoherentGain(WindowKind::Hann, 0) == 0.0f);
    }
}
