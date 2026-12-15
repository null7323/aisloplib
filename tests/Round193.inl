// ============================================================================
//  第 193 批：接雨水 / 分发糖果 / 任务调度
//  独立 oracle：tools/round193_oracle.py。接雨水用左右最高值的朴素定义；
//  分发糖果用约束松弛到不动点；任务调度用最大堆 + 冷却队列逐片模拟。
// ============================================================================

namespace
{
    /// <summary>回放接雨水向量：总量、逐柱水量与容器面积。</summary>
    void ReplayRainCase(const ::ASL::Test::Round193RainCase& c)
    {
        using namespace ::ASL;
        using Algorithms::RainWater;

        Int64 heights[32] = {};
        for (UInt32 i = 0; i < c.Count && i < 32; ++i)
        {
            heights[i] = c.Heights[i];
        }

        CHECK(RainWater::TotalTrapped(heights, c.Count) == c.Total);
        CHECK(RainWater::ContainerWithMostWater(heights, c.Count) == c.Container);

        Int64 water[32] = {};
        CHECK(RainWater::BuildProfile(heights, c.Count, water) == c.Total);
        for (UInt32 i = 0; i < c.Count && i < 32; ++i)
        {
            CHECK(water[i] == c.Water[i]);
        }
    }

    /// <summary>回放分发糖果向量：总数与逐人分配。</summary>
    void ReplayCandyCase(const ::ASL::Test::Round193CandyCase& c)
    {
        using namespace ::ASL;
        using Algorithms::CandyDistribution;

        Int64 ratings[32] = {};
        for (UInt32 i = 0; i < c.Count && i < 32; ++i)
        {
            ratings[i] = c.Ratings[i];
        }

        CHECK(CandyDistribution::MinimumCandies(ratings, c.Count) == c.Total);

        UInt32 candies[32] = {};
        CHECK(CandyDistribution::BuildDistribution(ratings, c.Count, candies) == c.Total);
        for (UInt32 i = 0; i < c.Count && i < 32; ++i)
        {
            CHECK(candies[i] == c.Candies[i]);
        }
    }

    /// <summary>回放任务调度向量：最短总长度与空位数。</summary>
    void ReplayTaskCase(const ::ASL::Test::Round193TaskCase& c)
    {
        using namespace ::ASL;
        using Algorithms::TaskScheduling;

        Int32 tasks[16] = {};
        for (UInt32 i = 0; i < c.Count && i < 16; ++i)
        {
            tasks[i] = c.Tasks[i];
        }

        CHECK(TaskScheduling::MinimumLength(tasks, c.Count, c.Cooldown) == c.Length);
        CHECK(TaskScheduling::MinimumIdle(tasks, c.Count, c.Cooldown) == c.Idle);
    }

