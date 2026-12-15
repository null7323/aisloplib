// ============================================================================
//  第 325 批：割点与桥 / 最小费用最大流 / 重心分解（3 文件 / 11 能力）
//  oracle：tools/round325*.py
// ============================================================================
#include "../ASL/Algorithms/ArticulationAndBridges.h"
#include "../ASL/Algorithms/MinCostMaxFlow.h"
#include "../ASL/Algorithms/CentroidDecomposition.h"

void TestRound325()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Algorithms;

    CHECK_SECTION("本体325 / 割点与桥对拍");
    for (const auto& c : Ab325Cases)
    {
        UndirectedEdge edges[24] = {};
        for (int i = 0; i < c.edgeCount; ++i)
        {
            edges[i] = UndirectedEdge{c.edges[i * 2], c.edges[i * 2 + 1]};
        }
        ArticulationBridgeResult result;
        CHECK(ArticulationAndBridges::Analyze(edges, static_cast<SizeType>(c.edgeCount),
                                               static_cast<UInt32>(c.vertices), result));
        CHECK(static_cast<int>(result.ArticulationCount) == c.artCount);
        for (int i = 0; i < c.artCount; ++i)
        {
            CHECK(result.Articulation[i] == c.articulation[i]);
        }
        CHECK(static_cast<int>(result.BridgeCount) == c.bridgeCount);
        for (int i = 0; i < c.bridgeCount; ++i)
        {
            CHECK(result.Bridges[i].U == c.bridges[i * 2]);
            CHECK(result.Bridges[i].V == c.bridges[i * 2 + 1]);
        }
    }

    CHECK_SECTION("本体325 / 最小费用流对拍");
    for (const auto& c : Fm325Cases)
    {
        MinCostFlowSolver::CostEdge edges[12] = {};
        for (int i = 0; i < c.edgeCount; ++i)
        {
            edges[i] = MinCostFlowSolver::CostEdge{c.edges[i * 2], c.edges[i * 2 + 1],
                                                static_cast<Int64>(c.caps[i]),
                                                static_cast<Int64>(c.costs[i])};
        }
        MinCostFlowSolver::FlowResult result;
        CHECK(MinCostFlowSolver::Solve(edges, static_cast<SizeType>(c.edgeCount),
                                     static_cast<UInt32>(c.vertices),
                                     static_cast<UInt32>(c.source),
                                     static_cast<UInt32>(c.sink),
                                     static_cast<Int64>(c.maxFlow), result));
        CHECK(result.Flow == c.flow);
        CHECK(result.Cost == c.cost);
    }

    CHECK_SECTION("本体325 / 重心分解对拍");
    for (const auto& c : Cd325Cases)
    {
        UndirectedEdge edges[16] = {};
        for (int i = 0; i < c.edgeCount; ++i)
        {
            edges[i] = UndirectedEdge{c.edges[i * 2], c.edges[i * 2 + 1]};
        }
        UInt32 parent[16] = {};
        UInt32 depth[16] = {};
        CHECK(CentroidDecomposition::Build(edges, static_cast<SizeType>(c.edgeCount),
                                            static_cast<UInt32>(c.vertices),
                                            parent, depth));
        for (int i = 0; i < c.vertices; ++i)
        {
            CHECK(parent[i] == c.parent[i]);
            CHECK(depth[i] == c.depth[i]);
        }
    }

    CHECK_SECTION("本体325 / 非法输入与容量");
    {
        UndirectedEdge edges[2] = {UndirectedEdge{0, 1}, UndirectedEdge{1, 2}};
        ArticulationBridgeResult result;
        CHECK(!ArticulationAndBridges::Analyze(nullptr, 2, 3, result));
        CHECK(!ArticulationAndBridges::Analyze(edges, 2, 0, result));

        MinCostFlowSolver::CostEdge flowEdges[1] = {
            MinCostFlowSolver::CostEdge{0, 1, 5, 2}};
        MinCostFlowSolver::FlowResult flow;
        CHECK(!MinCostFlowSolver::Solve(nullptr, 1, 2, 0, 1, 5, flow));
        CHECK(!MinCostFlowSolver::Solve(flowEdges, 1, 0, 0, 1, 5, flow));

        UInt32 parent[4] = {};
        UInt32 depth[4] = {};
        CHECK(!CentroidDecomposition::Build(nullptr, 1, 3, parent, depth));
        CHECK(!CentroidDecomposition::Build(edges, 2, 0, parent, depth));
    }
}
