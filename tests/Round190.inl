// ============================================================================
//  第 190 批：水壶问题 / 约瑟夫环 / 鸡蛋掉落 / 矩阵链乘法
//  独立 oracle：tools/round190_oracle.py。水壶用 Python BFS 并交叉验证 gcd 判据；
//  约瑟夫环用递推与 list 模拟；鸡蛋掉落用二维 DP 递推；矩阵链用自顶向下递归。
// ============================================================================

namespace
{
    /// <summary>按分裂点表递归计算矩阵链代价。</summary>
    [[nodiscard]] ::ASL::UInt64 MatrixSplitCost(const ::ASL::UInt64* dims,
                                                const ::ASL::UInt64* split,
                                                ::ASL::SizeType n, ::ASL::SizeType i,
                                                ::ASL::SizeType j)
    {
        if (i == j)
        {
            return 0;
        }
        const ::ASL::SizeType k = static_cast<::ASL::SizeType>(split[i * n + j]);
        return MatrixSplitCost(dims, split, n, i, k) +
               MatrixSplitCost(dims, split, n, k + 1, j) +
               dims[i] * dims[k + 1] * dims[j + 1];
    }

    /// <summary>回放水壶向量并逐操作重放验证终点。</summary>
    void ReplayJugCase(const ::ASL::Test::Round190JugCase& c)
    {
        using namespace ::ASL;
        using Algorithms::WaterJug;
        using Algorithms::WaterJugOperation;
        using Algorithms::WaterJugStep;

        const UInt32 steps = WaterJug::MinSteps(c.CapacityA, c.CapacityB, c.Target);
        const bool reachable = WaterJug::CanMeasure(c.CapacityA, c.CapacityB, c.Target);
        CHECK(reachable == (c.Reachable != 0));
        CHECK((steps != WaterJug::Invalid) == reachable);

        if (!reachable)
        {
            CHECK(steps == WaterJug::Invalid);
            WaterJugStep buffer[8] = {};
            SizeType count = 99;
            CHECK(!WaterJug::Solve(c.CapacityA, c.CapacityB, c.Target, buffer, 8, count));
            CHECK(count == 0);
            return;
        }

        CHECK(steps == c.Steps);
        WaterJugStep buffer[64] = {};
        SizeType count = 0;
        CHECK(WaterJug::Solve(c.CapacityA, c.CapacityB, c.Target, buffer, 64, count));
        CHECK(count == c.Steps);

        UInt32 a = 0;
        UInt32 b = 0;
        for (SizeType i = 0; i < count; ++i)
        {
            UInt32 nextA = a;
            UInt32 nextB = b;
            switch (buffer[i].Operation)
            {
            case WaterJugOperation::FillA:
                nextA = c.CapacityA;
                break;
            case WaterJugOperation::FillB:
                nextB = c.CapacityB;
                break;
            case WaterJugOperation::EmptyA:
                nextA = 0;
                break;
            case WaterJugOperation::EmptyB:
                nextB = 0;
                break;
            case WaterJugOperation::PourAToB:
            {
                const UInt32 amount = (a < c.CapacityB - b) ? a : (c.CapacityB - b);
                nextA = a - amount;
                nextB = b + amount;
                break;
            }
            case WaterJugOperation::PourBToA:
            {
                const UInt32 amount = (b < c.CapacityA - a) ? b : (c.CapacityA - a);
                nextA = a + amount;
                nextB = b - amount;
                break;
            }
            }
            CHECK(buffer[i].A == nextA);
            CHECK(buffer[i].B == nextB);
            a = nextA;
            b = nextB;
        }
        CHECK(a == c.Target || b == c.Target);
    }

    /// <summary>回放约瑟夫幸存者向量。</summary>
    void ReplayJosephusCase(const ::ASL::Test::Round190JosephusCase& c)
    {
        using namespace ::ASL;
        using Mathematics::Josephus;

        const UInt64 survivor = Josephus::Survivor(c.N, c.K);
        if (survivor != c.Survivor)
        {
            std::printf("  [JOSEPH] n=%llu k=%llu: got %llu want %llu\n",
                        static_cast<unsigned long long>(c.N),
                        static_cast<unsigned long long>(c.K),
                        static_cast<unsigned long long>(survivor),
                        static_cast<unsigned long long>(c.Survivor));
        }
        CHECK(survivor == c.Survivor);
        if (c.N != 0 && c.K != 0)
        {
            CHECK(Josephus::SurvivorZero(c.N, c.K) + 1 == c.Survivor);
            CHECK(survivor >= 1 && survivor <= c.N);
        }
    }

