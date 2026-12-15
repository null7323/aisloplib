// ============================================================================
//  第 285 轮：插值内核（1 文件 / 5 能力，本体 Numerics）
//  oracle：tools/round285_oracle.py
//  Lerp 允许外插；Smoothstep 夹到 [0,1]；Bilinear 边缘 clamp。
// ============================================================================
#include "../ASL/Numerics/InterpolationKernels.h"

#include <cmath>

void TestRound285()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体285 / 插值对拍");
    for (const auto& c : Ip285Cases)
    {
        Float32 lerped[8] = {};
        InterpolationKernels::LerpArray(c.ax, c.bx, c.t, lerped, 8);
        for (int i = 0; i < 8; ++i)
        {
            CHECK(std::fabs(lerped[i] - c.lerped[i]) < 0.0002f);
        }
        CHECK(std::fabs(InterpolationKernels::Bilinear(
                  c.image, static_cast<SizeType>(c.width),
                  static_cast<SizeType>(c.height), c.sampleX, c.sampleY)
              - c.bilinear) < 0.0005f);
        CHECK(std::fabs(InterpolationKernels::CatmullRom(
                  c.p[0], c.p[1], c.p[2], c.p[3], c.cubicT) - c.cubic) < 0.0005f);
        CHECK(std::fabs(InterpolationKernels::Smoothstep(0.0f, 1.0f, c.smoothX)
              - c.smooth) < 0.0005f);
    }

    CHECK_SECTION("本体285 / 边界语义");
    {
        // Lerp 外插
        CHECK(InterpolationKernels::Lerp(0.0f, 10.0f, 2.0f) == 20.0f);
        CHECK(InterpolationKernels::Lerp(2.0f, 4.0f, 0.0f) == 2.0f);
        CHECK(InterpolationKernels::Lerp(2.0f, 4.0f, 1.0f) == 4.0f);

        // Smoothstep 夹取与退化
        CHECK(InterpolationKernels::Smoothstep(0.0f, 1.0f, -5.0f) == 0.0f);
        CHECK(InterpolationKernels::Smoothstep(0.0f, 1.0f, 5.0f) == 1.0f);
        CHECK(InterpolationKernels::Smoothstep(0.0f, 1.0f, 0.5f) == 0.5f);
        CHECK(InterpolationKernels::Smoothstep(2.0f, 2.0f, 1.0f) == 0.0f);

        // 采样坐标越界 → 边缘复制
        const Float32 image[4] = {1, 2, 3, 4};
        CHECK(InterpolationKernels::Bilinear(image, 2, 2, -1.0f, -1.0f) == 1.0f);
        CHECK(InterpolationKernels::Bilinear(image, 2, 2, 9.0f, 9.0f) == 4.0f);
        CHECK(InterpolationKernels::Bilinear(nullptr, 2, 2, 0.0f, 0.0f) == 0.0f);
        CHECK(InterpolationKernels::Bilinear(image, 0, 0, 0.0f, 0.0f) == 0.0f);

        // 空数组不写输出
        Float32 output[4] = {9, 9, 9, 9};
        InterpolationKernels::LerpArray(nullptr, image, 0.5f, output, 4);
        InterpolationKernels::LerpArray(image, image, 0.5f, output, 0);
        for (int i = 0; i < 4; ++i) { CHECK(output[i] == 9.0f); }
    }
}
