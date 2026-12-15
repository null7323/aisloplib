// ============================================================================
//  第 323 批：NTT 多项式 / Yen K 短路 / 最大团
//  NTT 与朴素乘法对拍，K 短路与全路径枚举对拍，最大团与子集枚举对拍。
// ============================================================================
#include "../ASL/Mathematics/ModularPolynomial.h"
#include "../ASL/Algorithms/KShortestPaths.h"
#include "../ASL/Algorithms/MaximumClique.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <random>
#include <vector>

namespace
{
    void BrutePaths320Recursive(const std::vector<std::vector<::ASL::Algorithms::KShortestEdge>>& adjacency,
                                ::ASL::UInt32 current, ::ASL::UInt32 target,
                                std::vector<bool>& visited, double cost,
                                std::vector<double>& costs)
    {
        if (current == target)
        {
            costs.push_back(cost);
            return;
        }
        for (const auto& edge : adjacency[current])
        {
            if (visited[edge.To]) { continue; }
            visited[edge.To] = true;
            BrutePaths320Recursive(adjacency, edge.To, target, visited,
                                   cost + edge.Weight, costs);
            visited[edge.To] = false;
        }
    }

    std::vector<double> BrutePathCosts323(
        const std::vector<std::vector<::ASL::Algorithms::KShortestEdge>>& adjacency,
        ::ASL::UInt32 source, ::ASL::UInt32 target)
    {
        std::vector<double> costs;
        std::vector<bool> visited(adjacency.size(), false);
        visited[source] = true;
        BrutePaths320Recursive(adjacency, source, target, visited, 0.0, costs);
        std::sort(costs.begin(), costs.end());
        return costs;
    }

    ::ASL::UInt32 BruteClique323(
        const std::vector<std::vector<::ASL::UInt32>>& adjacency)
    {
        const ::ASL::UInt32 count = static_cast<::ASL::UInt32>(adjacency.size());
        if (count == 0) { return 0; }
        ::ASL::UInt32 best = 0;
        for (::ASL::UInt32 mask = 1; mask < (1u << count); ++mask)
        {
            bool clique = true;
            for (::ASL::UInt32 i = 0; i < count && clique; ++i)
            {
                if ((mask & (1u << i)) == 0) { continue; }
                for (::ASL::UInt32 j = i + 1; j < count; ++j)
                {
                    if ((mask & (1u << j)) == 0) { continue; }
                    if (std::find(adjacency[i].begin(), adjacency[i].end(), j)
                        == adjacency[i].end())
                    {
                        clique = false;
                        break;
                    }
                }
            }
            if (clique)
            {
                best = std::max(best, static_cast<::ASL::UInt32>(
                    std::popcount(mask)));
            }
        }
        return best;
    }
}  // namespace

