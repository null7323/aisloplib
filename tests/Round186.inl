// ============================================================================
//  第 186 批：区间调度 / 双调排序 / 完美迷宫 / 整数划分计数
//  独立 oracle：tools/round186_oracle.py。区间四问用 2^n 子集枚举与端点扫描，
//  排序真值来自 Python sorted，迷宫用同规格参考生成器 + 连通性/边数校验 +
//  独立 BFS，划分计数用无界/0-1 背包、全奇数部分互查与枚举小 n。
// ============================================================================

namespace
{
    /// <summary>回放区间调度向量。</summary>
    void ReplayIntervalCase(const ::ASL::Test::Round186IntervalCase& c)
    {
        using namespace ::ASL;
        using Algorithms::Interval;
        using Algorithms::IntervalScheduling;

        Interval intervals[12] = {};
        Int64 weights[12] = {};
        for (UInt32 i = 0; i < c.Count && i < 12; ++i)
        {
            intervals[i].Start = static_cast<Int64>(c.Intervals[i].Start);
            intervals[i].End = static_cast<Int64>(c.Intervals[i].End);
            weights[i] = static_cast<Int64>(c.Weights[i]);
        }

        SizeType selected[12] = {};
        const SizeType chosen = IntervalScheduling::MaxNonOverlapping(
            intervals, c.Count, selected, 12);
        if (chosen != c.MaxNonOverlapping)
        {
            std::printf("  [INTERVAL] %s: max non-overlap got %llu want %u\n",
                        c.Name, static_cast<unsigned long long>(chosen),
                        static_cast<unsigned>(c.MaxNonOverlapping));
        }
        CHECK(chosen == c.MaxNonOverlapping);
        CHECK(chosen == IntervalScheduling::MaxNonOverlapping(intervals, c.Count, nullptr, 0));

        // 选出的下标必须有效且两两不重叠（半开区间）。
        for (SizeType i = 0; i < chosen; ++i)
        {
            CHECK(selected[i] < c.Count);
            for (SizeType j = 0; j < i; ++j)
            {
                const Interval& left = intervals[selected[i]];
                const Interval& right = intervals[selected[j]];
                CHECK(left.End <= right.Start || right.End <= left.Start);
            }
        }

        CHECK(IntervalScheduling::WeightedMaxValue(intervals, weights, c.Count) ==
              static_cast<Int64>(c.Weighted));
        CHECK(IntervalScheduling::MinMeetingRooms(intervals, c.Count) == c.Rooms);
        CHECK(IntervalScheduling::StabCount(intervals, c.Count,
                                            static_cast<Int64>(c.QueryPoint)) == c.Stab);
    }

    /// <summary>回放双调排序向量。</summary>
    template <typename Compare>
    void ReplaySortWith(const ::ASL::Test::Round186SortCase& c)
    {
        using namespace ::ASL;
        int values[32] = {};
        for (UInt32 i = 0; i < c.Count && i < 32; ++i)
        {
            values[i] = c.Values[i];
        }
        int expected[32] = {};
        for (UInt32 i = 0; i < c.Count && i < 32; ++i)
        {
            expected[i] = c.Expected[i];
        }

        Algorithms::BitonicSort<int, Compare> sorter;
        if (c.PowerOfTwo != 0)
        {
            CHECK(sorter.SortPowerOfTwo(values, c.Count));
        }
        else
        {
            sorter.Sort(values, c.Count);
        }
        for (UInt32 i = 0; i < c.Count; ++i)
        {
            if (values[i] != expected[i])
            {
                std::printf("  [SORT] %s: index %u got %d want %d\n",
                            c.Name, static_cast<unsigned>(i), values[i], expected[i]);
            }
            CHECK(values[i] == expected[i]);
        }
    }

    /// <summary>回放排序向量（按升降序分发）。</summary>
    void ReplaySortCase(const ::ASL::Test::Round186SortCase& c)
    {
        if (c.Descending != 0)
        {
            ReplaySortWith<std::greater<int>>(c);
        }
        else
        {
            ReplaySortWith<std::less<int>>(c);
        }
    }

