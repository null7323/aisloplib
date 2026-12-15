// ============================================================================
//  第 275 轮：图像滤波（1 文件 / 4 能力，本体 Numerics）
//  oracle：tools/round275_oracle.py
//  可分离模糊用滑动窗口；3x3 卷积的 SSE2 路径只处理内部行/列。
// ============================================================================
#include "../ASL/Numerics/ImageFilters.h"

#include <cmath>

void TestRound275()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体275 / 滤波结果对拍");
    for (const auto& c : If275Cases)
    {
        const SizeType width = static_cast<SizeType>(c.width);
        const SizeType height = static_cast<SizeType>(c.height);
        Float32 source[64] = {};
        Float32 blurred[64] = {};
        Float32 scalar[64] = {};
        Float32 simd[64] = {};
        Float32 scratch[64] = {};
        for (int i = 0; i < 64; ++i) { source[i] = c.src[i]; }

        ImageFilters::BlurSeparable(source, blurred, width, height,
                                    static_cast<SizeType>(c.radius), scratch);
        ImageFilters::Convolve3x3(source, scalar, width, height, c.kernel);
        ImageFilters::Convolve3x3Simd(source, simd, width, height, c.kernel);
        for (SizeType i = 0; i < width * height; ++i)
        {
            CHECK(std::fabs(blurred[i] - c.blur[i]) < 0.0002f);
            CHECK(std::fabs(scalar[i] - c.conv[i]) < 0.0002f);
            CHECK(std::fabs(simd[i] - c.conv[i]) < 0.0002f);
        }
    }

    CHECK_SECTION("本体275 / 边界与零尺寸");
    {
        Float32 source[16] = {1, 2, 3, 4, 5, 6, 7, 8,
                              9, 10, 11, 12, 13, 14, 15, 16};
        Float32 output[16] = {};
        Float32 scratch[16] = {};
        const Float32 identity[9] = {0, 0, 0, 0, 1, 0, 0, 0, 0};

        // 空输入不写输出
        ImageFilters::BlurSeparable(nullptr, output, 4, 4, 1, scratch);
        ImageFilters::Convolve3x3(source, output, 0, 4, identity);
        ImageFilters::Convolve3x3Simd(source, output, 4, 4, nullptr);
        for (int i = 0; i < 16; ++i) { CHECK(output[i] == 0.0f); }

        // 4x4 太窄，SIMD 路径整体退回标量；恒等核应原样输出
        ImageFilters::Convolve3x3Simd(source, output, 4, 4, identity);
        for (int i = 0; i < 16; ++i) { CHECK(output[i] == source[i]); }

        // 半径 0 不写输出
        Float32 unchanged[16] = {};
        ImageFilters::BlurSeparable(source, unchanged, 4, 4, 0, scratch);
        for (int i = 0; i < 16; ++i) { CHECK(unchanged[i] == 0.0f); }
    }
}
