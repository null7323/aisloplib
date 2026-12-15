// ============================================================================
//  第 236 轮：Zobrist 哈希 / 树上倍增 / 矩阵与区间 / 栈贪心（4 文件 / 13 能力）
//  oracle：tools/round236_oracle.py（splitmix64 / 父指针爬升 / 排序合并 / 栈模拟）
//  本批同时覆盖本体（Zobrist、BinaryLifting）与 Extension（矩阵区间、栈贪心）。
// ============================================================================
#include "../ASL/Algorithms/ZobristHash.h"
#include "../ASL/Algorithms/BinaryLifting.h"
#include "../Extension/Algorithms/MatrixAndIntervalClassics.h"
#include "../Extension/Algorithms/StackGreedyClassics.h"
#include "../ASL/String.h"

void TestRound236()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Algorithms::ZobristHash;
    using Algorithms::BinaryLifting;
    using Algorithms::MatrixAndIntervalClassics;
    using Algorithms::StackGreedyClassics;

    CHECK_SECTION("核心236 / Zobrist 键与异或组合");
    for (const auto& c : Round236KeyCases)
    {
        CHECK(ZobristHash::Key(c.Kind, c.Cell, c.Seed) == c.Expected);
    }
    for (const auto& c : Round236ToggleCases)
    {
        UInt64 state = 0;
        for (UInt32 i = 0; i < c.Count; ++i)
        {
            const UInt64 key = ZobristHash::Key(c.Kind[i], c.Cell[i], c.Seed);
            state = ZobristHash::Combine(state, key);
        }
        CHECK(state == c.Expected);
        for (UInt32 i = 0; i < c.Count; ++i)
        {
            const UInt64 key = ZobristHash::Key(c.Kind[i], c.Cell[i], c.Seed);
            state = ZobristHash::Remove(state, key);
        }
        CHECK(state == 0);   // 全部移除后回到空状态
    }
    CHECK(ZobristHash::Combine(123, 0) == 123);
    CHECK(ZobristHash::Remove(ZobristHash::Combine(0, 9), 9) == 0);

    CHECK_SECTION("核心236 / 树上倍增");
    for (const auto& c : Round236LiftCases)
    {
        UInt32 parent[16] = {};
        for (UInt32 i = 0; i < c.Count && i < 16; ++i)
        {
            parent[i] = c.Parent[i];
        }
        BinaryLifting lift;
        const bool built = lift.Build(parent, c.Count);
        CHECK(built == (c.BuildOk != 0));
        if (!built)
        {
            CHECK(lift.Count() == 0);
            continue;
        }
        CHECK(lift.Count() == c.Count);
        for (UInt32 q = 0; q < c.QueryCount && q < 12; ++q)
        {
            switch (c.QueryType[q])
            {
            case 0:
                CHECK(lift.Lca(c.QueryA[q], c.QueryB[q]) == c.QueryExpected[q]);
                break;
            case 1:
                CHECK(lift.KthAncestor(c.QueryA[q], c.QueryB[q]) == c.QueryExpected[q]);
                break;
            case 2:
                CHECK(lift.Depth(c.QueryA[q]) == c.QueryExpected[q]);
                break;
            default:
                CHECK(lift.Distance(c.QueryA[q], c.QueryB[q]) == c.QueryExpected[q]);
                break;
            }
        }
    }
    {
        BinaryLifting lift;
        CHECK(!lift.Build(nullptr, 0));
        CHECK(!lift.Build(nullptr, 3));
        CHECK(lift.Depth(0) == BinaryLifting::Unreachable);
        CHECK(lift.Lca(0, 0) == BinaryLifting::None);
        CHECK(lift.KthAncestor(0, 0) == BinaryLifting::None);
        CHECK(lift.Distance(0, 0) == BinaryLifting::Unreachable);
        const UInt32 single[1] = {0};
        CHECK(lift.Build(single, 1));
        CHECK(lift.Depth(0) == 0);
        CHECK(lift.KthAncestor(0, 0) == 0);
        CHECK(lift.KthAncestor(0, 1) == BinaryLifting::None);
        CHECK(lift.Lca(0, 0) == 0);
        CHECK(lift.Distance(0, 0) == 0);
    }

    CHECK_SECTION("扩展236 / 矩阵置零与杨辉三角");
    for (const auto& c : Round236MatrixCases)
    {
        Int64 matrix[16] = {};
        for (UInt32 i = 0; i < c.Rows * c.Cols && i < 16; ++i)
        {
            matrix[i] = c.Input[i];
        }
        MatrixAndIntervalClassics::SetMatrixZeroes(matrix, c.Rows, c.Cols);
        for (UInt32 i = 0; i < c.Rows * c.Cols && i < 16; ++i)
        {
            CHECK(matrix[i] == c.Expected[i]);
        }
    }
    for (const auto& c : Round236PascalCases)
    {
        UInt64 output[9] = {};
        const SizeType written = MatrixAndIntervalClassics::PascalRow(c.Row, output, 9);
        CHECK(written == static_cast<SizeType>(c.Row) + 1);
        for (UInt32 i = 0; i < written; ++i)
        {
            CHECK(output[i] == c.Expected[i]);
        }
    }
    {
        UInt64 small[2] = {};
        CHECK(MatrixAndIntervalClassics::PascalRow(5, small, 2) == 0);
        CHECK(MatrixAndIntervalClassics::PascalRow(0, nullptr, 0) == 0);
        Int64 untouched[2] = {1, 2};
        MatrixAndIntervalClassics::SetMatrixZeroes(nullptr, 2, 2);
        MatrixAndIntervalClassics::SetMatrixZeroes(untouched, 0, 2);
        CHECK(untouched[0] == 1 && untouched[1] == 2);
    }

    CHECK_SECTION("扩展236 / 合并区间与插入区间");
    for (const auto& c : Round236IntervalCases)
    {
        Int64 intervals[16] = {};
        Int64 output[16] = {};
        for (UInt32 i = 0; i < c.Count * 2 && i < 16; ++i)
        {
            intervals[i] = c.Intervals[i];
        }
        const SizeType merged = MatrixAndIntervalClassics::MergeIntervals(
            intervals, c.Count, output, 16);
        CHECK(merged == c.ExpectedCount);
        for (UInt32 i = 0; i < merged * 2 && i < 16; ++i)
        {
            CHECK(output[i] == c.Expected[i]);
        }
    }
    for (const auto& c : Round236InsertCases)
    {
        Int64 intervals[16] = {};
        Int64 output[16] = {};
        for (UInt32 i = 0; i < c.Count * 2 && i < 16; ++i)
        {
            intervals[i] = c.Intervals[i];
        }
        const SizeType merged = MatrixAndIntervalClassics::InsertInterval(
            intervals, c.Count, c.Start, c.End, output, 16);
        CHECK(merged == c.ExpectedCount);
        for (UInt32 i = 0; i < merged * 2 && i < 16; ++i)
        {
            CHECK(output[i] == c.Expected[i]);
        }
    }
    {
        const Int64 one[2] = {1, 3};
        Int64 output[4] = {};
        CHECK(MatrixAndIntervalClassics::MergeIntervals(one, 1, output, 0) == 0);
        CHECK(MatrixAndIntervalClassics::InsertInterval(one, 1, 2, 4, output, 1) == 0);
        const Int64 invalid[2] = {5, 1};
        CHECK(MatrixAndIntervalClassics::MergeIntervals(invalid, 1, output, 4) == 0);
        CHECK(MatrixAndIntervalClassics::InsertInterval(invalid, 1, 2, 4, output, 4) == 0);
        CHECK(MatrixAndIntervalClassics::MergeIntervals(nullptr, 1, output, 4) == 0);
    }

    CHECK_SECTION("扩展236 / 小行星碰撞与移除 k 位数字");
    for (const auto& c : Round236AsteroidCases)
    {
        Int32 values[16] = {};
        Int32 output[16] = {};
        for (UInt32 i = 0; i < c.Count && i < 16; ++i)
        {
            values[i] = c.Values[i];
        }
        const SizeType remaining = StackGreedyClassics::AsteroidCollision(
            values, c.Count, output, 16);
        CHECK(remaining == c.ExpectedCount);
        for (UInt32 i = 0; i < remaining && i < 16; ++i)
        {
            CHECK(output[i] == c.Expected[i]);
        }
    }
    for (const auto& c : Round236DigitsCases)
    {
        char output[32] = {};
        const SizeType written = StackGreedyClassics::RemoveKDigits(
            StringView(c.Number), c.K, output, 32);
        CHECK(StringView(output, written) == StringView(c.Expected));
    }
    {
        Int32 output[2] = {};
        CHECK(StackGreedyClassics::AsteroidCollision(nullptr, 2, output, 2) == 0);
        CHECK(StackGreedyClassics::AsteroidCollision(output, 0, output, 0) == 0);
        char digits[4] = {};
        CHECK(StackGreedyClassics::RemoveKDigits(StringView("12"), 0, nullptr, 0) == 0);
        CHECK(StackGreedyClassics::RemoveKDigits(StringView("12"), 0, digits, 1) == 0);
        CHECK(StackGreedyClassics::RemoveKDigits(StringView(""), 0, digits, 4) == 1);
        CHECK(digits[0] == '0');
        CHECK(StackGreedyClassics::RemoveKDigits(StringView("12"), 2, digits, 4) == 1);
        CHECK(digits[0] == '0');
    }
}
