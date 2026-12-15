// ============================================================================
//  第 188 批：8 数码 / 一维装箱 / 排列字典序编号
//  独立 oracle：tools/round188_oracle.py。8 数码用 Python BFS 求最短步数；
//  装箱用独立模拟 + 回溯最优（C++ 用子集 DP）；排列用 itertools 枚举下标
//  与阶乘进制贪心，并做 rank/unrank 往返。
// ============================================================================

namespace
{
    /// <summary>回放 8 数码向量并逐移动验证终点。</summary>
    void ReplaySlidingCase(const ::ASL::Test::Round188SlidingCase& c)
    {
        using namespace ::ASL;
        using Algorithms::SlidingPuzzle;
        using Algorithms::SlidingPuzzleStatus;

        UInt8 start[9] = {};
        UInt8 goal[9] = {};
        for (UInt32 i = 0; i < 9; ++i)
        {
            start[i] = c.Start[i];
            goal[i] = c.Goal[i];
        }

        UInt8 moves[64] = {};
        SizeType moveCount = 0;
        const SlidingPuzzleStatus status =
            SlidingPuzzle::Solve(start, goal, moves, 64, moveCount);
        if (static_cast<int>(status) != c.Status)
        {
            std::printf("  [SLIDE] %s: status got %s want %d\n", c.Name,
                        SlidingPuzzleStatusName(status), c.Status);
        }
        CHECK(static_cast<int>(status) == c.Status);

        if (status == SlidingPuzzleStatus::Solved)
        {
            CHECK(moveCount == c.Length);
            CHECK(SlidingPuzzle::IsSolvable(start, goal));

            UInt8 board[9] = {};
            for (UInt32 i = 0; i < 9; ++i)
            {
                board[i] = start[i];
            }
            bool legal = true;
            for (SizeType i = 0; i < moveCount; ++i)
            {
                UInt32 blank = 9;
                for (UInt32 k = 0; k < 9; ++k)
                {
                    if (board[k] == 0)
                    {
                        blank = k;
                        break;
                    }
                }
                if (blank == 9 || moves[i] > 3)
                {
                    legal = false;
                    break;
                }
                static constexpr Int32 kDx[4] = {0, 1, 0, -1};
                static constexpr Int32 kDy[4] = {-1, 0, 1, 0};
                const Int32 x = static_cast<Int32>(blank % 3) + kDx[moves[i]];
                const Int32 y = static_cast<Int32>(blank / 3) + kDy[moves[i]];
                if (x < 0 || y < 0 || x >= 3 || y >= 3)
                {
                    legal = false;
                    break;
                }
                const UInt32 target = static_cast<UInt32>(y) * 3 + static_cast<UInt32>(x);
                board[blank] = board[target];
                board[target] = 0;
            }
            CHECK(legal);
            for (UInt32 i = 0; i < 9; ++i)
            {
                CHECK(board[i] == goal[i]);
            }

            // 容量不足时步数不变，前缀一致。
            UInt8 prefix[4] = {};
            SizeType prefixCount = 0;
            CHECK(SlidingPuzzle::Solve(start, goal, prefix, 4, prefixCount) ==
                  SlidingPuzzleStatus::Solved);
            CHECK(prefixCount == moveCount);
            if (moveCount != 0)
            {
                CHECK(prefix[0] == moves[0]);
            }
        }
        else if (status == SlidingPuzzleStatus::Unsolvable)
        {
            CHECK(!SlidingPuzzle::IsSolvable(start, goal));
        }
    }