    /// <summary>三个模块的边界语义。</summary>
    void TestBatch193Edges()
    {
        using namespace ::ASL;
        using Algorithms::CandyDistribution;
        using Algorithms::RainWater;
        using Algorithms::TaskScheduling;

        CHECK_SECTION("算法193 / 接雨水边界");

        CHECK(RainWater::TotalTrapped(nullptr, 5) == 0);
        CHECK(RainWater::TotalTrapped(nullptr, 0) == 0);
        CHECK(RainWater::ContainerWithMostWater(nullptr, 5) == 0);
        CHECK(RainWater::BuildProfile(nullptr, 5, nullptr) == 0);
        CHECK(RainWater::BuildProfile(nullptr, 0, nullptr) == 0);

        const Int64 single[1] = {7};
        CHECK(RainWater::TotalTrapped(single, 1) == 0);
        CHECK(RainWater::ContainerWithMostWater(single, 1) == 0);
        CHECK(RainWater::BuildProfile(single, 1, nullptr) == 0);

        Int64 oneWater[1] = {9};
        CHECK(RainWater::BuildProfile(single, 1, oneWater) == 0);
        CHECK(oneWater[0] == 0);

        const Int64 shortBar[2] = {5, 1};
        CHECK(RainWater::TotalTrapped(shortBar, 2) == 0);
        CHECK(RainWater::ContainerWithMostWater(shortBar, 2) == 1);

        const Int64 negative[4] = {-3, -1, -2, -5};
        CHECK(RainWater::TotalTrapped(negative, 4) == 0);
        CHECK(RainWater::ContainerWithMostWater(negative, 4) == 0);

        const Int64 valley[3] = {5, 0, 5};
        Int64 valleyWater[3] = {};
        CHECK(RainWater::BuildProfile(valley, 3, valleyWater) == 5);
        CHECK(valleyWater[1] == 5);
        CHECK(RainWater::TotalTrapped(valley, 3) == 5);
        CHECK(RainWater::ContainerWithMostWater(valley, 3) == 10);

        CHECK_SECTION("算法193 / 分发糖果边界");

        CHECK(CandyDistribution::MinimumCandies(nullptr, 0) == 0);
        CHECK(CandyDistribution::MinimumCandies(nullptr, 3) == 0);

        UInt32 candies[4] = {9, 9, 9, 9};
        CHECK(CandyDistribution::BuildDistribution(nullptr, 3, candies) == 0);
        CHECK(candies[0] == 9);

        const Int64 oneRating[1] = {5};
        CHECK(CandyDistribution::MinimumCandies(oneRating, 1) == 1);

        const Int64 emptyChild[1] = {0};
        CHECK(CandyDistribution::BuildDistribution(emptyChild, 1, nullptr) == 0);

        const Int64 flat[3] = {2, 2, 2};
        CHECK(CandyDistribution::MinimumCandies(flat, 3) == 3);

        const Int64 up[3] = {1, 2, 3};
        CHECK(CandyDistribution::MinimumCandies(up, 3) == 6);
        const Int64 down[3] = {3, 2, 1};
        CHECK(CandyDistribution::MinimumCandies(down, 3) == 6);

        const Int64 hill[3] = {2, 1, 2};
        UInt32 hillCandies[3] = {};
        CHECK(CandyDistribution::BuildDistribution(hill, 3, hillCandies) == 5);
        CHECK(hillCandies[0] == 2 && hillCandies[1] == 1 && hillCandies[2] == 2);

        const Int64 tie[2] = {0, 0};
        CHECK(CandyDistribution::MinimumCandies(tie, 2) == 2);

        CHECK_SECTION("算法193 / 任务调度边界");

        CHECK(TaskScheduling::MinimumLength(nullptr, 0, 2) == 0);
        CHECK(TaskScheduling::MinimumLength(nullptr, 4, 2) == 0);
        CHECK(TaskScheduling::MinimumIdle(nullptr, 4, 2) == 0);

        const Int32 singleTask[1] = {7};
        CHECK(TaskScheduling::MinimumLength(singleTask, 1, 5) == 1);
        CHECK(TaskScheduling::MinimumIdle(singleTask, 1, 5) == 0);

        const Int32 twice[2] = {1, 1};
        CHECK(TaskScheduling::MinimumLength(twice, 2, 0) == 2);
        CHECK(TaskScheduling::MinimumLength(twice, 2, 1) == 3);
        CHECK(TaskScheduling::MinimumLength(twice, 2, 5) == 7);
        CHECK(TaskScheduling::MinimumIdle(twice, 2, 5) == 5);

        const Int32 pairPlus[3] = {1, 1, 2};
        CHECK(TaskScheduling::MinimumLength(pairPlus, 3, 2) == 4);
        CHECK(TaskScheduling::MinimumIdle(pairPlus, 3, 2) == 1);

        const Int32 distinct[3] = {1, 2, 3};
        CHECK(TaskScheduling::MinimumLength(distinct, 3, 0) == 3);
        CHECK(TaskScheduling::MinimumLength(distinct, 3, 100) == 3);
        CHECK(TaskScheduling::MinimumIdle(distinct, 3, 100) == 0);

        const Int32 third[6] = {1, 1, 1, 2, 2, 3};
        CHECK(TaskScheduling::MinimumLength(third, 6, 2) == 7);
        CHECK(TaskScheduling::MinimumIdle(third, 6, 2) == 1);
    }

    /// <summary>第 193 批入口。</summary>
    void TestRound193()
    {
        CHECK_SECTION("算法193 / 接雨水向量");
        for (const ::ASL::Test::Round193RainCase& c : ::ASL::Test::Round193RainCases)
        {
            ReplayRainCase(c);
        }

        CHECK_SECTION("算法193 / 分发糖果向量");
        for (const ::ASL::Test::Round193CandyCase& c : ::ASL::Test::Round193CandyCases)
        {
            ReplayCandyCase(c);
        }

        CHECK_SECTION("算法193 / 任务调度向量");
        for (const ::ASL::Test::Round193TaskCase& c : ::ASL::Test::Round193TaskCases)
        {
            ReplayTaskCase(c);
        }

        TestBatch193Edges();
    }
}  // namespace