    /// <summary>回放迷宫向量。</summary>
    void ReplayMazeCase(const ::ASL::Test::Round186MazeCase& c)
    {
        using namespace ::ASL;
        using Algorithms::MazeGenerator;

        const UInt32 width = c.Width;
        const UInt32 height = c.Height;
        const SizeType cells = static_cast<SizeType>(width) * height;
        MazeGenerator maze(width, height, static_cast<UInt64>(c.Seed));
        maze.Generate();
        CHECK(maze.Width() == width);
        CHECK(maze.Height() == height);
        CHECK(maze.CellCount() == cells);

        SizeType edges = 0;
        for (UInt32 y = 0; y < height; ++y)
        {
            for (UInt32 x = 0; x < width; ++x)
            {
                const SizeType index = static_cast<SizeType>(y) * width + x;
                const UInt32 bits = c.Opened[index];
                const bool right = maze.IsOpenRight(x, y);
                const bool down = maze.IsOpenDown(x, y);
                bool match = right == ((bits & 1u) != 0) && down == ((bits & 2u) != 0);
                if (!match)
                {
                    std::printf("  [MAZE] %s: cell (%u,%u) mismatch\n",
                                c.Name, static_cast<unsigned>(x), static_cast<unsigned>(y));
                }
                CHECK(match);
                if (right)
                {
                    ++edges;
                }
                if (down)
                {
                    ++edges;
                }
            }
        }
        // 完美迷宫：边数 = 格子数 - 1。
        if (cells != 0)
        {
            CHECK(edges + 1 == cells);
        }
        if (width != 0)
        {
            for (UInt32 y = 0; y < height; ++y)
            {
                CHECK(!maze.IsOpenRight(width - 1, y));
            }
        }
        if (height != 0)
        {
            for (UInt32 x = 0; x < width; ++x)
            {
                CHECK(!maze.IsOpenDown(x, height - 1));
            }
        }

        UInt32 path[256] = {};
        const SizeType length = maze.Solve(c.StartX, c.StartY, c.GoalX, c.GoalY, path, 256);
        if (length != c.PathLength)
        {
            std::printf("  [MAZE] %s: path length got %llu want %u\n", c.Name,
                        static_cast<unsigned long long>(length),
                        static_cast<unsigned>(c.PathLength));
        }
        CHECK(length == c.PathLength);
        if (length != 0)
        {
            CHECK(path[0] == c.StartY * width + c.StartX);
            CHECK(path[length - 1] == c.GoalY * width + c.GoalX);
            for (SizeType i = 0; i + 1 < length; ++i)
            {
                const UInt32 current = path[i];
                const UInt32 next = path[i + 1];
                const UInt32 currentX = current % width;
                const UInt32 currentY = current / width;
                const UInt32 nextX = next % width;
                const UInt32 nextY = next / width;
                bool adjacent = false;
                if (nextX == currentX + 1 && nextY == currentY)
                {
                    adjacent = maze.IsOpenRight(currentX, currentY);
                }
                else if (nextX + 1 == currentX && nextY == currentY)
                {
                    adjacent = maze.IsOpenRight(nextX, nextY);
                }
                else if (nextX == currentX && nextY == currentY + 1)
                {
                    adjacent = maze.IsOpenDown(currentX, currentY);
                }
                else if (nextX == currentX && nextY + 1 == currentY)
                {
                    adjacent = maze.IsOpenDown(nextX, nextY);
                }
                CHECK(adjacent);
            }
        }

        // 容量不足时仍返回完整路径长度，且只写前缀。
        UInt32 prefix[2] = {};
        CHECK(maze.Solve(c.StartX, c.StartY, c.GoalX, c.GoalY, prefix, 2) == length);
        if (length != 0)
        {
            CHECK(prefix[0] == path[0]);
        }

        // 同一 seed 重新生成必须逐位一致。
        MazeGenerator again(width, height, static_cast<UInt64>(c.Seed));
        again.Generate();
        for (UInt32 y = 0; y < height; ++y)
        {
            for (UInt32 x = 0; x < width; ++x)
            {
                CHECK(again.IsOpenRight(x, y) == maze.IsOpenRight(x, y));
                CHECK(again.IsOpenDown(x, y) == maze.IsOpenDown(x, y));
            }
        }
    }

    /// <summary>回放整数划分计数。</summary>
    void ReplayPartitionVectors()
    {
        using namespace ::ASL;
        using Mathematics::PartitionNumbers;

        for (UInt32 n = 0; n <= PartitionNumbers::MaxCounted; ++n)
        {
            UInt64 value = 0;
            CHECK(PartitionNumbers::PartitionCount(n, value));
            CHECK(value == ::ASL::Test::Round186PartitionCounts[n]);

            value = 0;
            CHECK(PartitionNumbers::DistinctPartitionCount(n, value));
            CHECK(value == ::ASL::Test::Round186DistinctCounts[n]);

            if (n <= 64)
            {
                value = 0;
                CHECK(PartitionNumbers::Compositions(n, value));
                CHECK(value == ::ASL::Test::Round186Compositions[n]);
            }
        }

        for (const ::ASL::Test::Round186ExactCase& c : ::ASL::Test::Round186ExactCases)
        {
            UInt64 value = 0;
            CHECK(PartitionNumbers::PartitionsIntoExactly(c.N, c.Parts, value));
            bool match = value == c.Expected;
            if (!match)
            {
                std::printf("  [PARTITION] n=%u k=%u got %llu want %llu\n",
                            static_cast<unsigned>(c.N), static_cast<unsigned>(c.Parts),
                            static_cast<unsigned long long>(value),
                            static_cast<unsigned long long>(c.Expected));
            }
            CHECK(match);
        }

        // 误差边界：超范围返回 false 且不改写输出。
        UInt64 sentinel = 12345;
        CHECK(!PartitionNumbers::PartitionCount(PartitionNumbers::MaxCounted + 1, sentinel));
        CHECK(sentinel == 12345);
        CHECK(!PartitionNumbers::DistinctPartitionCount(PartitionNumbers::MaxCounted + 1, sentinel));
        CHECK(sentinel == 12345);
        CHECK(!PartitionNumbers::PartitionsIntoExactly(PartitionNumbers::MaxCounted + 1, 1, sentinel));
        CHECK(sentinel == 12345);
        CHECK(!PartitionNumbers::Compositions(65, sentinel));
        CHECK(sentinel == 12345);

        // 与枚举实现交叉验证（n ≤ 12）：数量与互异划分数量必须一致。
        for (UInt32 n = 0; n <= 12; ++n)
        {
            const auto partitions = Mathematics::Combinatorics::IntegerPartitions(n);
            UInt64 expectedCount = 0;
            CHECK(PartitionNumbers::PartitionCount(n, expectedCount));
            CHECK(static_cast<UInt64>(partitions.Count()) == expectedCount);

            UInt64 distinct = 0;
            for (SizeType i = 0; i < partitions.Count(); ++i)
            {
                bool unique = true;
                for (SizeType j = 0; j < partitions[i].Count(); ++j)
                {
                    for (SizeType k = j + 1; k < partitions[i].Count(); ++k)
                    {
                        if (partitions[i][j] == partitions[i][k])
                        {
                            unique = false;
                        }
                    }
                }
                if (unique)
                {
                    ++distinct;
                }
            }
            UInt64 expectedDistinct = 0;
            CHECK(PartitionNumbers::DistinctPartitionCount(n, expectedDistinct));
            CHECK(distinct == expectedDistinct);
        }
    }

