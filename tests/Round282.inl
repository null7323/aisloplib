// ============================================================================
//  第 282 轮：归一化内核（1 文件 / 5 能力，本体 Numerics）
//  oracle：tools/round282_oracle.py
//  softmax 必须先减最大值，否则大输入会溢出成 inf。
// ============================================================================
#include "../ASL/Numerics/NormalizationKernels.h"

#include <cmath>

void TestRound282()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体282 / softmax 与 layer norm 对拍");
    for (const auto& c : Nn282Cases)
    {
        const SizeType dims = static_cast<SizeType>(c.dims);
        Float32 softmax[8] = {};
        Float32 normalized[8] = {};
        NormalizationKernels::Softmax(c.input, softmax, dims);
        NormalizationKernels::LayerNorm(c.input, normalized, dims, c.eps,
                                        c.gamma, c.beta);
        for (int i = 0; i < c.dims; ++i)
        {
            CHECK(std::fabs(softmax[i] - c.softmax[i]) < 0.001f);
            CHECK(std::fabs(normalized[i] - c.layerNorm[i]) < 0.001f);
        }
        const Float32 mean = NormalizationKernels::Mean(c.input, dims);
        CHECK(std::fabs(mean - c.mean) < 0.001f);
        CHECK(std::fabs(NormalizationKernels::Variance(c.input, dims, mean) - c.variance)
              < 0.001f);
    }

    CHECK_SECTION("本体282 / 大输入稳定性与空参数");
    {
        // 输入量级 1000：直接 exp 会溢出，先减最大值才稳定
        const Float32 big[4] = {1000.0f, 1001.0f, 999.0f, 1002.0f};
        Float32 out[4] = {};
        NormalizationKernels::Softmax(big, out, 4);
        Float32 sum = 0.0f;
        for (int i = 0; i < 4; ++i)
        {
            CHECK(std::isfinite(out[i]));
            sum += out[i];
        }
        CHECK(std::fabs(sum - 1.0f) < 0.001f);
        CHECK(NormalizationKernels::MaxOf(big, 4) == 1002.0f);

        // 常数输入：方差为 0，靠 eps 防除零
        const Float32 flat[4] = {2, 2, 2, 2};
        Float32 flatOut[4] = {};
        NormalizationKernels::LayerNorm(flat, flatOut, 4, 1e-5f, nullptr, nullptr);
        for (int i = 0; i < 4; ++i) { CHECK(std::fabs(flatOut[i]) < 0.001f); }

        // eps 非法时按 1e-5；空输入不写输出
        Float32 guarded[4] = {9, 9, 9, 9};
        NormalizationKernels::LayerNorm(flat, guarded, 4, -1.0f, nullptr, nullptr);
        NormalizationKernels::Softmax(nullptr, guarded, 4);
        NormalizationKernels::Softmax(flat, guarded, 0);
        CHECK(NormalizationKernels::Mean(nullptr, 4) == 0.0f);
        CHECK(NormalizationKernels::Variance(flat, 0, 0.0f) == 0.0f);
    }
}