void TestRound323()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Mathematics;
    using namespace ::ASL::Algorithms;

    CHECK_SECTION("Mathematics323 / NTT 多项式");
    {
        using Coefficients = ModularPolynomial::Coefficients;
        const Coefficients left = {1, 2, 3};
        const Coefficients right = {4, 5};
        const Coefficients product = ModularPolynomial::Multiply(left, right);
        const Coefficients naive = ModularPolynomial::MultiplyNaive(left, right);
        CHECK(product == naive);

        // 随机小多项式对拍。
        std::mt19937 rng(323);
        for (int trial = 0; trial < 30; ++trial)
        {
            Coefficients a(1 + rng() % 20);
            Coefficients b(1 + rng() % 20);
            for (UInt32& value : a) { value = rng() % 1000; }
            for (UInt32& value : b) { value = rng() % 1000; }
            CHECK(ModularPolynomial::Multiply(a, b)
                  == ModularPolynomial::MultiplyNaive(a, b));
        }

        // 大规模：用求值验证乘积（a(x)b(x) = (ab)(x)）。
        Coefficients largeA(128);
        Coefficients largeB(128);
        for (UInt32 i = 0; i < 128; ++i)
        {
            largeA[i] = (i * 37 + 11) % ModularPolynomial::Modulus;
            largeB[i] = (i * 53 + 7) % ModularPolynomial::Modulus;
        }
        const Coefficients largeProduct = ModularPolynomial::Multiply(largeA, largeB);
        CHECK(largeProduct.size() == 255u);
        const UInt32 point = 12345;
        const UInt32 expected = static_cast<UInt32>(
            (static_cast<UInt64>(ModularPolynomial::Evaluate(largeA, point))
             * ModularPolynomial::Evaluate(largeB, point)) % ModularPolynomial::Modulus);
        CHECK(ModularPolynomial::Evaluate(largeProduct, point) == expected);

        // 加减与导数。
        const Coefficients sum = ModularPolynomial::Add({1, 2}, {3, 4, 5});
        CHECK(sum == Coefficients({4, 6, 5}));
        const Coefficients difference = ModularPolynomial::Subtract(
            {5, 5}, {7, 1});
        CHECK(difference == Coefficients({ModularPolynomial::Modulus - 2, 4}));
        CHECK(ModularPolynomial::Derivative({5, 4, 3})
              == Coefficients({4, 6}));
        CHECK(ModularPolynomial::Multiply({}, {1, 2}).empty());
    }

    CHECK_SECTION("Algorithms323 / Yen K 短路");
    {
        std::vector<std::vector<KShortestEdge>> adjacency(4);
        adjacency[0] = {{1, 1.0}, {2, 4.0}};
        adjacency[1] = {{2, 1.0}, {3, 1.0}};
        adjacency[2] = {{3, 1.0}};
        const std::vector<KShortestPath> paths = KShortestPaths::Compute(
            adjacency, 0, 3, 3);
        CHECK(paths.size() == 3u);
        if (paths.size() == 3u)
        {
            CHECK(std::fabs(paths[0].Cost - 2.0) < 1.0e-12);
            CHECK(std::fabs(paths[1].Cost - 3.0) < 1.0e-12);
            CHECK(std::fabs(paths[2].Cost - 5.0) < 1.0e-12);
            CHECK(paths[0].Nodes == std::vector<UInt32>({0, 1, 3}));
            CHECK(paths[1].Nodes == std::vector<UInt32>({0, 1, 2, 3}));
            CHECK(paths[2].Nodes == std::vector<UInt32>({0, 2, 3}));
        }
        CHECK(KShortestPaths::Compute(adjacency, 0, 3, 0).empty());
        CHECK(KShortestPaths::Compute(adjacency, 3, 0, 2).empty());
        const std::vector<KShortestPath> self = KShortestPaths::Compute(
            adjacency, 2, 2, 1);
        CHECK(self.size() == 1u && self[0].Nodes == std::vector<UInt32>({2}));

        // 随机小图与全路径枚举对拍（取前 5 条代价）。
        std::mt19937 rng(324);
        for (int trial = 0; trial < 12; ++trial)
        {
            const UInt32 count = 2 + rng() % 5;
            std::vector<std::vector<KShortestEdge>> graph(count);
            for (UInt32 i = 0; i < count; ++i)
            {
                for (UInt32 j = 0; j < count; ++j)
                {
                    if (i == j) { continue; }
                    if (rng() % 4 == 0)
                    {
                        graph[i].push_back({j, static_cast<Float64>(1 + rng() % 9)});
                    }
                }
            }
            const std::vector<double> slow = BrutePathCosts323(graph, 0, count - 1);
            const std::vector<KShortestPath> fast = KShortestPaths::Compute(
                graph, 0, count - 1, 5);
            const SizeType expectedCount = std::min<SizeType>(5, slow.size());
            CHECK(fast.size() == expectedCount);
            for (SizeType i = 0; i < expectedCount && i < fast.size(); ++i)
            {
                CHECK(std::fabs(fast[i].Cost - slow[i]) < 1.0e-12);
            }
        }
    }

    CHECK_SECTION("Algorithms323 / 最大团");
    {
        // K5。
        std::vector<std::vector<UInt32>> complete(5);
        for (UInt32 i = 0; i < 5; ++i)
        {
            for (UInt32 j = 0; j < 5; ++j)
            {
                if (i != j) { complete[i].push_back(j); }
            }
        }
        CHECK(CliqueSolver::MaximumCliqueSize(complete) == 5u);

        // C5 最大团 2。
        const std::vector<std::vector<UInt32>> cycle = {
            {1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}};
        CHECK(CliqueSolver::MaximumCliqueSize(cycle) == 2u);

        // 无边图：任意单点。
        std::vector<std::vector<UInt32>> independent(4);
        CHECK(CliqueSolver::MaximumCliqueSize(independent) == 1u);
        CHECK(CliqueSolver::MaximumCliqueSize({}) == 0u);

        // K3,3 最大团 2。
        std::vector<std::vector<UInt32>> bipartite(6);
        for (UInt32 i = 0; i < 3; ++i)
        {
            for (UInt32 j = 3; j < 6; ++j)
            {
                bipartite[i].push_back(j);
                bipartite[j].push_back(i);
            }
        }
        CHECK(CliqueSolver::MaximumCliqueSize(bipartite) == 2u);

        // 随机小图与子集枚举对拍，并校验返回集合确实是团。
        std::mt19937 rng(325);
        for (int trial = 0; trial < 30; ++trial)
        {
            const UInt32 count = 1 + rng() % 10;
            std::vector<std::vector<UInt32>> adjacency(count);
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
            CHECK(CliqueSolver::MaximumCliqueSize(adjacency)
                  == BruteClique323(adjacency));
            const std::vector<UInt32> clique = CliqueSolver::MaximumClique(adjacency);
            bool valid = true;
            for (SizeType i = 0; i < clique.size(); ++i)
            {
                for (SizeType j = i + 1; j < clique.size(); ++j)
                {
                    if (std::find(adjacency[clique[i]].begin(),
                                  adjacency[clique[i]].end(), clique[j])
                        == adjacency[clique[i]].end())
                    {
                        valid = false;
                    }
                }
            }
            CHECK(valid);
        }
    }
}
