// ============================================================================
//  第 320 批：动态森林 Link-Cut Tree / 离线动态连通性 / 图着色
//  LCT 与暴力路径和、动态连通性与逐时刻并查集、色数与 k^n 暴力对拍。
// ============================================================================
#include "../ASL/Algorithms/LinkCutTree.h"
#include "../ASL/Algorithms/DynamicConnectivity.h"
#include "../ASL/Algorithms/GraphColoring.h"

#include <algorithm>
#include <random>
#include <set>
#include <utility>
#include <vector>

namespace
{
    bool BruteConnected320(const std::vector<std::set<int>>& adjacency, int from,
                           int to)
    {
        std::vector<int> stack{from};
        std::vector<bool> seen(adjacency.size(), false);
        seen[static_cast<std::size_t>(from)] = true;
        while (!stack.empty())
        {
            const int current = stack.back();
            stack.pop_back();
            if (current == to) { return true; }
            for (int next : adjacency[static_cast<std::size_t>(current)])
            {
                if (!seen[static_cast<std::size_t>(next)])
                {
                    seen[static_cast<std::size_t>(next)] = true;
                    stack.push_back(next);
                }
            }
        }
        return false;
    }

    ::ASL::Int64 BrutePathSum320(const std::vector<std::set<int>>& adjacency,
                                 const std::vector<::ASL::Int64>& values,
                                 int from, int to)
    {
        std::vector<int> parent(adjacency.size(), -2);
        std::vector<int> stack{from};
        parent[static_cast<std::size_t>(from)] = -1;
        while (!stack.empty())
        {
            const int current = stack.back();
            stack.pop_back();
            for (int next : adjacency[static_cast<std::size_t>(current)])
            {
                if (parent[static_cast<std::size_t>(next)] == -2)
                {
                    parent[static_cast<std::size_t>(next)] = current;
                    stack.push_back(next);
                }
            }
        }
        if (parent[static_cast<std::size_t>(to)] == -2) { return 0; }
        ::ASL::Int64 sum = 0;
        for (int current = to; current != -1;
             current = parent[static_cast<std::size_t>(current)])
        {
            sum += values[static_cast<std::size_t>(current)];
        }
        return sum;
    }

    bool BruteColoringExists320(const std::vector<std::vector<::ASL::UInt32>>& adjacency,
                                ::ASL::UInt32 colors)
    {
        const std::size_t count = adjacency.size();
        std::vector<::ASL::UInt32> assignment(count, 0);
        const auto solve = [&](auto&& self, std::size_t index) -> bool
        {
            if (index == count) { return true; }
            for (::ASL::UInt32 color = 0; color < colors; ++color)
            {
                bool conflict = false;
                for (::ASL::UInt32 neighbor : adjacency[index])
                {
                    if (neighbor < index && assignment[neighbor] == color)
                    {
                        conflict = true;
                        break;
                    }
                }
                if (conflict) { continue; }
                assignment[index] = color;
                if (self(self, index + 1)) { return true; }
            }
            return false;
        };
        return solve(solve, 0);
    }

    ::ASL::UInt32 BruteChromatic320(
        const std::vector<std::vector<::ASL::UInt32>>& adjacency)
    {
        if (adjacency.empty()) { return 0; }
        for (::ASL::UInt32 colors = 1; colors <= adjacency.size(); ++colors)
        {
            if (BruteColoringExists320(adjacency, colors)) { return colors; }
        }
        return static_cast<::ASL::UInt32>(adjacency.size());
    }
}  // namespace

