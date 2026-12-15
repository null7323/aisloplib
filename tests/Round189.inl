// ============================================================================
//  第 189 批：硬币数论 / 无偏组合游戏 / RDP 折线简化
//  独立 oracle：tools/round189_oracle.py。扩展 gcd 与线性方程用 Python 独立
//  实现并验证恒等式；可表示性与不可表示上界用背包 DP；减法游戏用递归 mex；
//  RDP 用递归实现并验证误差界与保留掩码。
// ============================================================================

namespace
{
    /// <summary>回放扩展 gcd 向量并验证恒等式。</summary>
    void ReplayGcdCase(const ::ASL::Test::Round189GcdCase& c)
    {
        using namespace ::ASL;
        using Mathematics::CoinProblem;

        Int64 x = 0;
        Int64 y = 0;
        const Int64 g = CoinProblem::ExtendedGcd(c.A, c.B, x, y);
        if (g != c.G)
        {
            std::printf("  [GCD] %lld,%lld: got %lld want %lld\n",
                        static_cast<long long>(c.A), static_cast<long long>(c.B),
                        static_cast<long long>(g), static_cast<long long>(c.G));
        }
        CHECK(g == c.G);
        CHECK(g >= 0);
        CHECK(c.A * x + c.B * y == g);
    }

    /// <summary>回放线性丢番图向量并验证解。</summary>
    void ReplayLinearCase(const ::ASL::Test::Round189LinearCase& c)
    {
        using namespace ::ASL;
        using Mathematics::CoinProblem;

        Int64 x = 0;
        Int64 y = 0;
        const bool solvable = CoinProblem::SolveLinear(c.A, c.B, c.C, x, y);
        CHECK(solvable == (c.Solvable != 0));
        if (solvable)
        {
            CHECK(c.A * x + c.B * y == c.C);
        }
    }

    /// <summary>回放硬币可表示性与不可表示上界向量。</summary>
    void ReplayCoinCase(const ::ASL::Test::Round189CoinCase& c)
    {
        using namespace ::ASL;
        using Mathematics::CoinProblem;

        UInt32 coins[8] = {};
        for (UInt32 i = 0; i < c.Count && i < 8; ++i)
        {
            coins[i] = c.Coins[i];
        }

        const bool representable = CoinProblem::IsRepresentable(coins, c.Count, c.Amount);
        const UInt32 largest = CoinProblem::LargestNonRepresentable(coins, c.Count, c.Limit);
        if (representable != (c.Representable != 0) || largest != c.Largest)
        {
            std::printf("  [COIN] %s: got %d/%u want %d/%u\n", c.Name,
                        representable ? 1 : 0, static_cast<unsigned>(largest),
                        c.Representable, static_cast<unsigned>(c.Largest));
        }
        CHECK(representable == (c.Representable != 0));
        CHECK(largest == c.Largest);

        if (largest != CoinProblem::Invalid)
        {
            CHECK(largest <= c.Limit);
            // 上界本身不可表示，其后到 limit 的值全部可表示。
            CHECK(!CoinProblem::IsRepresentable(coins, c.Count, largest));
            for (UInt32 value = largest + 1; value <= c.Limit; ++value)
            {
                CHECK(CoinProblem::IsRepresentable(coins, c.Count, value));
            }
        }
    }

    /// <summary>回放两币 Frobenius 向量。</summary>
    void ReplayFrobeniusCase(const ::ASL::Test::Round189FrobeniusCase& c)
    {
        using namespace ::ASL;
        using Mathematics::CoinProblem;

        const UInt64 got = CoinProblem::FrobeniusNumber(c.A, c.B);
        if (got != c.Expected)
        {
            std::printf("  [FROB] %u,%u: got %llu want %llu\n",
                        static_cast<unsigned>(c.A), static_cast<unsigned>(c.B),
                        static_cast<unsigned long long>(got),
                        static_cast<unsigned long long>(c.Expected));
        }
        CHECK(got == c.Expected);
    }

    /// <summary>回放 Nim 向量并校验必胜着法归零。</summary>
    void ReplayNimCase(const ::ASL::Test::Round189NimCase& c)
    {
        using namespace ::ASL;
        using Algorithms::ImpartialGames;

        UInt32 heaps[8] = {};
        for (UInt32 i = 0; i < c.Count && i < 8; ++i)
        {
            heaps[i] = c.Heaps[i];
        }

        CHECK(ImpartialGames::NimXor(heaps, c.Count) == c.Xor);
        CHECK(ImpartialGames::NimWinning(heaps, c.Count) == (c.Winning != 0));

        UInt32 heapIndex = 0xFFFFFFFFu;
        UInt32 newSize = 0;
        const bool hasMove = ImpartialGames::NimBestMove(heaps, c.Count, heapIndex, newSize);
        CHECK(hasMove == (c.Winning != 0));
        if (hasMove)
        {
            CHECK(heapIndex < c.Count);
            CHECK(newSize < heaps[heapIndex]);
            CHECK(newSize == (heaps[heapIndex] ^ c.Xor));
            heaps[heapIndex] = newSize;
            CHECK(ImpartialGames::NimXor(heaps, c.Count) == 0);
            CHECK(!ImpartialGames::NimWinning(heaps, c.Count));
        }
    }

