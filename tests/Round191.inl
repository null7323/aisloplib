// ============================================================================
//  第 191 批：最大/最小子数组和 / 单位时间作业调度 / 跳跃游戏
//  独立 oracle：tools/round191_oracle.py。子数组用暴力枚举（含并列规则）；
//  作业调度用子集枚举；跳跃用 BFS / O(n²) 路径累加 / 朴素 DP。
// ============================================================================

namespace
{
    /// <summary>回放子数组极值向量，逐项比较和与下标。</summary>
    void ReplaySubarrayCase(const ::ASL::Test::Round191SubarrayCase& c)
    {
        using namespace ::ASL;
        using Algorithms::MaxSubarray;
        using Algorithms::SubarraySpan;

        Int64 data[32] = {};
        for (UInt32 i = 0; i < c.Count && i < 32; ++i)
        {
            data[i] = c.Data[i];
        }

        const SubarraySpan maximum = MaxSubarray::MaximumSum(data, c.Count);
        CHECK(maximum.Found);
        CHECK(maximum.Sum == c.MaxSum);
        CHECK(maximum.Begin == c.MaxBegin);
        CHECK(maximum.End == c.MaxEnd);

        const SubarraySpan minimum = MaxSubarray::MinimumSum(data, c.Count);
        CHECK(minimum.Found);
        CHECK(minimum.Sum == c.MinSum);
        CHECK(minimum.Begin == c.MinBegin);
        CHECK(minimum.End == c.MinEnd);

        CHECK(MaxSubarray::MaximumSumAllowEmpty(data, c.Count) == c.AllowEmpty);
        CHECK(MaxSubarray::MaximumCircularSum(data, c.Count) == c.Circular);
        CHECK(MaxSubarray::MaximumSumWithOneDeletion(data, c.Count) == c.OneDeletion);
    }

    /// <summary>回放作业调度向量，并验证排程可行且收益等于最优。</summary>
    void ReplayJobCase(const ::ASL::Test::Round191JobCase& c)
    {
        using namespace ::ASL;
        using Algorithms::Job;
        using Algorithms::JobSequencing;
        using Algorithms::ScheduledJob;

        Job jobs[16] = {};
        for (UInt32 i = 0; i < c.Count && i < 16; ++i)
        {
            jobs[i].Deadline = c.Deadline[i];
            jobs[i].Profit = c.Profit[i];
        }

        CHECK(JobSequencing::MaximumProfit(jobs, c.Count) == c.MaxProfit);
        CHECK(JobSequencing::MinimumLateJobs(jobs, c.Count) == c.LateCount);
        CHECK(JobSequencing::IsFeasible(jobs, c.Count) == (c.Feasible != 0));

        SizeType scheduledCount = 0;
        Int64 totalProfit = 0;
        ScheduledJob plan[16] = {};
        CHECK(JobSequencing::BuildSchedule(jobs, c.Count, plan, 16, scheduledCount,
                                           totalProfit));
        CHECK(totalProfit == c.MaxProfit);
        CHECK(scheduledCount <= c.Count);

        bool seen[16] = {};
        for (SizeType k = 0; k < scheduledCount; ++k)
        {
            const UInt32 index = plan[k].Job;
            const UInt32 slot = plan[k].Slot;
            CHECK(index < c.Count);
            CHECK(slot >= 1 && static_cast<SizeType>(slot) <= c.Count);
            if (index >= c.Count)
            {
                continue;
            }
            CHECK(!seen[index]);
            seen[index] = true;
            CHECK(jobs[index].Profit > 0);
            CHECK(jobs[index].Deadline >= static_cast<UInt64>(slot));
            if (k > 0)
            {
                CHECK(plan[k - 1].Slot < slot);
            }
        }
    }

    /// <summary>回放跳跃向量：可达性、最少步数、路径数与溢出标志。</summary>
    void ReplayJumpCase(const ::ASL::Test::Round191JumpCase& c)
    {
        using namespace ::ASL;
        using Algorithms::JumpGame;

        UInt32 steps[96] = {};
        for (UInt32 i = 0; i < c.Count && i < 96; ++i)
        {
            steps[i] = c.Steps[i];
        }

        CHECK(JumpGame::CanReach(steps, c.Count) == (c.Reachable != 0));
        const SizeType jumps = JumpGame::MinimumJumps(steps, c.Count);
        CHECK(static_cast<UInt64>(jumps) == c.MinJumps);

        UInt64 ways = 0;
        const bool counted = JumpGame::CountPaths(steps, c.Count, ways);
        CHECK(counted == (c.PathOverflow == 0));
        if (counted)
        {
            CHECK(ways == c.PathWays);
        }
    }

