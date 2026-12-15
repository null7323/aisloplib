// ============================================================================
//  第 573 批：两机流水作业（Johnson 规则）
//  oracle：最优顺序、makespan 计算、容量/越界拒绝、空输入与负加工时间。
// ============================================================================
#include "../Extension/Algorithms/FlowShopScheduling.h"

static void TestRound573()
{
    using namespace ASL;
    using namespace ASL::Algorithms;

    CHECK_SECTION("本体573 / Johnson 顺序");
    {
        const FlowShopTask tasks[] = {
            {3, 2, 0}, {2, 4, 1}, {4, 1, 2}, {1, 3, 3}};
        SizeType order[4] = {};
        const SizeType written = FlowShopScheduling::JohnsonOrder(tasks, 4, order, 4);
        CHECK(written == 4);
        if (written == 4)
        {
            CHECK(order[0] == 3);
            CHECK(order[1] == 1);
            CHECK(order[2] == 0);
            CHECK(order[3] == 2);
        }

        SizeType small[2] = {};
        CHECK(FlowShopScheduling::JohnsonOrder(tasks, 4, small, 2) == 0);
        CHECK(FlowShopScheduling::JohnsonOrder(nullptr, 4, order, 4) == 0);
        CHECK(FlowShopScheduling::JohnsonOrder(tasks, 0, order, 4) == 0);
    }

    CHECK_SECTION("本体573 / makespan");
    {
        const FlowShopTask tasks[] = {
            {3, 2, 0}, {2, 4, 1}, {4, 1, 2}, {1, 3, 3}};
        const SizeType order[] = {3, 1, 0, 2};
        Int64 makespan = 0;
        CHECK(FlowShopScheduling::Makespan(tasks, 4, order, 4, makespan));
        CHECK(makespan == 11);

        const SizeType badOrder[] = {0, 9};
        CHECK(!FlowShopScheduling::Makespan(tasks, 4, badOrder, 2, makespan));
        CHECK(!FlowShopScheduling::Makespan(tasks, 4, nullptr, 2, makespan));
        CHECK(!FlowShopScheduling::Makespan(nullptr, 4, order, 2, makespan));
    }

    CHECK_SECTION("本体573 / 最优计划");
    {
        const FlowShopTask tasks[] = {
            {3, 2, 0}, {2, 4, 1}, {4, 1, 2}, {1, 3, 3}};
        const FlowShopPlan plan = FlowShopScheduling::OptimalPlan(tasks, 4);
        CHECK(plan.Order.Count() == 4);
        CHECK(plan.Makespan == 11);
        if (plan.Order.Count() == 4)
        {
            CHECK(plan.Order[0] == 3);
            CHECK(plan.Order[1] == 1);
            CHECK(plan.Order[2] == 0);
            CHECK(plan.Order[3] == 2);
        }

        const FlowShopPlan empty = FlowShopScheduling::OptimalPlan(nullptr, 0);
        CHECK(empty.Order.Count() == 0);
        CHECK(empty.Makespan == 0);

        const FlowShopTask single[] = {{2, 5, 0}};
        const FlowShopPlan one = FlowShopScheduling::OptimalPlan(single, 1);
        CHECK(one.Order.Count() == 1);
        CHECK(one.Order[0] == 0);
        CHECK(one.Makespan == 7);
    }

    CHECK_SECTION("本体573 / 负加工时间与稳定排序");
    {
        const FlowShopTask tasks[] = {
            {-2, 3, 0}, {2, -1, 1}, {1, 1, 2}};
        SizeType order[3] = {};
        const SizeType written = FlowShopScheduling::JohnsonOrder(tasks, 3, order, 3);
        CHECK(written == 3);
        Int64 makespan = 0;
        CHECK(FlowShopScheduling::Makespan(tasks, 3, order, 3, makespan));
        CHECK(makespan == 4);

        const FlowShopTask ties[] = {
            {2, 2, 9}, {2, 2, 1}, {2, 2, 5}};
        SizeType tieOrder[3] = {};
        CHECK(FlowShopScheduling::JohnsonOrder(ties, 3, tieOrder, 3) == 3);
        CHECK(tieOrder[0] == 1);
        CHECK(tieOrder[1] == 2);
        CHECK(tieOrder[2] == 0);
    }
}