    /// <summary>回放减法游戏向量并校验 Grundy 与胜负一致。</summary>
    void ReplaySubtractionCase(const ::ASL::Test::Round189SubtractionCase& c)
    {
        using namespace ::ASL;
        using Algorithms::ImpartialGames;

        UInt32 moves[6] = {};
        for (UInt32 i = 0; i < c.MoveCount && i < 6; ++i)
        {
            moves[i] = c.Moves[i];
        }

        const bool winning = ImpartialGames::SubtractionGameWinning(moves, c.MoveCount, c.Stones);
        const UInt32 grundy = ImpartialGames::SubtractionGameGrundy(moves, c.MoveCount, c.Stones);
        if (winning != (c.Winning != 0) || grundy != c.Grundy)
        {
            std::printf("  [SUB] %s n=%u: got %d/%u want %d/%u\n", c.Name,
                        static_cast<unsigned>(c.Stones), winning ? 1 : 0,
                        static_cast<unsigned>(grundy), c.Winning,
                        static_cast<unsigned>(c.Grundy));
        }
        CHECK(winning == (c.Winning != 0));
        CHECK(grundy == c.Grundy);
        CHECK(winning == (grundy != 0));
    }

    /// <summary>回放 RDP 折线简化向量并校验保留掩码。</summary>
    void ReplayPolylineCase(const ::ASL::Test::Round189PolylineCase& c)
    {
        using namespace ::ASL;
        using Algorithms::PolylineSimplification;
        using Algorithms::SimplificationPoint;

        SimplificationPoint points[32] = {};
        for (UInt32 i = 0; i < c.Count && i < 32; ++i)
        {
            points[i].X = c.Points[i].X;
            points[i].Y = c.Points[i].Y;
        }

        bool keep[32] = {};
        const SizeType kept = PolylineSimplification::RamerDouglasPeucker(
            points, c.Count, c.Tolerance, keep);
        CHECK(static_cast<UInt32>(kept) == c.Kept);
        CHECK(keep[0]);
        CHECK(keep[c.Count - 1]);
        for (UInt32 i = 0; i < c.Count; ++i)
        {
            const bool expectedKept = ((c.KeepMask >> i) & 1u) != 0;
            if (keep[i] != expectedKept)
            {
                std::printf("  [RDP] %s idx %u: got %d want %d\n", c.Name,
                            static_cast<unsigned>(i), keep[i] ? 1 : 0, expectedKept ? 1 : 0);
            }
            CHECK(keep[i] == expectedKept);
        }
    }

