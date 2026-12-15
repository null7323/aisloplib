// ============================================================================
//  第 302 轮：自适应阈值（1 文件 / 2 能力，本体 Numerics）
//  oracle：tools/round302_oracle.py
//  Otsu 并列取最小阈值；局部均值用积分图。
// ============================================================================
#include "../ASL/Numerics/AdaptiveThreshold.h"

#include <cmath>

void TestRound302()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体302 / Otsu 与局部均值对拍");
    for (const auto& c : At302Cases)
    {
        const SizeType count = static_cast<SizeType>(c.width * c.height);
        CHECK(AdaptiveThreshold::Otsu(c.gray, count) == c.otsu);
        UInt8 binary[16] = {};
        Float64 table[64] = {};
        CHECK(AdaptiveThreshold::LocalMean(c.image, static_cast<SizeType>(c.width),
                                            static_cast<SizeType>(c.height),
                                            static_cast<SizeType>(c.window), c.offset,
                                            binary, table, 64));
        for (SizeType i = 0; i < count; ++i)
        {
            CHECK(binary[i] == c.binary[i]);
        }
    }

    CHECK_SECTION("本体302 / 双峰、常数与空输入");
    {
        UInt8 bimodal[8] = {10, 10, 10, 12, 200, 200, 200, 205};
        const UInt8 threshold = AdaptiveThreshold::Otsu(bimodal, 8);
        CHECK(threshold >= 12 && threshold < 200);
        // 阈值把两组分开
        for (int i = 0; i < 8; ++i)
        {
            CHECK((bimodal[i] <= threshold) == (i < 4));
        }

        UInt8 constant[4] = {77, 77, 77, 77};
        CHECK(AdaptiveThreshold::Otsu(constant, 4) == 0);

        CHECK(AdaptiveThreshold::Otsu(nullptr, 4) == 0);
        const Float32 image[4] = {1, 2, 3, 4};
        UInt8 untouched[4] = {9, 9, 9, 9};
        Float64 table[16] = {};
        CHECK(!AdaptiveThreshold::LocalMean(nullptr, 2, 2, 3, 0.0f, untouched, table, 16));
        CHECK(!AdaptiveThreshold::LocalMean(image, 0, 2, 3, 0.0f, untouched, table, 16));
        CHECK(!AdaptiveThreshold::LocalMean(image, 2, 2, 3, 0.0f, untouched, nullptr, 16));
        // 表容量不足（2×2 需要 9 个 Float64）
        CHECK(!AdaptiveThreshold::LocalMean(image, 2, 2, 3, 0.0f, untouched, table, 8));
        for (int i = 0; i < 4; ++i) { CHECK(untouched[i] == 9); }
        CHECK(AdaptiveThreshold::LocalMean(image, 2, 2, 3, 0.0f, untouched, table, 16));
    }
}