    /// <summary>回放装箱向量。</summary>
    void ReplayBinCase(const ::ASL::Test::Round188BinCase& c)
    {
        using namespace ::ASL;
        using Algorithms::BinPacking;

        UInt32 items[13] = {};
        for (UInt32 i = 0; i < c.Count && i < 13; ++i)
        {
            items[i] = c.Items[i];
        }

        const UInt32 ffd = BinPacking::FirstFitDecreasing(items, c.Count, c.Capacity);
        const UInt32 bfd = BinPacking::BestFitDecreasing(items, c.Count, c.Capacity);
        const UInt32 lower = BinPacking::LowerBound(items, c.Count, c.Capacity);
        const UInt32 optimal = BinPacking::Optimal(items, c.Count, c.Capacity);
        if (ffd != c.Ffd || bfd != c.Bfd || lower != c.LowerBound || optimal != c.Optimal)
        {
            std::printf("  [BIN] %s: got %u/%u/%u/%u want %u/%u/%u/%u\n", c.Name,
                        static_cast<unsigned>(ffd), static_cast<unsigned>(bfd),
                        static_cast<unsigned>(lower), static_cast<unsigned>(optimal),
                        static_cast<unsigned>(c.Ffd), static_cast<unsigned>(c.Bfd),
                        static_cast<unsigned>(c.LowerBound), static_cast<unsigned>(c.Optimal));
        }
        CHECK(ffd == c.Ffd);
        CHECK(bfd == c.Bfd);
        CHECK(lower == c.LowerBound);
        CHECK(optimal == c.Optimal);

        if (optimal != BinPacking::Invalid)
        {
            CHECK(lower <= optimal);
            CHECK(optimal <= ffd);
            CHECK(optimal <= bfd);
        }
    }

    /// <summary>回放排列 rank 向量。</summary>
    void ReplayRankCase(const ::ASL::Test::Round188RankCase& c)
    {
        using namespace ::ASL;
        using Mathematics::PermutationRank;

        UInt32 permutation[20] = {};
        for (UInt32 i = 0; i < c.Count && i < 20; ++i)
        {
            permutation[i] = c.Permutation[i];
        }
        UInt64 rank = 0;
        CHECK(PermutationRank::Rank(permutation, c.Count, rank));
        CHECK(rank == c.Rank);
        CHECK(PermutationRank::Factorial(c.Count) > c.Rank);

        UInt32 restored[20] = {};
        CHECK(PermutationRank::Unrank(c.Rank, c.Count, restored));
        for (UInt32 i = 0; i < c.Count; ++i)
        {
            CHECK(restored[i] == permutation[i]);
        }
    }

    /// <summary>回放排列 unrank 向量。</summary>
    void ReplayUnrankCase(const ::ASL::Test::Round188UnrankCase& c)
    {
        using namespace ::ASL;
        using Mathematics::PermutationRank;

        UInt32 permutation[20] = {};
        CHECK(PermutationRank::Unrank(c.Rank, c.Count, permutation));
        for (UInt32 i = 0; i < c.Count; ++i)
        {
            bool match = permutation[i] == c.Permutation[i];
            if (!match)
            {
                std::printf("  [UNRANK] %s: index %u got %u want %u\n", c.Name,
                            static_cast<unsigned>(i), static_cast<unsigned>(permutation[i]),
                            static_cast<unsigned>(c.Permutation[i]));
            }
            CHECK(match);
        }
        UInt64 roundtrip = 0;
        CHECK(PermutationRank::Rank(permutation, c.Count, roundtrip));
        CHECK(roundtrip == c.Rank);
    }

