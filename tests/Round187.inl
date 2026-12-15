// ============================================================================
//  第 187 批：骑士巡游 / Conway 生命游戏 / 井字棋完全信息求解
//  独立 oracle：tools/round187_oracle.py。骑士巡游用 Python 独立 Warnsdorff
//  + 回溯存在性并校验路径；生命游戏逐步演化导出存活集合；井字棋用无剪枝
//  极小极大导出分值与全部最优着法（C++ 只需命中其中一个）。
// ============================================================================

namespace
{
    /// <summary>回放骑士巡游向量并验证路径。</summary>
    void ReplayKnightCase(const ::ASL::Test::Round187KnightCase& c)
    {
        using namespace ::ASL;
        using Algorithms::KnightTour;

        UInt32 path[64] = {};
        const bool found = KnightTour::FindTour(c.Width, c.Height, c.StartX, c.StartY, path, 64);
        if (found != (c.Found != 0))
        {
            std::printf("  [KNIGHT] %s: found=%d want %d\n", c.Name,
                        found ? 1 : 0, c.Found);
        }
        CHECK(found == (c.Found != 0));

        if (found)
        {
            const SizeType cells = static_cast<SizeType>(c.Width) * c.Height;
            CHECK(path[0] == c.StartY * c.Width + c.StartX);
            bool seen[64] = {};
            for (SizeType i = 0; i < cells; ++i)
            {
                const UInt32 cell = path[i];
                CHECK(cell < cells);
                CHECK(!seen[cell]);
                seen[cell] = true;
                if (i != 0)
                {
                    const Int32 previousX = static_cast<Int32>(path[i - 1] % c.Width);
                    const Int32 previousY = static_cast<Int32>(path[i - 1] / c.Width);
                    const Int32 currentX = static_cast<Int32>(cell % c.Width);
                    const Int32 currentY = static_cast<Int32>(cell / c.Width);
                    const Int32 dx = currentX > previousX ? currentX - previousX : previousX - currentX;
                    const Int32 dy = currentY > previousY ? currentY - previousY : previousY - currentY;
                    CHECK(dx * dx + dy * dy == 5);
                }
            }
        }

        // 容量不足时仍返回同样的存在性结论，并只写前缀。
        UInt32 prefix[4] = {};
        CHECK(KnightTour::FindTour(c.Width, c.Height, c.StartX, c.StartY, prefix, 4) == found);
        if (found)
        {
            CHECK(prefix[0] == path[0]);
        }
    }

    /// <summary>回放生命游戏向量。</summary>
    void ReplayLifeCase(const ::ASL::Test::Round187LifeCase& c)
    {
        using namespace ::ASL;
        using Algorithms::GameOfLife;

        GameOfLife life(c.Width, c.Height, c.Toroidal != 0);
        for (UInt32 i = 0; i < c.InitialCount && i < 128; ++i)
        {
            life.Set(c.Initial[i][0], c.Initial[i][1], true);
        }
        life.StepN(c.Steps);

        CHECK(life.Width() == c.Width);
        CHECK(life.Height() == c.Height);
        CHECK(life.Toroidal() == (c.Toroidal != 0));
        CHECK(life.Generation() == c.Steps);
        if (life.Population() != c.ExpectedCount)
        {
            std::printf("  [LIFE] %s: population got %u want %u\n", c.Name,
                        static_cast<unsigned>(life.Population()),
                        static_cast<unsigned>(c.ExpectedCount));
        }
        CHECK(life.Population() == c.ExpectedCount);

        UInt8 expected[64] = {};
        for (UInt32 i = 0; i < c.ExpectedCount && i < 128; ++i)
        {
            const UInt32 x = c.Expected[i][0];
            const UInt32 y = c.Expected[i][1];
            CHECK(x < c.Width && y < c.Height);
            expected[static_cast<SizeType>(y) * c.Width + x] = 1;
        }
        for (UInt32 y = 0; y < c.Height; ++y)
        {
            for (UInt32 x = 0; x < c.Width; ++x)
            {
                const bool want = expected[static_cast<SizeType>(y) * c.Width + x] != 0;
                bool match = life.Alive(x, y) == want;
                if (!match)
                {
                    std::printf("  [LIFE] %s: cell (%u,%u) mismatch\n", c.Name,
                                static_cast<unsigned>(x), static_cast<unsigned>(y));
                }
                CHECK(match);
            }
        }
    }

