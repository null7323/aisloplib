// ============================================================================
//  第 301 轮：积分图（1 文件 / 5 能力，本体 Numerics）
//  oracle：tools/round301_oracle.py
//  表尺寸 (w+1)×(h+1)，矩形查询为半开区间。
// ============================================================================
#include "../ASL/Numerics/IntegralImage.h"

#include <cmath>

void TestRound301()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    static_assert(IntegralImage::TableSize(4, 4) == 25);

    CHECK_SECTION("本体301 / 和表、平方和表与矩形查询");
    for (const auto& c : Ii301Cases)
    {
        const SizeType width = static_cast<SizeType>(c.width);
        const SizeType height = static_cast<SizeType>(c.height);
        Float64 table[25] = {};
        Float64 squared[25] = {};
        IntegralImage::Build(c.image, width, height, table);
        IntegralImage::BuildSquared(c.image, width, height, squared);
        for (int i = 0; i < (c.width + 1) * (c.height + 1); ++i)
        {
            CHECK(std::fabs(table[i] - c.integral[i]) < 0.001);
            CHECK(std::fabs(squared[i] - c.squared[i]) < 0.001);
        }
        for (int q = 0; q < 6; ++q)
        {
            const SizeType x0 = static_cast<SizeType>(c.queries[q * 4]);
            const SizeType y0 = static_cast<SizeType>(c.queries[q * 4 + 1]);
            const SizeType x1 = static_cast<SizeType>(c.queries[q * 4 + 2]);
            const SizeType y1 = static_cast<SizeType>(c.queries[q * 4 + 3]);
            CHECK(std::fabs(IntegralImage::BoxSum(table, width, height, x0, y0, x1, y1)
                            - c.sums[q]) < 0.001);
            CHECK(std::fabs(IntegralImage::BoxMean(table, width, height, x0, y0, x1, y1)
                            - c.means[q]) < 0.001);
            CHECK(std::fabs(IntegralImage::BoxVariance(table, squared, width, height,
                                                        x0, y0, x1, y1)
                            - c.variances[q]) < 0.001);
        }
    }

    CHECK_SECTION("本体301 / 空矩形、越界与常数图");
    {
        const Float32 image[4] = {2, 2, 2, 2};
        Float64 table[9] = {};
        Float64 squared[9] = {};
        IntegralImage::Build(image, 2, 2, table);
        IntegralImage::BuildSquared(image, 2, 2, squared);
        CHECK(std::fabs(IntegralImage::BoxSum(table, 2, 2, 0, 0, 2, 2) - 8.0) < 0.0001);
        CHECK(IntegralImage::BoxSum(table, 2, 2, 1, 1, 1, 2) == 0.0);
        CHECK(IntegralImage::BoxMean(table, 2, 2, 1, 1, 1, 2) == 0.0f);
        // 越界夹取
        CHECK(std::fabs(IntegralImage::BoxSum(table, 2, 2, 0, 0, 9, 9) - 8.0) < 0.0001);
        // 常数图方差为 0
        CHECK(IntegralImage::BoxVariance(table, squared, 2, 2, 0, 0, 2, 2) == 0.0f);
        CHECK(IntegralImage::BoxVariance(nullptr, squared, 2, 2, 0, 0, 2, 2) == 0.0f);
        CHECK(IntegralImage::BoxSum(nullptr, 2, 2, 0, 0, 2, 2) == 0.0);

        Float32 untouched[3] = {7, 7, 7};
        Float64 untouchedTable[9] = {};
        IntegralImage::Build(nullptr, 2, 2, untouchedTable);
        IntegralImage::BuildSquared(untouched, 0, 2, untouchedTable);
        for (int i = 0; i < 9; ++i) { CHECK(untouchedTable[i] == 0.0); }
    }
}
