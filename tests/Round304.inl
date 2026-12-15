// ============================================================================
//  第 304 轮：边缘检测（1 文件 / 2 能力，本体 Numerics）
//  oracle：tools/round304_oracle.py
//  Sobel 边界 clamp；NMS 4 方向量化，plateau 不抑制。
// ============================================================================
#include "../ASL/Numerics/EdgeKernels.h"

#include <cmath>

void TestRound304()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体304 / 梯度与抑制对拍");
    for (const auto& c : Ek304Cases)
    {
        const SizeType width = static_cast<SizeType>(c.width);
        const SizeType height = static_cast<SizeType>(c.height);
        Float32 gx[25] = {};
        Float32 gy[25] = {};
        Float32 magnitude[25] = {};
        Float32 thinned[25] = {};
        EdgeKernels::Sobel(c.gray, width, height, gx, gy, magnitude);
        EdgeKernels::NonMaxSuppression(gx, gy, magnitude, width, height, thinned);
        for (SizeType i = 0; i < width * height; ++i)
        {
            CHECK(std::fabs(gx[i] - c.gx[i]) < 0.001f);
            CHECK(std::fabs(gy[i] - c.gy[i]) < 0.001f);
            CHECK(std::fabs(magnitude[i] - c.magnitude[i]) < 0.001f);
            CHECK(std::fabs(thinned[i] - c.thinned[i]) < 0.001f);
        }
    }

    CHECK_SECTION("本体304 / 竖直边、常数图与空输入");
    {
        // 左暗右亮的竖直边：gx 在中列最大，gy 为 0
        const Float32 step[25] = {0, 0, 0, 100, 100,
                                  0, 0, 0, 100, 100,
                                  0, 0, 0, 100, 100,
                                  0, 0, 0, 100, 100,
                                  0, 0, 0, 100, 100};
        Float32 gx[25] = {};
        Float32 gy[25] = {};
        Float32 magnitude[25] = {};
        Float32 thinned[25] = {};
        EdgeKernels::Sobel(step, 5, 5, gx, gy, magnitude);
        Float32 maxMagnitude = 0.0f;
        for (int i = 0; i < 25; ++i) { maxMagnitude = (magnitude[i] > maxMagnitude) ? magnitude[i] : maxMagnitude; }
        CHECK(maxMagnitude > 100.0f);
        for (int i = 0; i < 25; ++i) { CHECK(std::fabs(gy[i]) < 0.001f); }
        EdgeKernels::NonMaxSuppression(gx, gy, magnitude, 5, 5, thinned);
        // 水平方向抑制后只剩一列非零
        UInt32 nonZeroColumns = 0;
        for (int x = 0; x < 5; ++x)
        {
            bool any = false;
            for (int y = 0; y < 5; ++y) { if (thinned[y * 5 + x] > 0.0f) { any = true; } }
            if (any) { ++nonZeroColumns; }
        }
        // 阶跃两侧各有一列梯度相同（对称核），按"plateau 不抑制"的约定
        // 两列都会保留；关键是只剩窄带而非整片。
        CHECK(nonZeroColumns >= 1);
        CHECK(nonZeroColumns <= 2);

        const Float32 flat[9] = {};
        Float32 flatGx[9] = {};
        Float32 flatGy[9] = {};
        Float32 flatMag[9] = {};
        Float32 flatThin[9] = {};
        EdgeKernels::Sobel(flat, 3, 3, flatGx, flatGy, flatMag);
        EdgeKernels::NonMaxSuppression(flatGx, flatGy, flatMag, 3, 3, flatThin);
        for (int i = 0; i < 9; ++i) { CHECK(flatThin[i] == 0.0f && flatMag[i] == 0.0f); }

        Float32 untouched[4] = {7, 7, 7, 7};
        EdgeKernels::Sobel(nullptr, 2, 2, untouched, untouched, untouched);
        EdgeKernels::NonMaxSuppression(untouched, untouched, untouched, 0, 2, untouched);
        for (int i = 0; i < 4; ++i) { CHECK(untouched[i] == 7.0f); }
    }
}