    /// <summary>三个模块的边界语义。</summary>
    void TestBatch188Edges()
    {
        using namespace ::ASL;
        CHECK_SECTION("算法188 / 8 数码边界");

        UInt8 board[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
        UInt8 goal[9] = {1, 2, 3, 4, 5, 6, 7, 8, 0};
        UInt8 moves[8] = {};
        SizeType count = 0;
        CHECK(Algorithms::SlidingPuzzle::Solve(nullptr, goal, moves, 8, count) ==
              Algorithms::SlidingPuzzleStatus::InvalidInput);
        CHECK(Algorithms::SlidingPuzzle::Solve(board, nullptr, moves, 8, count) ==
              Algorithms::SlidingPuzzleStatus::InvalidInput);
        UInt8 duplicate[9] = {0, 1, 2, 3, 4, 5, 6, 7, 7};
        CHECK(Algorithms::SlidingPuzzle::Solve(duplicate, goal, moves, 8, count) ==
              Algorithms::SlidingPuzzleStatus::InvalidInput);
        CHECK(!Algorithms::SlidingPuzzle::IsSolvable(duplicate, goal));

        CHECK_SECTION("算法188 / 装箱边界");

        UInt32 none[1] = {0};
        CHECK(Algorithms::BinPacking::FirstFitDecreasing(nullptr, 0, 10) == 0);
        CHECK(Algorithms::BinPacking::Optimal(nullptr, 0, 10) == 0);
        CHECK(Algorithms::BinPacking::LowerBound(nullptr, 0, 10) == 0);
        CHECK(Algorithms::BinPacking::FirstFitDecreasing(none, 0, 10) == 0);
        CHECK(Algorithms::BinPacking::Optimal(none, 1, 0) == 0);

        UInt32 tooBig[2] = {1, 11};
        CHECK(Algorithms::BinPacking::FirstFitDecreasing(tooBig, 2, 10) ==
              Algorithms::BinPacking::Invalid);
        CHECK(Algorithms::BinPacking::BestFitDecreasing(tooBig, 2, 10) ==
              Algorithms::BinPacking::Invalid);
        CHECK(Algorithms::BinPacking::LowerBound(tooBig, 2, 10) ==
              Algorithms::BinPacking::Invalid);
        CHECK(Algorithms::BinPacking::Optimal(tooBig, 2, 10) ==
              Algorithms::BinPacking::Invalid);

        UInt32 thirteen[13] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
        CHECK(Algorithms::BinPacking::Optimal(thirteen, 13, 5) ==
              Algorithms::BinPacking::Invalid);
        CHECK(Algorithms::BinPacking::FirstFitDecreasing(thirteen, 13, 5) == 3);

        CHECK_SECTION("数学188 / 排列编号边界");

        CHECK(Algorithms::BinPacking::Invalid == 0xFFFFFFFFu);
        CHECK(Mathematics::PermutationRank::Factorial(0) == 1);
        CHECK(Mathematics::PermutationRank::Factorial(1) == 1);
        CHECK(Mathematics::PermutationRank::Factorial(5) == 120);
        CHECK(Mathematics::PermutationRank::Factorial(10) == 3628800ull);
        CHECK(Mathematics::PermutationRank::Factorial(20) == 2432902008176640000ull);
        CHECK(Mathematics::PermutationRank::Factorial(21) == 0);

        UInt32 valid[3] = {2, 0, 1};
        UInt64 rank = 0;
        CHECK(Mathematics::PermutationRank::Rank(valid, 3, rank));
        CHECK(rank == 4);

        UInt32 duplicatePerm[3] = {0, 0, 1};
        CHECK(!Mathematics::PermutationRank::Rank(duplicatePerm, 3, rank));
        UInt32 outOfRange[3] = {0, 1, 3};
        CHECK(!Mathematics::PermutationRank::Rank(outOfRange, 3, rank));
        CHECK(!Mathematics::PermutationRank::Rank(nullptr, 3, rank));
        CHECK(Mathematics::PermutationRank::Rank(nullptr, 0, rank));
        CHECK(rank == 0);

        UInt32 restored[3] = {};
        CHECK(Mathematics::PermutationRank::Unrank(6, 3, restored) == false);
        CHECK(Mathematics::PermutationRank::Unrank(5, 3, restored));
        CHECK(restored[0] == 2 && restored[1] == 1 && restored[2] == 0);
        CHECK(!Mathematics::PermutationRank::Unrank(0, 21, restored));
        CHECK(Mathematics::PermutationRank::Unrank(0, 0, nullptr));
        CHECK(!Mathematics::PermutationRank::Unrank(1, 0, nullptr));
    }

    /// <summary>第 188 批入口。</summary>
    void TestRound188()
    {
        CHECK_SECTION("算法188 / 8 数码向量");
        for (const ::ASL::Test::Round188SlidingCase& c : ::ASL::Test::Round188SlidingCases)
        {
            ReplaySlidingCase(c);
        }

        CHECK_SECTION("算法188 / 装箱向量");
        for (const ::ASL::Test::Round188BinCase& c : ::ASL::Test::Round188BinCases)
        {
            ReplayBinCase(c);
        }

        CHECK_SECTION("数学188 / 排列 rank 向量");
        for (const ::ASL::Test::Round188RankCase& c : ::ASL::Test::Round188RankCases)
        {
            ReplayRankCase(c);
        }

        CHECK_SECTION("数学188 / 排列 unrank 向量");
        for (const ::ASL::Test::Round188UnrankCase& c : ::ASL::Test::Round188UnrankCases)
        {
            ReplayUnrankCase(c);
        }

        TestBatch188Edges();
    }
}  // namespace
