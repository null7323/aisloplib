// ============================================================================
//  第 300 轮：特征缩放（1 文件 / 4 能力，本体 Numerics）
//  oracle：tools/round300_oracle.py
//  按维统计；方差或极差为 0 时输出 0。
// ============================================================================
#include "../ASL/Numerics/FeatureScaler.h"

#include <cmath>

void TestRound300()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体300 / 标准化与归一化对拍");
    for (const auto& c : Fs300Cases)
    {
        FeatureScaler scaler;
        const ScalingMode mode = static_cast<ScalingMode>(c.mode);
        CHECK(scaler.Fit(mode, c.data, static_cast<SizeType>(c.rows),
                          static_cast<SizeType>(c.dims)));
        Float32 transformed[24] = {};
        Float32 restored[24] = {};
        scaler.Transform(c.data, static_cast<SizeType>(c.rows), transformed);
        const Float32* expected = (c.mode == 0) ? c.standardized : c.minmax;
        for (int i = 0; i < c.rows * c.dims; ++i)
        {
            CHECK(std::fabs(transformed[i] - expected[i]) < 0.001f);
        }
        scaler.InverseTransform(transformed, static_cast<SizeType>(c.rows), restored);
        for (int i = 0; i < c.rows * c.dims; ++i)
        {
            CHECK(std::fabs(restored[i] - c.restored[i]) < 0.002f);
        }
    }

    CHECK_SECTION("本体300 / 常量维、非法输入与统计量");
    {
        // 某维为常数：标准差与极差都是 0，输出 0
        const Float32 constant[4] = {5, 1, 5, 2};
        FeatureScaler standard;
        CHECK(standard.Fit(ScalingMode::Standard, constant, 2, 2));
        Float32 output[4] = {};
        standard.Transform(constant, 2, output);
        CHECK(output[0] == 0.0f && std::fabs(output[2]) < 0.0001f);
        CHECK(standard.Center(0) == 5.0);
        CHECK(standard.Scale(0) == 0.0);

        FeatureScaler minmax;
        CHECK(minmax.Fit(ScalingMode::MinMax, constant, 2, 2));
        minmax.Transform(constant, 2, output);
        CHECK(output[0] == 0.0f && output[2] == 0.0f);

        // 非法输入
        FeatureScaler scaler;
        CHECK(!scaler.Fit(ScalingMode::Standard, nullptr, 2, 2));
        CHECK(!scaler.Fit(ScalingMode::Standard, constant, 0, 2));
        CHECK(!scaler.Fit(ScalingMode::Standard, constant, 2, 0));
        CHECK(!scaler.Fit(ScalingMode::Standard, constant, 2,
                           FeatureScaler::MaximumDims + 1));
        CHECK(scaler.Dims() == 0);
        CHECK(scaler.Center(0) == 0.0);
        CHECK(scaler.Scale(99) == 0.0);
        Float32 untouched[2] = {7, 7};
        scaler.Transform(constant, 2, untouched);
        scaler.InverseTransform(constant, 2, untouched);
        CHECK(untouched[0] == 7.0f);
    }
}