    /// <summary>回放青蛙最小代价向量。</summary>
    void ReplayFrogCase(const ::ASL::Test::Round191FrogCase& c)
    {
        using namespace ::ASL;
        using Algorithms::JumpGame;

        Int64 costs[32] = {};
        for (UInt32 i = 0; i < c.Count && i < 32; ++i)
        {
            costs[i] = c.Costs[i];
        }
        CHECK(JumpGame::MinimumCost(costs, c.Count, c.MaxStep) == c.MinCost);
    }

    /// <summary>三个模块的边界语义。</summary>
    void TestBatch191Edges()
    {
        using namespace ::ASL;
        using Algorithms::Job;
        using Algorithms::JobSequencing;
        using Algorithms::JumpGame;
        using Algorithms::MaxSubarray;
        using Algorithms::ScheduledJob;

        CHECK_SECTION("算法191 / 子数组边界");

        CHECK(!MaxSubarray::MaximumSum(nullptr, 0).Found);
        CHECK(!MaxSubarray::MinimumSum(nullptr, 5).Found);
        CHECK(MaxSubarray::MaximumSumAllowEmpty(nullptr, 3) == 0);
        CHECK(MaxSubarray::MaximumCircularSum(nullptr, 3) == 0);
        CHECK(MaxSubarray::MaximumSumWithOneDeletion(nullptr, 3) == 0);

        const Int64 single[1] = {-9};
        CHECK(MaxSubarray::MaximumSum(single, 1).Sum == -9);
        CHECK(MaxSubarray::MaximumSumAllowEmpty(single, 1) == 0);
        CHECK(MaxSubarray::MaximumSumWithOneDeletion(single, 1) == -9);
        CHECK(MaxSubarray::MaximumCircularSum(single, 1) == -9);

        const Int64 zeros[3] = {0, 0, 0};
        const auto zeroSpan = MaxSubarray::MaximumSum(zeros, 3);
        CHECK(zeroSpan.Begin == 0 && zeroSpan.End == 1);
        CHECK(MaxSubarray::MinimumSum(zeros, 3).Begin == 0);
        CHECK(MaxSubarray::MaximumCircularSum(zeros, 3) == 0);
        CHECK(MaxSubarray::MaximumSumWithOneDeletion(zeros, 3) == 0);

        const Int64 deletion[3] = {-5, -3, -4};
        CHECK(MaxSubarray::MaximumSumWithOneDeletion(deletion, 3) == -3);

        CHECK_SECTION("算法191 / 作业调度边界");

        CHECK(JobSequencing::MaximumProfit(nullptr, 0) == 0);
        CHECK(JobSequencing::MinimumLateJobs(nullptr, 0) == 0);
        CHECK(JobSequencing::IsFeasible(nullptr, 0));
        CHECK(!JobSequencing::IsFeasible(nullptr, 2));

        SizeType scheduledCount = 9;
        Int64 totalProfit = 9;
        CHECK(JobSequencing::BuildSchedule(nullptr, 0, nullptr, 0, scheduledCount, totalProfit));
        CHECK(scheduledCount == 0 && totalProfit == 0);

        const Job zeroDeadline[1] = {{0, 100}};
        CHECK(JobSequencing::MaximumProfit(zeroDeadline, 1) == 0);
        CHECK(JobSequencing::MinimumLateJobs(zeroDeadline, 1) == 1);
        CHECK(!JobSequencing::IsFeasible(zeroDeadline, 1));

        const Job negativeProfit[2] = {{1, -5}, {2, -1}};
        CHECK(JobSequencing::MaximumProfit(negativeProfit, 2) == 0);
        CHECK(JobSequencing::MinimumLateJobs(negativeProfit, 2) == 0);
        CHECK(JobSequencing::IsFeasible(negativeProfit, 2));

        const Job positive[2] = {{2, 5}, {2, 6}};
        ScheduledJob oneSlot[1] = {};
        scheduledCount = 9;
        totalProfit = 9;
        CHECK(!JobSequencing::BuildSchedule(positive, 2, oneSlot, 1, scheduledCount,
                                            totalProfit));
        CHECK(scheduledCount == 0 && totalProfit == 0);
        CHECK(!JobSequencing::BuildSchedule(positive, 2, nullptr, 2, scheduledCount,
                                            totalProfit));

        ScheduledJob twoSlots[2] = {};
        CHECK(JobSequencing::BuildSchedule(positive, 2, twoSlots, 2, scheduledCount,
                                           totalProfit));
        CHECK(scheduledCount == 2 && totalProfit == 11);
        CHECK(twoSlots[0].Slot == 1 && twoSlots[1].Slot == 2);

        CHECK_SECTION("算法191 / 跳跃边界");

        CHECK(!JumpGame::CanReach(nullptr, 0));
        CHECK(JumpGame::MinimumJumps(nullptr, 0) == JumpGame::Unreachable);
        UInt64 ways = 7;
        CHECK(JumpGame::CountPaths(nullptr, 0, ways));
        CHECK(ways == 0);
        CHECK(JumpGame::MinimumCost(nullptr, 3, 2) == JumpGame::UnreachableCost);
        CHECK(JumpGame::MinimumCost(nullptr, 0, 2) == JumpGame::UnreachableCost);

        CHECK(!JumpGame::CanReach(nullptr, 3));
        CHECK(JumpGame::MinimumJumps(nullptr, 3) == JumpGame::Unreachable);
        CHECK(!JumpGame::CountPaths(nullptr, 3, ways));

        const UInt32 one[1] = {0};
        CHECK(JumpGame::CanReach(one, 1));
        CHECK(JumpGame::MinimumJumps(one, 1) == 0);
        CHECK(JumpGame::CountPaths(one, 1, ways));
        CHECK(ways == 1);

        const Int64 oneCost[1] = {42};
        CHECK(JumpGame::MinimumCost(oneCost, 1, 0) == 42);
        CHECK(JumpGame::MinimumCost(oneCost, 1, 5) == 42);

        const UInt32 stuck[2] = {0, 1};
        CHECK(!JumpGame::CanReach(stuck, 2));
        CHECK(JumpGame::MinimumJumps(stuck, 2) == JumpGame::Unreachable);
        CHECK(JumpGame::CountPaths(stuck, 2, ways));
        CHECK(ways == 0);

        const UInt32 blocked[3] = {1, 0, 1};
        CHECK(!JumpGame::CanReach(blocked, 3));
        CHECK(JumpGame::CountPaths(blocked, 3, ways));
        CHECK(ways == 0);

        const Int64 costs[3] = {3, 4, 5};
        CHECK(JumpGame::MinimumCost(costs, 3, 0) == JumpGame::UnreachableCost);
        CHECK(JumpGame::MinimumCost(costs, 3, 1) == 12);
        CHECK(JumpGame::MinimumCost(costs, 3, 2) == 8);
    }

    /// <summary>第 191 批入口。</summary>
    void TestRound191()
    {
        CHECK_SECTION("算法191 / 子数组向量");
        for (const ::ASL::Test::Round191SubarrayCase& c :
             ::ASL::Test::Round191SubarrayCases)
        {
            ReplaySubarrayCase(c);
        }

        CHECK_SECTION("算法191 / 作业调度向量");
        for (const ::ASL::Test::Round191JobCase& c : ::ASL::Test::Round191JobCases)
        {
            ReplayJobCase(c);
        }

        CHECK_SECTION("算法191 / 跳跃向量");
        for (const ::ASL::Test::Round191JumpCase& c : ::ASL::Test::Round191JumpCases)
        {
            ReplayJumpCase(c);
        }

        CHECK_SECTION("算法191 / 青蛙代价向量");
        for (const ::ASL::Test::Round191FrogCase& c : ::ASL::Test::Round191FrogCases)
        {
            ReplayFrogCase(c);
        }

        TestBatch191Edges();
    }
}  // namespace
