// ============================================================================
//  第 197 轮：贪心与区间（1 文件 / 4 能力）
//  oracle：tools/round197_oracle.py
//  编写期抓出真 bug：BoatsToSavePeople 用 SizeType 作双指针，单人用例里
//  right-- 在 0 处下溢成 SIZE_MAX，while 永不退出并越界读（段错误）→ 改 Int64。
// ============================================================================
#include "../Extension/Algorithms/GreedyIntervalClassics.h"

void TestRound197()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("算法197 / 队列重建");
    for (const auto& c : QrNCases)
    {
        Int32 output[20] = {0};
        Algorithms::GreedyIntervalClassics::ReconstructQueue(
            reinterpret_cast<const Int32*>(c.people), static_cast<SizeType>(c.count), output);
        for (int i = 0; i < c.count; ++i)
        {
            CHECK(output[i * 2] == c.expected[i][0]);
            CHECK(output[i * 2 + 1] == c.expected[i][1]);
        }
    }

    CHECK_SECTION("算法197 / 无重叠区间");
    for (const auto& c : NiNCases)
    {
        CHECK(static_cast<int>(Algorithms::GreedyIntervalClassics::EraseOverlapIntervals(
            reinterpret_cast<const Int32*>(c.intervals), static_cast<SizeType>(c.count))) == c.expected);
    }

    CHECK_SECTION("算法197 / 气球最少箭数");
    for (const auto& c : ArNCases)
    {
        CHECK(static_cast<int>(Algorithms::GreedyIntervalClassics::MinArrowsToBurstBalloons(
            reinterpret_cast<const Int32*>(c.points), static_cast<SizeType>(c.count))) == c.expected);
    }

    CHECK_SECTION("算法197 / 船救人");
    for (const auto& c : BoNCases)
    {
        CHECK(static_cast<int>(Algorithms::GreedyIntervalClassics::BoatsToSavePeople(
            c.people, static_cast<SizeType>(c.count), c.limit)) == c.expected);
    }
    // 回归：单人用例曾因 SizeType 下溢段错误
    const Int32 single[1] = {5};
    CHECK(Algorithms::GreedyIntervalClassics::BoatsToSavePeople(single, 1, 5) == 1);
}
