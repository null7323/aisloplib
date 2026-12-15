// ============================================================================
//  第 196 轮：动态规划进阶（1 文件 / 4 能力）
//  oracle：tools/round196_oracle.py
// ============================================================================
#include "../Extension/Algorithms/DpClassicsII.h"

void TestRound196()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("算法196 / 0/1 背包计数");
    for (const auto& c : OzNCases)
    {
        CHECK(Algorithms::DpClassicsII::CountGroups(
            c.strs, static_cast<SizeType>(c.strCount),
            static_cast<SizeType>(c.maxZeros), static_cast<SizeType>(c.maxOnes)) == c.expected);
    }

    CHECK_SECTION("算法196 / 目标和方案数");
    for (const auto& c : TsNCases)
    {
        CHECK(Algorithms::DpClassicsII::CountTargetSums(
            c.values, static_cast<SizeType>(c.count), c.target) == c.expected);
    }

    CHECK_SECTION("算法196 / 最后一块石头重量 II");
    for (const auto& c : LwNCases)
    {
        CHECK(Algorithms::DpClassicsII::LastStoneWeightII(
            c.stones, static_cast<SizeType>(c.count)) == c.expected);
    }

    CHECK_SECTION("算法196 / 戳气球最大得分");
    for (const auto& c : BbNCases)
    {
        CHECK(Algorithms::DpClassicsII::BurstBalloons(
            c.values, static_cast<SizeType>(c.count)) == c.expected);
    }
}
