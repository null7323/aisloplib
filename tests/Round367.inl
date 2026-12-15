// ============================================================================
//  第 367-369 批：Algorithms 按族合并（43 → 6）
//  搜索树 9、区间结构 7、图算法 13、多项式 7、字符串 5、散装 2。
//  原文件全部保留为转发头，既有测试继续覆盖全部类型；本测试验证新头可用。
// ============================================================================
#include "../ASL/Algorithms/SearchTrees.h"
#include "../ASL/Algorithms/RangeStructures.h"
#include "../ASL/Algorithms/GraphTheory.h"
#include "../ASL/Algorithms/PolynomialAlgorithms.h"
#include "../ASL/Algorithms/AdvancedStringAlgorithms.h"
#include "../ASL/Algorithms/MiscAlgorithms.h"

namespace
{
    template <typename T, SizeType N>
    constexpr SizeType CountOf(const T (&)[N]) noexcept { return N; }
}

void TestRound367()
{
    using namespace ::ASL;
    using namespace ::ASL::Algorithms;

    CHECK_SECTION("本体367 / 搜索树与有序映射");
    {
        BinaryTrie trie;
        trie.Insert(1u);
        trie.Insert(2u);
        trie.Insert(7u);
        UInt32 best = 0;
        CHECK(trie.MaxXor(6u, best));
        CHECK(best == 7u);   // 6^1=7 最大

        const Int64 heights[6] = {2, 1, 5, 6, 2, 3};
        const auto rectangle = CartesianTree::LargestRectangle(heights, heights + 6);
        CHECK(rectangle.Area == 10);

        OrderStatisticTree orderStatistics(16);
        CHECK(orderStatistics.Insert(3));
        CHECK(orderStatistics.Insert(1));
        CHECK(orderStatistics.Insert(7));
        CHECK(orderStatistics.Count() == 3);
        CHECK(orderStatistics.Erase(3));
        CHECK(orderStatistics.Count() == 2);

        IntervalUnion intervals;   // 区间结构同节验证
        intervals.Add(1, 5);
        intervals.Add(3, 8);
        CHECK(intervals.Contains(4));
        CHECK(!intervals.Contains(9));
    }

    CHECK_SECTION("本体368 / 区间查询与图算法");
    {
        const Int32 values[8] = {5, 2, 6, 1, 8, 3, 7, 4};
        DisjointSparseTable<Int32> sparse;
        sparse.Build(values, values + CountOf(values));
        Int32 minimum = 0;
        CHECK(sparse.Query(2, 6, minimum));
        CHECK(minimum == 1);

        SparseTable<Int32, MinimumOp<Int32>> table(values, CountOf(values));
        CHECK(table.Query(2, 6) == 1);

        BinaryLifting lifting;
        const UInt32 parents[8] = {0, 0, 1, 2, 3, 4, 5, 6};
        CHECK(lifting.Build(parents, CountOf(parents)));

        // 链 0-1-2-3：割点 1、2，三条桥
        UndirectedEdge edges[3] = {UndirectedEdge{0, 1},
                                   UndirectedEdge{1, 2},
                                   UndirectedEdge{2, 3}};
        ArticulationBridgeResult result;
        CHECK(ArticulationAndBridges::Analyze(edges, 3, 4, result));
        CHECK(result.ArticulationCount == 2);
        CHECK(result.Articulation[0] == 1);
        CHECK(result.Articulation[1] == 2);
        CHECK(result.BridgeCount == 3);

        // 最小费用流：两条边各送 2，费用 2 + 6 = 8
        MinCostFlowSolver::CostEdge flowEdges[2] = {
            MinCostFlowSolver::CostEdge{0, 1, 2, 1},
            MinCostFlowSolver::CostEdge{1, 2, 2, 3}
        };
        MinCostFlowSolver::FlowResult flow;
        CHECK(MinCostFlowSolver::Solve(flowEdges, 2, 3, 0, 2, 2, flow));
        CHECK(flow.Flow == 2);
        CHECK(flow.Cost == 8);
    }

    CHECK_SECTION("本体369 / 多项式、字符串与散装");
    {
        CHECK(ChebyshevPolynomial::Evaluate(2, 3.0) == 17.0);
        CHECK(ChebyshevPolynomial::Evaluate(3, 1.0) == 1.0);
        CHECK(ChebyshevPolynomial::Roots(4).size() == 4);
        CHECK(ChebyshevPolynomial::Roots(0).empty());

        const auto expansion = ContinuedFraction::Expand(3, 2);
        CHECK(!expansion.Terms.empty());
        CHECK(ContinuedFraction::Expand(1, 0).Terms.empty());

        // 字符串与散装类型至少可解析（既有测试经转发头继续覆盖全部行为）
        static_assert(sizeof(LyndonFactorization) > 0);
        static_assert(sizeof(DifferenceConstraints) > 0);
        static_assert(sizeof(BallTree) > 0);
        CHECK(sizeof(DifferenceConstraints) > 0);
    }

    CHECK_SECTION("本体367-369 / 空输入与边界");
    {
        UInt32 best = 9;
        BinaryTrie emptyTrie;
        CHECK(!emptyTrie.MaxXor(1u, best));
        CHECK(best == 9u);

        DisjointSparseTable<Int32> emptySparse;
        CHECK(emptySparse.Count() == 0);

        Float64 value = 0;
        CHECK(!ChebyshevPolynomial::Roots(0).size());
        CHECK(ContinuedFraction::Expand(0, 0).Terms.empty());
    }
}