    /// <summary>双调排序的边界语义。</summary>
    void TestBitonicEdges()
    {
        using namespace ::ASL;
        CHECK_SECTION("算法186 / 双调排序边界");

        int values[3] = {3, 1, 2};
        CHECK(!Algorithms::BitonicSort<int>::SortPowerOfTwo(values, 3));
        CHECK(values[0] == 3 && values[1] == 1 && values[2] == 2);
        CHECK(!Algorithms::BitonicSort<int>::SortPowerOfTwo(values, 0));
        CHECK(values[0] == 3);
        CHECK(!Algorithms::BitonicSort<int>::IsPowerOfTwo(0));
        CHECK(Algorithms::BitonicSort<int>::IsPowerOfTwo(1));
        CHECK(!Algorithms::BitonicSort<int>::IsPowerOfTwo(6));

        int single[1] = {42};
        CHECK(Algorithms::BitonicSort<int>::SortPowerOfTwo(single, 1));
        CHECK(single[0] == 42);

        int empty[1] = {7};
        Algorithms::BitonicSort<int>::Sort(empty, 0);
        CHECK(empty[0] == 7);
    }

    /// <summary>迷宫边界语义。</summary>
    void TestMazeEdges()
    {
        using namespace ::ASL;
        CHECK_SECTION("算法186 / 迷宫边界");

        Algorithms::MazeGenerator empty(0, 5, 1);
        empty.Generate();
        CHECK(empty.CellCount() == 0);
        UInt32 path[4] = {};
        CHECK(empty.Solve(0, 0, 0, 0, path, 4) == 0);
        CHECK(!empty.IsOpenRight(0, 0));
        CHECK(!empty.IsOpenDown(0, 0));

        Algorithms::MazeGenerator single(1, 1, 9);
        single.Generate();
        CHECK(single.CellCount() == 1);
        CHECK(!single.IsOpenRight(0, 0));
        CHECK(!single.IsOpenDown(0, 0));
        CHECK(single.Solve(0, 0, 0, 0, path, 4) == 1);
        CHECK(path[0] == 0);

        // 越界查询必须安全返回 false。
        Algorithms::MazeGenerator maze(4, 3, 77);
        maze.Generate();
        CHECK(!maze.IsOpenRight(3, 0));
        CHECK(!maze.IsOpenDown(0, 2));
        CHECK(!maze.IsOpenRight(4, 0));
        CHECK(!maze.IsOpenDown(0, 3));
        CHECK(maze.Solve(0, 0, 4, 0, path, 4) == 0);
        CHECK(maze.Solve(0, 0, 0, 3, path, 4) == 0);
    }

    /// <summary>第 186 批入口。</summary>
    void TestRound186()
    {
        CHECK_SECTION("算法186 / 区间调度向量");
        for (const ::ASL::Test::Round186IntervalCase& c : ::ASL::Test::Round186IntervalCases)
        {
            ReplayIntervalCase(c);
        }

        CHECK_SECTION("算法186 / 双调排序向量");
        for (const ::ASL::Test::Round186SortCase& c : ::ASL::Test::Round186SortCases)
        {
            ReplaySortCase(c);
        }
        TestBitonicEdges();

        CHECK_SECTION("算法186 / 完美迷宫向量");
        for (const ::ASL::Test::Round186MazeCase& c : ::ASL::Test::Round186MazeCases)
        {
            ReplayMazeCase(c);
        }
        TestMazeEdges();

        CHECK_SECTION("数学186 / 整数划分计数");
        ReplayPartitionVectors();
    }
}  // namespace
