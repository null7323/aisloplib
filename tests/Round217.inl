// ============================================================================
//  第 217 轮：并查集经典题（省份 / 冗余连接 / 连通分量，放 Extension）
//  oracle：tools/round217_oracle.py
//  真值全部用 BFS 连通块，不依赖并查集；冗余连接逐条加边前先判断两端是否
//  已连通，与 C++ 的「Union 返回 false 即成环」是两种独立判定。
// ============================================================================
#include "../Extension/Algorithms/UnionFindClassics.h"

void TestRound217()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using U = Algorithms::UnionFindClassics;

    CHECK_SECTION("扩展217 / 省份数量");
    for (const auto& c : Round217ProvinceCases)
    {
        Int32 adjacency[64] = {};
        for (UInt32 i = 0; i < c.Count && i < 8; ++i)
        {
            for (UInt32 j = 0; j < c.Count && j < 8; ++j)
            {
                // 向量按 8×8 定长存放，本地矩阵按实际 count 紧凑排列。
                adjacency[i * c.Count + j] = c.Adjacency[i * 8 + j];
            }
        }
        CHECK(U::CountProvinces(adjacency, c.Count) == c.Expected);
    }

    CHECK_SECTION("扩展217 / 冗余连接");
    for (const auto& c : Round217EdgeCases)
    {
        Int32 edges[32] = {};
        for (UInt32 i = 0; i < c.EdgeCount * 2 && i < 32; ++i)
        {
            edges[i] = c.Edges[i];
        }
        CHECK(U::RedundantConnection(edges, c.EdgeCount) == c.Expected);
    }

    CHECK_SECTION("扩展217 / 连通分量");
    for (const auto& c : Round217ComponentCases)
    {
        Int32 edges[32] = {};
        for (UInt32 i = 0; i < c.EdgeCount * 2 && i < 32; ++i)
        {
            edges[i] = c.Edges[i];
        }
        CHECK(U::CountComponents(edges, c.EdgeCount, c.NodeCount) == c.Expected);
    }

    CHECK_SECTION("扩展217 / 边界");
    {
        CHECK(U::Unreachable == ~static_cast<SizeType>(0));
        CHECK(U::CountProvinces(nullptr, 0) == 0);
        CHECK(U::CountProvinces(nullptr, 3) == 0);

        const Int32 one[1] = {1};
        CHECK(U::CountProvinces(one, 1) == 1);

        const Int32 separate[4] = {1, 0, 0, 1};
        CHECK(U::CountProvinces(separate, 2) == 2);

        CHECK(U::RedundantConnection(nullptr, 0) == U::Unreachable);
        CHECK(U::RedundantConnection(nullptr, 2) == U::Unreachable);

        const Int32 negative[2] = {-1, 2};
        CHECK(U::RedundantConnection(negative, 1) == U::Unreachable);

        const Int32 selfLoop[2] = {3, 3};
        CHECK(U::RedundantConnection(selfLoop, 1) == 0);

        const Int32 duplicate[4] = {0, 1, 0, 1};
        CHECK(U::RedundantConnection(duplicate, 2) == 1);

        const Int32 chain[6] = {0, 1, 1, 2, 2, 3};
        CHECK(U::RedundantConnection(chain, 3) == U::Unreachable);

        CHECK(U::CountComponents(nullptr, 0, 5) == 5);
        CHECK(U::CountComponents(nullptr, 2, 5) == 0);
        CHECK(U::CountComponents(nullptr, 0, 0) == 0);
        CHECK(U::CountComponents(chain, 0, 4) == 4);

        const Int32 outOfRange[2] = {0, 5};
        CHECK(U::CountComponents(outOfRange, 1, 4) == 0);

        const Int32 componentNegative[2] = {-1, 0};
        CHECK(U::CountComponents(componentNegative, 1, 4) == 0);
    }
}
