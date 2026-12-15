// ============================================================================
//  第 215 轮：堆与贪心题（1 文件 / 6 能力，放 Extension）
//  oracle：tools/round215_oracle.py
//  审计角度：定长堆在 k 大于元素数时要退化不崩；频次统计用 SizeType 但
//  只在 >0 时做减法，Avoid 了 --freq 到 0 后再减的下溢。
// ============================================================================
#include "../Extension/Algorithms/HeapProblemClassics.h"

void TestRound215()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using H = Algorithms::HeapProblemClassics;

    CHECK_SECTION("扩展215 / 数据流第 K 大");
    for (const auto& c : KthStreamCases)
    {
        Int32 adds[8];
        for (int i = 0; i < 8; ++i) { adds[i] = c.adds[i].value; }
        Int32 output[8] = {0};
        const SizeType produced = H::KthLargestStream(
            static_cast<SizeType>(c.k), c.initial, static_cast<SizeType>(c.initialCount),
            adds, static_cast<SizeType>(c.addCount), output);
        CHECK(static_cast<int>(produced) == c.addCount);
        for (int i = 0; i < c.addCount; ++i) { CHECK(output[i] == c.adds[i].expected); }
    }
    {
        // k=0 或空输出：直接返回 0，不读空堆
        Int32 output[2] = {0};
        const Int32 values[2] = {1, 2};
        CHECK(H::KthLargestStream(0, values, 2, values, 2, output) == 0);
        CHECK(H::KthLargestStream(2, values, 2, values, 2, nullptr) == 0);
    }

    CHECK_SECTION("扩展215 / 最近 K 个点");
    for (const auto& c : KClosestCases)
    {
        Int64 output[6] = {0};
        const SizeType produced = H::KClosestPoints(
            reinterpret_cast<const Int32*>(c.points), static_cast<SizeType>(c.count),
            static_cast<SizeType>(c.k), output);
        CHECK(static_cast<int>(produced) == c.expectedCount);
        for (int i = 0; i < c.expectedCount; ++i) { CHECK(output[i] == c.expected[i]); }
    }

    CHECK_SECTION("扩展215 / 数据流中位数");
    for (const auto& c : MedianCases)
    {
        Algorithms::MedianFinder finder;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            if (op.kind == 0) { finder.Add(op.value); }
            else { CHECK(finder.DoubledMedian() == op.expected); }
        }
    }
    {
        Algorithms::MedianFinder empty;
        CHECK(empty.DoubledMedian() == 0);
        empty.Add(5);
        CHECK(empty.DoubledMedian() == 10);   // 奇数个：2 * 中位数
        empty.Add(1);
        CHECK(empty.DoubledMedian() == 6);    // 偶数个：中间两数之和
    }

    CHECK_SECTION("扩展215 / 任务调度");
    for (const auto& c : TaskCoolCases)
    {
        CHECK(static_cast<int>(H::TaskSchedulerMinIntervals(
            c.tasks, static_cast<SizeType>(c.count),
            static_cast<SizeType>(c.cooldown))) == c.expected);
    }

    CHECK_SECTION("扩展215 / 重构字符串");
    for (const auto& c : ReorgCases)
    {
        const StringView view(c.text);
        CHECK((H::CanReorganizeString(c.text, view.Length()) ? 1 : 0) == c.expected);
    }

    CHECK_SECTION("扩展215 / 最少会议室");
    for (const auto& c : MeetingCases)
    {
        CHECK(static_cast<int>(H::MinMeetingRooms(
            reinterpret_cast<const Int32*>(c.intervals),
            static_cast<SizeType>(c.count))) == c.expected);
    }
    {
        // 端点相接的两场会应共用一间（先结束后开始）
        const Int32 touching[4] = {1, 5, 5, 10};
        CHECK(H::MinMeetingRooms(touching, 2) == 1);
    }
}
