// ============================================================================
//  第 211 轮：网格与图路径（1 文件 / 4 能力，放 Extension）
//  oracle：tools/round211_oracle.py
//  编写期抓出 bug：邻居方向数组用 SizeType 存 -1 会下溢 → 改 Int32。
// ============================================================================
#include "../Extension/Algorithms/GridPathClassics.h"

void TestRound211()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using G = Algorithms::GridPathClassics;

    CHECK_SECTION("扩展211 / 网格最短路径");
    for (const auto& c : BfsVCases)
    {
        CHECK(G::GridShortestPath(c.cells, static_cast<SizeType>(c.rows),
                                  static_cast<SizeType>(c.cols)) == c.expected);
    }

    CHECK_SECTION("扩展211 / 岛屿周长");
    for (const auto& c : IpVCases)
    {
        CHECK(G::IslandPerimeter(c.cells, static_cast<SizeType>(c.rows),
                                 static_cast<SizeType>(c.cols)) == c.expected);
    }

    CHECK_SECTION("扩展211 / 最大瓶颈路径");
    for (const auto& c : WideVCases)
    {
        Int32 edges[36];
        for (int i = 0; i < 12; ++i)
        {
            edges[i * 3] = c.edges[i][0];
            edges[i * 3 + 1] = c.edges[i][1];
            edges[i * 3 + 2] = c.edges[i][2];
        }
        CHECK(G::WidestPath(edges, static_cast<SizeType>(c.edgeCount),
                            static_cast<SizeType>(c.n), static_cast<SizeType>(c.start),
                            static_cast<SizeType>(c.end)) == c.expected);
    }

    CHECK_SECTION("扩展211 / 前缀词统计");
    for (const auto& c : WordPrefVCases)
    {
        CHECK(static_cast<int>(G::CountWordsWithPrefix(
            c.words, static_cast<SizeType>(c.wordCount), StringView(c.prefix))) == c.expected);
    }
}
