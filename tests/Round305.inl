// ============================================================================
//  第 305 轮：形态学（1 文件 / 5 能力，本体 Numerics）
//  oracle：tools/round305_oracle.py
//  可分离的最小/最大滤波；边界 clamp 复制。
// ============================================================================
#include "../ASL/Numerics/MorphologyKernels.h"

#include <cmath>

void TestRound305()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体305 / 腐蚀、膨胀、开闭对拍");
    for (const auto& c : Mg305Cases)
    {
        const SizeType width = static_cast<SizeType>(c.width);
        const SizeType height = static_cast<SizeType>(c.height);
        const SizeType radius = static_cast<SizeType>(c.radius);
        Float32 eroded[16] = {};
        Float32 dilated[16] = {};
        Float32 opened[16] = {};
        Float32 closed[16] = {};
        Float32 scratch[64] = {};
        MorphologyKernels::Erode(c.gray, width, height, radius, eroded, scratch);
        MorphologyKernels::Dilate(c.gray, width, height, radius, dilated, scratch);
        MorphologyKernels::Open(c.gray, width, height, radius, opened, scratch);
        MorphologyKernels::Close(c.gray, width, height, radius, closed, scratch);
        for (SizeType i = 0; i < width * height; ++i)
        {
            CHECK(std::fabs(eroded[i] - c.eroded[i]) < 0.001f);
            CHECK(std::fabs(dilated[i] - c.dilated[i]) < 0.001f);
            CHECK(std::fabs(opened[i] - c.opened[i]) < 0.001f);
            CHECK(std::fabs(closed[i] - c.closed[i]) < 0.001f);
            // 腐蚀 <= 原图 <= 膨胀
            CHECK(eroded[i] <= c.gray[i] + 0.001f);
            CHECK(dilated[i] >= c.gray[i] - 0.001f);
        }
    }

    CHECK_SECTION("本体305 / 半径 0、去噪与空输入");
    {
        const Float32 image[9] = {0, 0, 0,
                                  0, 9, 0,
                                  0, 0, 0};
        Float32 output[9] = {};
        Float32 scratch[64] = {};
        // 半径 0 → 恒等
        MorphologyKernels::Erode(image, 3, 3, 0, output, scratch);
        for (int i = 0; i < 9; ++i) { CHECK(output[i] == image[i]); }
        // 开运算抹掉孤立亮点
        MorphologyKernels::Open(image, 3, 3, 1, output, scratch);
        for (int i = 0; i < 9; ++i) { CHECK(output[i] == 0.0f); }
        // 闭运算填掉孤立暗点
        const Float32 hole[9] = {5, 5, 5,
                                 5, 0, 5,
                                 5, 5, 5};
        MorphologyKernels::Close(hole, 3, 3, 1, output, scratch);
        for (int i = 0; i < 9; ++i) { CHECK(output[i] == 5.0f); }

        CHECK(MorphologyKernels::RequiredScratch(3, 3) == 18);
        Float32 untouched[4] = {7, 7, 7, 7};
        MorphologyKernels::Erode(nullptr, 2, 2, 1, untouched, scratch);
        MorphologyKernels::Close(image, 0, 3, 1, untouched, scratch);
        MorphologyKernels::Open(image, 3, 3, 1, nullptr, scratch);
        for (int i = 0; i < 4; ++i) { CHECK(untouched[i] == 7.0f); }
    }
}