    /// <summary>三个模块的边界语义。</summary>
    void TestBatch189Edges()
    {
        using namespace ::ASL;
        using Algorithms::ImpartialGames;
        using Algorithms::PolylineSimplification;
        using Algorithms::SimplificationPoint;
        using Mathematics::CoinProblem;

        CHECK_SECTION("数学189 / 硬币数论边界");

        Int64 x = 7;
        Int64 y = 7;
        CHECK(CoinProblem::ExtendedGcd(0, 0, x, y) == 0);
        CHECK(x == 0);
        CHECK(y == 0);
        CHECK(CoinProblem::SolveLinear(0, 0, 0, x, y));
        CHECK(x == 0 && y == 0);
        CHECK(!CoinProblem::SolveLinear(0, 0, 4, x, y));

        CHECK(CoinProblem::FrobeniusNumber(0, 5) == CoinProblem::InvalidFrobenius);
        CHECK(CoinProblem::FrobeniusNumber(6, 9) == CoinProblem::InvalidFrobenius);
        CHECK(CoinProblem::FrobeniusNumber(3, 5) == 7ull);

        CHECK(!CoinProblem::IsRepresentable(nullptr, 3, 5));
        CHECK(CoinProblem::IsRepresentable(nullptr, 0, 0));
        CHECK(!CoinProblem::IsRepresentable(nullptr, 0, 5));
        CHECK(CoinProblem::LargestNonRepresentable(nullptr, 0, 10) == CoinProblem::Invalid);
        CHECK(CoinProblem::LargestNonRepresentable(nullptr, 3, 10) == CoinProblem::Invalid);

        UInt32 zeroOnly[1] = {0};
        CHECK(CoinProblem::LargestNonRepresentable(zeroOnly, 1, 10) == CoinProblem::Invalid);
        CHECK(!CoinProblem::IsRepresentable(zeroOnly, 1, 3));

        CHECK_SECTION("算法189 / 无偏博弈边界");

        UInt32 one[1] = {1u};
        CHECK(ImpartialGames::NimXor(nullptr, 5) == 0);
        CHECK(!ImpartialGames::NimWinning(nullptr, 5));
        UInt32 index = 0;
        UInt32 size = 0;
        CHECK(!ImpartialGames::NimBestMove(nullptr, 5, index, size));
        CHECK(ImpartialGames::NimBestMove(one, 1, index, size));
        CHECK(index == 0 && size == 0);
        CHECK(!ImpartialGames::NimBestMove(one, 0, index, size));

        CHECK(!ImpartialGames::SubtractionGameWinning(nullptr, 1, 5));
        CHECK(!ImpartialGames::SubtractionGameWinning(one, 0, 5));
        CHECK(ImpartialGames::SubtractionGameGrundy(nullptr, 1, 5) == 0);
        UInt32 badMoves[2] = {0u, 2u};
        CHECK(!ImpartialGames::SubtractionGameWinning(badMoves, 2, 5));
        CHECK(ImpartialGames::SubtractionGameGrundy(badMoves, 2, 5) == 0);
        CHECK(!ImpartialGames::SubtractionGameWinning(one, 1, 0));
        CHECK(ImpartialGames::SubtractionGameGrundy(one, 1, 0) == 0);

        CHECK_SECTION("算法189 / RDP 折线简化边界");

        bool keep[8] = {};
        CHECK(PolylineSimplification::RamerDouglasPeucker(nullptr, 4, 1.0, keep) == 0);
        SimplificationPoint pts[8] = {};
        CHECK(PolylineSimplification::RamerDouglasPeucker(pts, 0, 1.0, keep) == 0);
        CHECK(PolylineSimplification::RamerDouglasPeucker(pts, 4, 1.0, nullptr) == 0);

        pts[0] = {0.0, 0.0};
        CHECK(PolylineSimplification::RamerDouglasPeucker(pts, 1, 1.0, keep) == 1);
        CHECK(keep[0]);
        pts[1] = {5.0, 5.0};
        CHECK(PolylineSimplification::RamerDouglasPeucker(pts, 2, 1.0, keep) == 2);
        CHECK(keep[0] && keep[1]);

        // 负误差按 0 处理：三点折线的中间点必被保留。
        pts[0] = {0.0, 0.0};
        pts[1] = {1.0, 1.0};
        pts[2] = {2.0, 0.0};
        CHECK(PolylineSimplification::RamerDouglasPeucker(pts, 3, -5.0, keep) == 3);
        CHECK(keep[0] && keep[1] && keep[2]);
        // 误差足够大时只剩首尾。
        CHECK(PolylineSimplification::RamerDouglasPeucker(pts, 3, 10.0, keep) == 2);
        CHECK(keep[0] && keep[2] && !keep[1]);
    }

    /// <summary>第 189 批入口。</summary>
    void TestRound189()
    {
        CHECK_SECTION("数学189 / 扩展 gcd 向量");
        for (const ::ASL::Test::Round189GcdCase& c : ::ASL::Test::Round189GcdCases)
        {
            ReplayGcdCase(c);
        }

        CHECK_SECTION("数学189 / 线性丢番图向量");
        for (const ::ASL::Test::Round189LinearCase& c : ::ASL::Test::Round189LinearCases)
        {
            ReplayLinearCase(c);
        }

        CHECK_SECTION("数学189 / 硬币可表示向量");
        for (const ::ASL::Test::Round189CoinCase& c : ::ASL::Test::Round189CoinCases)
        {
            ReplayCoinCase(c);
        }

        CHECK_SECTION("数学189 / Frobenius 向量");
        for (const ::ASL::Test::Round189FrobeniusCase& c : ::ASL::Test::Round189FrobeniusCases)
        {
            ReplayFrobeniusCase(c);
        }

        CHECK_SECTION("算法189 / Nim 向量");
        for (const ::ASL::Test::Round189NimCase& c : ::ASL::Test::Round189NimCases)
        {
            ReplayNimCase(c);
        }

        CHECK_SECTION("算法189 / 减法游戏向量");
        for (const ::ASL::Test::Round189SubtractionCase& c :
             ::ASL::Test::Round189SubtractionCases)
        {
            ReplaySubtractionCase(c);
        }

        CHECK_SECTION("算法189 / RDP 折线简化向量");
        for (const ::ASL::Test::Round189PolylineCase& c : ::ASL::Test::Round189PolylineCases)
        {
            ReplayPolylineCase(c);
        }

        TestBatch189Edges();
    }
}  // namespace