    /// <summary>回放井字棋向量。</summary>
    void ReplayTicCase(const ::ASL::Test::Round187TicCase& c)
    {
        using namespace ::ASL;
        using Algorithms::TicTacToeSolver;

        const bool valid = TicTacToeSolver::IsValid(c.Board);
        CHECK(valid == (c.ExpectedScore != TicTacToeSolver::InvalidScore));
        CHECK(TicTacToeSolver::Score(c.Board, c.Player) == c.ExpectedScore);

        Int32 score = 0;
        const Int32 move = TicTacToeSolver::BestMove(c.Board, c.Player, score);
        if (score != c.ExpectedScore)
        {
            std::printf("  [TIC] %s: score got %d want %d\n", c.Name,
                        static_cast<int>(score), c.ExpectedScore);
        }
        CHECK(score == c.ExpectedScore);

        if (c.OptimalMask == 0)
        {
            CHECK(move == TicTacToeSolver::InvalidMove);
        }
        else
        {
            CHECK(move >= 0 && move < 9);
            CHECK(((c.OptimalMask >> move) & 1u) != 0);
            CHECK(c.Board[move] == '.');
        }
        CHECK(TicTacToeSolver::BestMove(c.Board, c.Player) == move);

        // 落入着法后，换手视角的分值必须与原分值互为相反数。
        if (move >= 0)
        {
            char next[10] = {};
            for (UInt32 i = 0; i < 9; ++i)
            {
                next[i] = c.Board[i];
            }
            next[move] = c.Player;
            const char opponent = (c.Player == 'X') ? 'O' : 'X';
            CHECK(TicTacToeSolver::Score(next, opponent) == -c.ExpectedScore);
        }

        // 非法玩家/空指针。
        CHECK(TicTacToeSolver::Score(c.Board, 'Z') == TicTacToeSolver::InvalidScore);
        CHECK(TicTacToeSolver::BestMove(c.Board, 'Z') == TicTacToeSolver::InvalidMove);
        CHECK(TicTacToeSolver::Score(nullptr, 'X') == TicTacToeSolver::InvalidScore);
        CHECK(!TicTacToeSolver::IsValid(nullptr));
    }

    /// <summary>三个模块的边界语义。</summary>
    void TestPuzzleEdges()
    {
        using namespace ::ASL;
        CHECK_SECTION("算法187 / 骑士巡游边界");

        UInt32 path[64] = {};
        CHECK(!Algorithms::KnightTour::FindTour(0, 5, 0, 0, path, 64));
        CHECK(!Algorithms::KnightTour::FindTour(5, 0, 0, 0, path, 64));
        CHECK(!Algorithms::KnightTour::FindTour(4, 4, 4, 0, path, 64));
        CHECK(!Algorithms::KnightTour::FindTour(4, 4, 0, 4, path, 64));
        // 9×9 = 81 个格子，超过 64 上限。
        CHECK(!Algorithms::KnightTour::FindTour(9, 9, 0, 0, path, 64));
        // 空输出指针不影响存在性判断。
        CHECK(Algorithms::KnightTour::FindTour(1, 1, 0, 0, nullptr, 0));

        CHECK_SECTION("算法187 / 生命游戏边界");

        Algorithms::GameOfLife life(3, 3, false);
        life.Set(0, 0, true);
        life.Set(9, 9, true);  // 越界忽略
        CHECK(life.Alive(0, 0));
        CHECK(!life.Alive(1, 0));
        CHECK(!life.Alive(9, 9));
        CHECK(life.Population() == 1);
        life.Step();
        CHECK(life.Generation() == 1);
        CHECK(!life.Alive(0, 0));  // 孤立单细胞死亡
        CHECK(life.Population() == 0);
        life.Clear();
        CHECK(life.Generation() == 0);
        CHECK(life.Population() == 0);

        Algorithms::GameOfLife empty(0, 0, true);
        empty.Step();
        CHECK(empty.Generation() == 1);
        CHECK(empty.Population() == 0);
        CHECK(!empty.Alive(0, 0));

        CHECK_SECTION("算法187 / 井字棋边界");

        const char fullDraw[10] = "XOXXOOOXX";
        CHECK(Algorithms::TicTacToeSolver::Score(fullDraw, 'X') ==
              Algorithms::TicTacToeSolver::DrawScore);
        CHECK(Algorithms::TicTacToeSolver::BestMove(fullDraw, 'X') ==
              Algorithms::TicTacToeSolver::InvalidMove);

        const char xWin[10] = "XXXOO....";
        Int32 score = 0;
        CHECK(Algorithms::TicTacToeSolver::BestMove(xWin, 'X', score) ==
              Algorithms::TicTacToeSolver::InvalidMove);
        CHECK(score == 1);
        CHECK(Algorithms::TicTacToeSolver::Score(xWin, 'O') == -1);

        const char invalidBoth[10] = "XXXOOO...";
        CHECK(!Algorithms::TicTacToeSolver::IsValid(invalidBoth));
        CHECK(Algorithms::TicTacToeSolver::Score(invalidBoth, 'X') ==
              Algorithms::TicTacToeSolver::InvalidScore);
    }

    /// <summary>第 187 批入口。</summary>
    void TestRound187()
    {
        CHECK_SECTION("算法187 / 骑士巡游向量");
        for (const ::ASL::Test::Round187KnightCase& c : ::ASL::Test::Round187KnightCases)
        {
            ReplayKnightCase(c);
        }

        CHECK_SECTION("算法187 / 生命游戏向量");
        for (const ::ASL::Test::Round187LifeCase& c : ::ASL::Test::Round187LifeCases)
        {
            ReplayLifeCase(c);
        }

        CHECK_SECTION("算法187 / 井字棋向量");
        for (const ::ASL::Test::Round187TicCase& c : ::ASL::Test::Round187TicCases)
        {
            ReplayTicCase(c);
        }

        TestPuzzleEdges();
    }
}  // namespace