    /// <summary>回放淘汰顺序向量并验证是排列。</summary>
    void ReplayEliminationCase(const ::ASL::Test::Round190EliminationCase& c)
    {
        using namespace ::ASL;
        using Mathematics::Josephus;

        UInt32 order[32] = {};
        CHECK(Josephus::EliminationOrder(c.N, c.K, order, 32));
        CHECK(c.Count == c.N);
        for (UInt32 i = 0; i < c.Count; ++i)
        {
            if (order[i] != c.Order[i])
            {
                std::printf("  [ELIM] %s idx %u: got %u want %u\n", c.Name,
                            static_cast<unsigned>(i), static_cast<unsigned>(order[i]),
                            static_cast<unsigned>(c.Order[i]));
            }
            CHECK(order[i] == c.Order[i]);
        }

        bool seen[32] = {};
        for (UInt32 i = 0; i < c.Count; ++i)
        {
            CHECK(order[i] < c.N);
            CHECK(!seen[order[i]]);
            seen[order[i]] = true;
        }
    }

    /// <summary>回放鸡蛋最少试验次数向量。</summary>
    void ReplayEggMinCase(const ::ASL::Test::Round190EggMinCase& c)
    {
        using namespace ::ASL;
        using Algorithms::EggDropping;

        const UInt32 trials = EggDropping::MinTrials(c.Floors, c.Eggs);
        CHECK(trials == c.Trials);
        if (c.Floors == 0)
        {
            CHECK(trials == 0);
        }
        if (c.Eggs == 0 && c.Floors > 0)
        {
            CHECK(trials == EggDropping::Invalid);
        }
        if (c.Floors > 0 && c.Eggs > 0)
        {
            CHECK(EggDropping::MaxFloors(c.Eggs, trials) >= c.Floors);
            if (trials > 0)
            {
                CHECK(EggDropping::MaxFloors(c.Eggs, trials - 1) < c.Floors);
            }
        }
    }

    /// <summary>回放鸡蛋覆盖楼层向量。</summary>
    void ReplayEggMaxCase(const ::ASL::Test::Round190EggMaxCase& c)
    {
        using namespace ::ASL;
        using Algorithms::EggDropping;

        const UInt64 floors = EggDropping::MaxFloors(c.Eggs, c.Trials);
        CHECK(floors == c.Floors);
    }

    /// <summary>回放矩阵链向量并校验分裂点代价。</summary>
    void ReplayMatrixCase(const ::ASL::Test::Round190MatrixCase& c)
    {
        using namespace ::ASL;
        using Algorithms::MatrixChain;

        UInt64 dims[9] = {};
        for (UInt32 i = 0; i < c.Count && i < 9; ++i)
        {
            dims[i] = c.Dims[i];
        }

        const UInt64 cost = MatrixChain::MinCost(dims, c.Count);
        CHECK(cost == c.Cost);

        UInt64 split[81] = {};
        UInt64 splitCost = 0;
        CHECK(MatrixChain::MinCostChain(dims, c.Count, split, 81, splitCost));
        CHECK(splitCost == c.Cost);

        if (c.Count >= 2)
        {
            const SizeType n = c.Count - 1;
            CHECK(MatrixSplitCost(dims, split, n, 0, n - 1) == c.Cost);
        }
    }

