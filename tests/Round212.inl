// ============================================================================
//  第 212 轮：动态规划经典题（1 文件 / 6 能力，放 Extension）
//  oracle：tools/round212_oracle.py
// ============================================================================
#include "../Extension/Algorithms/DynamicProgrammingClassics.h"

void TestRound212()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using D = Algorithms::DynamicProgrammingClassics;

    CHECK_SECTION("扩展212 / LIS 长度");
    for (const auto& c : LisVCases)
    {
        CHECK(static_cast<int>(D::LISLength(c.values, static_cast<SizeType>(c.count))) == c.expected);
    }

    CHECK_SECTION("扩展212 / LIS 个数");
    for (const auto& c : LisCntVCases)
    {
        CHECK(D::LISCount(c.values, static_cast<SizeType>(c.count)) == c.expected);
    }

    CHECK_SECTION("扩展212 / LCS 长度");
    for (const auto& c : LcsVCases)
    {
        CHECK(static_cast<int>(D::LCSLength(StringView(c.a), StringView(c.b))) == c.expected);
    }

    CHECK_SECTION("扩展212 / 编辑距离");
    for (const auto& c : EdVCases)
    {
        CHECK(static_cast<int>(D::EditDistance(StringView(c.a), StringView(c.b))) == c.expected);
    }

    CHECK_SECTION("扩展212 / 矩阵链");
    for (const auto& c : McVCases)
    {
        SizeType dimensions[8];
        for (int i = 0; i < 8; ++i) { dimensions[i] = static_cast<SizeType>(c.dims[i]); }
        CHECK(D::MatrixChainCost(dimensions, static_cast<SizeType>(c.count)) == c.expected);
    }

    CHECK_SECTION("扩展212 / 石子合并");
    for (const auto& c : SmVCases)
    {
        CHECK(D::StoneMergeCost(c.stones, static_cast<SizeType>(c.count)) == c.expected);
    }
}
