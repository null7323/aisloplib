// ============================================================================
//  第 195 轮：图与 BFS（2 文件 / 4 能力）
//  oracle：tools/round195_oracle.py
// ============================================================================
#include "../Extension/Algorithms/TopologicalSortClassics.h"
#include "../Extension/Algorithms/GridSearchClassics.h"

void TestRound195()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("算法195 / 课程表 II 拓扑排序");
    for (const auto& c : CsNCases)
    {
        SizeType from[16];
        SizeType to[16];
        for (int i = 0; i < 16; ++i)
        {
            from[i] = static_cast<SizeType>(c.from[i]);
            to[i] = static_cast<SizeType>(c.to[i]);
        }
        CHECK(Algorithms::TopologicalSortClassics::CountCourses(
            static_cast<SizeType>(c.n), from, to, static_cast<SizeType>(c.edgeCount)) == c.expected);
    }

    CHECK_SECTION("算法195 / 单词接龙");
    for (const auto& c : WlNCases)
    {
        CHECK(Algorithms::GridSearchClassics::WordLadderLength(
            StringView(c.begin), StringView(c.end), c.words,
            static_cast<SizeType>(c.dictCount)) == c.expected);
    }

    CHECK_SECTION("算法195 / 岛屿数量");
    for (const auto& c : IsNCases)
    {
        CHECK(static_cast<int>(Algorithms::GridSearchClassics::CountIslands(
            c.cells, static_cast<SizeType>(c.rows), static_cast<SizeType>(c.cols))) == c.expected);
    }

    CHECK_SECTION("算法195 / 被围绕的区域");
    for (const auto& c : SrNCases)
    {
        CHECK(static_cast<int>(Algorithms::GridSearchClassics::CountSurroundedRegions(
            c.cells, static_cast<SizeType>(c.rows), static_cast<SizeType>(c.cols))) == c.remainingO);
    }
}