    /// <summary>四个模块的边界语义。</summary>
    void TestBatch190Edges()
    {
        using namespace ::ASL;
        using Algorithms::EggDropping;
        using Algorithms::MatrixChain;
        using Algorithms::WaterJug;
        using Algorithms::WaterJugStep;
        using Mathematics::Josephus;

        CHECK_SECTION("算法190 / 水壶边界");

        CHECK(WaterJug::CanMeasure(3, 5, 4));
        CHECK(!WaterJug::CanMeasure(2, 4, 3));
        CHECK(WaterJug::CanMeasure(0, 0, 0));
        CHECK(!WaterJug::CanMeasure(0, 0, 1));
        CHECK(WaterJug::MinSteps(3, 5, 0) == 0);
        CHECK(WaterJug::MinSteps(2, 4, 3) == WaterJug::Invalid);

        SizeType count = 99;
        CHECK(WaterJug::Solve(3, 5, 4, nullptr, 0, count));
        CHECK(count == 0);
        CHECK(WaterJug::Solve(3, 5, 4, nullptr, 8, count));
        CHECK(count == 0);
        WaterJugStep tiny[1] = {};
        CHECK(WaterJug::Solve(3, 5, 4, tiny, 1, count));
        CHECK(count == 1);
        CHECK(tiny[0].A <= 3 && tiny[0].B <= 5);
        CHECK(!WaterJug::Solve(2, 4, 3, tiny, 1, count));

        CHECK_SECTION("数学190 / 约瑟夫环边界");

        CHECK(Josephus::Survivor(0, 3) == 0);
        CHECK(Josephus::Survivor(5, 0) == 0);
        CHECK(Josephus::SurvivorZero(1, 7) == 0);
        CHECK(Josephus::Survivor(1, 7) == 1);

        UInt32 order[8] = {};
        CHECK(Josephus::EliminationOrder(0, 3, nullptr, 0));
        CHECK(!Josephus::EliminationOrder(5, 0, order, 8));
        CHECK(!Josephus::EliminationOrder(5, 2, nullptr, 8));
        CHECK(!Josephus::EliminationOrder(5, 2, order, 4));
        CHECK(Josephus::EliminationOrder(5, 2, order, 5));

        CHECK_SECTION("算法190 / 鸡蛋掉落边界");

        CHECK(EggDropping::MinTrials(0, 0) == 0);
        CHECK(EggDropping::MinTrials(5, 0) == EggDropping::Invalid);
        CHECK(EggDropping::MaxFloors(0, 5) == 0);
        CHECK(EggDropping::MaxFloors(5, 0) == 0);
        CHECK(EggDropping::MaxFloors(1, 5) == 5);
        CHECK(EggDropping::MinTrials(100, 2) == 14);

        CHECK_SECTION("算法190 / 矩阵链边界");

        UInt64 chain[4] = {10, 30, 5, 60};
        CHECK(MatrixChain::MinCost(nullptr, 0) == 0);
        CHECK(MatrixChain::MinCost(nullptr, 3) == MatrixChain::Invalid);
        CHECK(MatrixChain::MinCost(chain, 0) == 0);
        CHECK(MatrixChain::MinCost(chain, 1) == 0);
        CHECK(MatrixChain::MinCost(chain, 2) == 0);
        CHECK(MatrixChain::MinCost(chain, 4) == 4500);

        UInt64 split[16] = {};
        UInt64 cost = 99;
        CHECK(MatrixChain::MinCostChain(nullptr, 0, nullptr, 0, cost));
        CHECK(cost == 0);
        CHECK(!MatrixChain::MinCostChain(nullptr, 3, split, 16, cost));
        CHECK(!MatrixChain::MinCostChain(chain, 4, nullptr, 16, cost));
        CHECK(!MatrixChain::MinCostChain(chain, 4, split, 8, cost));
        CHECK(MatrixChain::MinCostChain(chain, 4, split, 16, cost));
        CHECK(cost == 4500);
    }

    /// <summary>第 190 批入口。</summary>
    void TestRound190()
    {
        CHECK_SECTION("算法190 / 水壶向量");
        for (const ::ASL::Test::Round190JugCase& c : ::ASL::Test::Round190JugCases)
        {
            ReplayJugCase(c);
        }

        CHECK_SECTION("数学190 / 约瑟夫幸存者向量");
        for (const ::ASL::Test::Round190JosephusCase& c :
             ::ASL::Test::Round190JosephusCases)
        {
            ReplayJosephusCase(c);
        }

        CHECK_SECTION("数学190 / 淘汰顺序向量");
        for (const ::ASL::Test::Round190EliminationCase& c :
             ::ASL::Test::Round190EliminationCases)
        {
            ReplayEliminationCase(c);
        }

        CHECK_SECTION("算法190 / 鸡蛋最少试验向量");
        for (const ::ASL::Test::Round190EggMinCase& c : ::ASL::Test::Round190EggMinCases)
        {
            ReplayEggMinCase(c);
        }

        CHECK_SECTION("算法190 / 鸡蛋覆盖楼层向量");
        for (const ::ASL::Test::Round190EggMaxCase& c : ::ASL::Test::Round190EggMaxCases)
        {
            ReplayEggMaxCase(c);
        }

        CHECK_SECTION("算法190 / 矩阵链向量");
        for (const ::ASL::Test::Round190MatrixCase& c : ::ASL::Test::Round190MatrixCases)
        {
            ReplayMatrixCase(c);
        }

        TestBatch190Edges();
    }
}  // namespace