void TestRound320()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Algorithms;

    CHECK_SECTION("Algorithms320 / Link-Cut Tree");
    {
        constexpr int NodeCount = 10;
        std::vector<std::set<int>> adjacency(static_cast<std::size_t>(NodeCount));
        std::vector<Int64> values(static_cast<std::size_t>(NodeCount));
        LinkCutTree forest(static_cast<SizeType>(NodeCount));
        for (int i = 0; i < NodeCount; ++i)
        {
            values[static_cast<std::size_t>(i)] = i + 1;
            forest.SetValue(i, values[static_cast<std::size_t>(i)]);
        }

        std::vector<std::pair<int, int>> edges;
        std::mt19937 rng(320);
        for (int operation = 0; operation < 160; ++operation)
        {
            const int kind = static_cast<int>(rng() % 10);
            const int left = static_cast<int>(rng() % NodeCount);
            const int right = static_cast<int>(rng() % NodeCount);
            if (kind < 4)
            {
                if (left != right && !forest.Connected(left, right))
                {
                    forest.Link(left, right);
                    adjacency[static_cast<std::size_t>(left)].insert(right);
                    adjacency[static_cast<std::size_t>(right)].insert(left);
                    edges.push_back({left, right});
                }
            }
            else if (kind < 6)
            {
                if (!edges.empty())
                {
                    const std::size_t index = rng() % edges.size();
                    const auto edge = edges[index];
                    CHECK(forest.Cut(edge.first, edge.second));
                    adjacency[static_cast<std::size_t>(edge.first)].erase(edge.second);
                    adjacency[static_cast<std::size_t>(edge.second)].erase(edge.first);
                    edges.erase(edges.begin() + static_cast<std::ptrdiff_t>(index));
                }
            }
            else
            {
                CHECK(forest.Connected(left, right)
                      == BruteConnected320(adjacency, left, right));
                CHECK(forest.PathSum(left, right)
                      == BrutePathSum320(adjacency, values, left, right));
            }
        }
    }

    CHECK_SECTION("Algorithms320 / 离线动态连通性");
    {
        using Op = DynamicConnectivityOperation;
        const auto add = [](UInt32 a, UInt32 b) { return Op{Op::Kind::Add, a, b}; };
        const auto remove = [](UInt32 a, UInt32 b) { return Op{Op::Kind::Remove, a, b}; };
        const auto query = [](UInt32 a, UInt32 b) { return Op{Op::Kind::Query, a, b}; };

        std::vector<Op> operations = {
            add(0, 1), query(0, 1), add(1, 2), query(0, 2),
            remove(0, 1), query(0, 2), add(0, 2), query(0, 2),
            remove(0, 1), query(0, 2)};
        const std::vector<UInt8> answers = DynamicConnectivity::Solve(3, operations);
        CHECK(answers.size() == 5u);
        if (answers.size() == 5u)
        {
            CHECK(answers[0] == 1u);
            CHECK(answers[1] == 1u);
            CHECK(answers[2] == 0u);
            CHECK(answers[3] == 1u);
            CHECK(answers[4] == 1u);
        }

        // 随机操作与逐时刻暴力对拍。
        constexpr UInt32 NodeCount = 8;
        constexpr int TimeCount = 120;
        std::mt19937 rng(321);
        std::vector<Op> randomOperations;
        for (int time = 0; time < TimeCount; ++time)
        {
            const UInt32 kind = rng() % 3;
            const UInt32 a = rng() % NodeCount;
            const UInt32 b = rng() % NodeCount;
            randomOperations.push_back(Op{
                kind == 0 ? Op::Kind::Add
                    : (kind == 1 ? Op::Kind::Remove : Op::Kind::Query), a, b});
        }
        const std::vector<UInt8> fast = DynamicConnectivity::Solve(
            NodeCount, randomOperations);

        // 暴力：逐操作维护邻接集合，查询时 DFS。
        std::vector<UInt8> slow;
        std::vector<std::set<int>> adjacency(static_cast<std::size_t>(NodeCount));
        for (const Op& operation : randomOperations)
        {
            if (operation.Type == Op::Kind::Query)
            {
                slow.push_back(BruteConnected320(adjacency, static_cast<int>(operation.A),
                                                 static_cast<int>(operation.B))
                    ? 1u : 0u);
                continue;
            }
            if (operation.A >= NodeCount || operation.B >= NodeCount
                || operation.A == operation.B)
            {
                continue;
            }
            if (operation.Type == Op::Kind::Add)
            {
                adjacency[static_cast<std::size_t>(operation.A)].insert(
                    static_cast<int>(operation.B));
                adjacency[static_cast<std::size_t>(operation.B)].insert(
                    static_cast<int>(operation.A));
            }
            else
            {
                adjacency[static_cast<std::size_t>(operation.A)].erase(
                    static_cast<int>(operation.B));
                adjacency[static_cast<std::size_t>(operation.B)].erase(
                    static_cast<int>(operation.A));
            }
        }
        CHECK(fast == slow);

        // 越界查询返回 0。
        std::vector<Op> invalid = {query(0, 99)};
        const std::vector<UInt8> invalidAnswers = DynamicConnectivity::Solve(
            NodeCount, invalid);
        CHECK(invalidAnswers.size() == 1u && invalidAnswers[0] == 0u);
    }

    CHECK_SECTION("Algorithms320 / 图着色");
    {
        // K4 = 4，C5 = 3，路径 = 2，空图 = 1。
        const std::vector<std::vector<UInt32>> complete = {
            {1, 2, 3}, {0, 2, 3}, {0, 1, 3}, {0, 1, 2}};
        CHECK(GraphColoring::ChromaticNumber(complete) == 4u);
        const std::vector<std::vector<UInt32>> cycle = {
            {1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}};
        CHECK(GraphColoring::ChromaticNumber(cycle) == 3u);
        const std::vector<std::vector<UInt32>> path = {{1}, {0, 2}, {1, 3}, {2}};
        CHECK(GraphColoring::ChromaticNumber(path) == 2u);
        const std::vector<std::vector<UInt32>> independent(4);
        CHECK(GraphColoring::ChromaticNumber(independent) == 1u);
        const std::vector<std::vector<UInt32>> empty;
        CHECK(GraphColoring::ChromaticNumber(empty) == 0u);

        // DSATUR 合法性 + 大规模。
        std::mt19937 rng(322);
        for (int trial = 0; trial < 8; ++trial)
        {
            const UInt32 count = 30 + static_cast<UInt32>(rng() % 20);
            std::vector<std::vector<UInt32>> adjacency(
                static_cast<SizeType>(count));
            for (UInt32 i = 0; i < count; ++i)
            {
                for (UInt32 j = i + 1; j < count; ++j)
                {
                    if (rng() % 5 == 0)
                    {
                        adjacency[i].push_back(j);
                        adjacency[j].push_back(i);
                    }
                }
            }
            const std::vector<UInt32> colors = GraphColoring::Dsatur(adjacency);
            CHECK(GraphColoring::IsValid(adjacency, colors));
            const UInt32 exact = GraphColoring::ChromaticNumber(adjacency);
            const UInt32 used = *std::max_element(colors.begin(), colors.end()) + 1;
            CHECK(exact <= used);
        }

        // 小图精确色数与 k^n 暴力对拍。
        for (int trial = 0; trial < 24; ++trial)
        {
            const UInt32 count = 1 + static_cast<UInt32>(rng() % 7);
            std::vector<std::vector<UInt32>> adjacency(
                static_cast<SizeType>(count));
            for (UInt32 i = 0; i < count; ++i)
            {
                for (UInt32 j = i + 1; j < count; ++j)
                {
                    if (rng() % 3 != 0)
                    {
                        adjacency[i].push_back(j);
                        adjacency[j].push_back(i);
                    }
                }
            }
            CHECK(GraphColoring::ChromaticNumber(adjacency)
                  == BruteChromatic320(adjacency));
        }
    }
}
