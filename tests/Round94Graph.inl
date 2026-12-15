// ============================================================================
//  第 94 轮：Algorithms::Graph 与 Mathematics::WeightedGraph 共用 Dijkstra 内核
// ============================================================================
void TestRound94Graph()
{
    CHECK_SECTION("Algorithms / Mathematics 图算法共用 Dijkstra 内核");
    {
        using ::ASL::SizeType;
        struct OracleEdge final
        {
            SizeType From;
            SizeType To;
            double Weight;
        };

        constexpr SizeType vertexCount = 10;
        const std::vector<OracleEdge> edges =
        {
            { 0, 1, 6.0 }, { 0, 2, 2.0 }, { 2, 1, 1.0 }, { 1, 3, 2.0 },
            { 2, 3, 7.0 }, { 3, 4, 1.0 }, { 2, 4, 9.0 }, { 4, 1, 1.0 },
            { 2, 2, 0.0 }, { 0, 5, 1.0 }, { 0, 6, 1.0 }, { 5, 7, 2.0 },
            { 6, 7, 2.0 }, { 8, 9, 0.5 }, { 9, 8, 0.5 }
        };

        ::ASL::Algorithms::Graph generalGraph(vertexCount);
        ::ASL::Mathematics::WeightedGraph<::ASL::Float64> weightedGraph(vertexCount);
        for (const OracleEdge& edge : edges)
        {
            CHECK(generalGraph.AddEdge(edge.From, edge.To, edge.Weight));
            weightedGraph.AddEdge(edge.From, edge.To, edge.Weight);
        }

        // 独立 Bellman-Ford 参考：不调用任何 ASL 图算法。
        const double infinity = std::numeric_limits<double>::infinity();
        std::vector<double> expected(vertexCount, infinity);
        expected[0] = 0.0;
        for (SizeType pass = 1; pass < vertexCount; ++pass)
        {
            bool changed = false;
            for (const OracleEdge& edge : edges)
            {
                if (!std::isfinite(expected[edge.From]))
                {
                    continue;
                }
                const double candidate = expected[edge.From] + edge.Weight;
                if (candidate < expected[edge.To])
                {
                    expected[edge.To] = candidate;
                    changed = true;
                }
            }
            if (!changed)
            {
                break;
            }
        }

        ::ASL::Algorithms::ShortestPathResult generalResult;
        ::ASL::String error("stale error");
        CHECK(::ASL::Algorithms::ShortestPath::Dijkstra(generalGraph, 0, generalResult, error));
        CHECK(error.IsEmpty());
        const auto weightedResult = weightedGraph.ShortestPaths(0);
        for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
        {
            const double actualGeneral = generalResult.Distances[vertex];
            const double actualWeighted = weightedResult.Distances[vertex];
            if (std::isinf(expected[vertex]))
            {
                CHECK(std::isinf(actualGeneral) && std::isinf(actualWeighted));
            }
            else
            {
                CHECK(std::fabs(actualGeneral - expected[vertex]) < 1e-12);
                CHECK(std::fabs(actualWeighted - expected[vertex]) < 1e-12);
            }
        }
        CHECK(generalResult.Previous[0] == 0);   // general graph keeps source=self
        CHECK(weightedResult.Previous[0] == -1); // weighted graph keeps source=no predecessor
        CHECK(generalResult.Previous[1] == 2 && weightedResult.Previous[1] == 2);
        CHECK(generalResult.Previous[7] == 5 && weightedResult.Previous[7] == 5);
        CHECK(std::isinf(generalResult.Distances[8]) && std::isinf(weightedResult.Distances[8]));
    }
    END_SECTION();

    CHECK_SECTION("Algorithms / Mathematics 遍历、拓扑与生成森林共用内核");
    {
        ::ASL::Algorithms::Graph generalGraph(6, false);
        CHECK(generalGraph.AddUndirectedEdge(0, 1, 4.0));
        CHECK(generalGraph.AddUndirectedEdge(0, 2, 1.0));
        CHECK(generalGraph.AddUndirectedEdge(2, 1, 2.0));
        CHECK(generalGraph.AddUndirectedEdge(3, 4, 1.0));
        const auto generalBfs = ::ASL::Algorithms::GraphTraversal::BreadthFirst(generalGraph, 0);
        const auto generalDfs = ::ASL::Algorithms::GraphTraversal::DepthFirstIterative(generalGraph, 0);
        CHECK(generalBfs.Count() == 3 && generalBfs[1] == 1 && generalBfs[2] == 2);
        CHECK(generalDfs.Count() == 3 && generalDfs[1] == 1 && generalDfs[2] == 2);
        const auto generalComponents = ::ASL::Algorithms::GraphTraversal::ConnectedComponents(generalGraph);
        CHECK(generalComponents.Count() == 3 && generalComponents[0].Count() == 3 &&
              generalComponents[1].Count() == 2 && generalComponents[2][0] == 5);
        ::ASL::Collections::List<::ASL::Algorithms::Edge> generalMst;
        double generalMstWeight = 0.0;
        ::ASL::String generalError;
        CHECK(::ASL::Algorithms::GraphStructure::MinimumSpanningTreeKruskal(
            generalGraph, generalMst, generalMstWeight, generalError));
        CHECK(generalMst.Count() == 3 && std::fabs(generalMstWeight - 4.0) < 1e-12);

        ::ASL::Mathematics::WeightedGraph<::ASL::Float64> weightedGraph(6);
        weightedGraph.AddUndirectedEdge(0, 1, 4.0);
        weightedGraph.AddUndirectedEdge(0, 2, 1.0);
        weightedGraph.AddUndirectedEdge(2, 1, 2.0);
        weightedGraph.AddUndirectedEdge(3, 4, 1.0);
        const auto weightedBfs = weightedGraph.BreadthFirstSearch(0);
        const auto weightedDfs = weightedGraph.DepthFirstSearch(0);
        const auto weightedComponents = weightedGraph.ConnectedComponents();
        const auto weightedMst = weightedGraph.MinimumSpanningTree();
        CHECK(weightedBfs.Count() == 3 && weightedBfs[1] == 1 && weightedBfs[2] == 2);
        CHECK(weightedDfs.Count() == 3 && weightedDfs[1] == 1 && weightedDfs[2] == 2);
        CHECK(weightedComponents.Count() == 6 && weightedComponents[0] == weightedComponents[2] &&
              weightedComponents[3] != weightedComponents[0] && weightedComponents[5] != weightedComponents[3]);
        CHECK(weightedMst.Edges.Count() == 3 && std::fabs(weightedMst.Weight - 4.0) < 1e-12);

        ::ASL::Algorithms::Graph dag(4);
        dag.AddEdge(0, 1); dag.AddEdge(0, 2); dag.AddEdge(1, 3); dag.AddEdge(2, 3);
        ::ASL::Collections::List<::ASL::SizeType> topological;
        CHECK(::ASL::Algorithms::GraphStructure::TopologicalSort(dag, topological, generalError));
        CHECK(topological.Count() == 4 && topological[0] == 0 && topological[3] == 3);
        ::ASL::Mathematics::WeightedGraph<::ASL::Float64> weightedDag(4);
        weightedDag.AddEdge(0, 1); weightedDag.AddEdge(0, 2); weightedDag.AddEdge(1, 3); weightedDag.AddEdge(2, 3);
        CHECK(weightedDag.IsAcyclic() && weightedDag.TopologicalOrder().Count() == 4);
        dag.AddEdge(3, 0);
        CHECK(!::ASL::Algorithms::GraphStructure::TopologicalSort(dag, topological, generalError));
        CHECK(topological.IsEmpty() && !generalError.IsEmpty());
    }
    END_SECTION();

    CHECK_SECTION("Algorithms / Mathematics 图算法浮点溢出边界");
    {
        const double largest = std::numeric_limits<double>::max();
        ::ASL::Algorithms::Graph generalGraph(3);
        CHECK(generalGraph.AddEdge(0, 1, largest));
        CHECK(generalGraph.AddEdge(1, 2, largest));
        ::ASL::Algorithms::ShortestPathResult generalResult;
        ::ASL::String error;
        CHECK(::ASL::Algorithms::ShortestPath::Dijkstra(generalGraph, 0, generalResult, error));

        ::ASL::Mathematics::WeightedGraph<::ASL::Float64> weightedGraph(3);
        weightedGraph.AddEdge(0, 1, largest);
        weightedGraph.AddEdge(1, 2, largest);
        const auto weightedResult = weightedGraph.ShortestPaths(0);
        CHECK(generalResult.Distances[1] == largest && weightedResult.Distances[1] == largest);
        CHECK(std::isinf(generalResult.Distances[2]) && std::isinf(weightedResult.Distances[2]));
    }
    END_SECTION();

    CHECK_SECTION("Mathematics / Int32 与 UInt64 最短路的最大值哨兵");
    {
        auto CheckIntegralPaths = []<typename T>()
        {
            constexpr T largest = (std::numeric_limits<T>::max)();
            ::ASL::Mathematics::WeightedGraph<T> graph(6);
            graph.AddEdge(0, 1, largest - T{3});
            graph.AddEdge(1, 2, T{4});  // 数学上的路径长度为 max + 1，不能回绕成较短路径。
            graph.AddEdge(0, 2, T{5});
            graph.AddEdge(1, 3, T{3});  // 恰好达到 max，保留不可达哨兵。
            graph.AddEdge(1, 4, T{2});  // max - 1 仍是合法的可达距离。
            graph.AddEdge(1, 5, T{5});  // 没有可表示的备用路径。

            const auto paths = graph.ShortestPaths(0);
            CHECK(paths.Distances[1] == largest - T{3} && paths.Previous[1] == 0);
            CHECK(paths.Distances[2] == T{5} && paths.Previous[2] == 0);
            CHECK(paths.Distances[3] == largest && paths.Previous[3] == -1);
            CHECK(paths.Distances[4] == largest - T{1} && paths.Previous[4] == 1);
            CHECK(paths.Distances[5] == largest && paths.Previous[5] == -1);
        };
        CheckIntegralPaths.operator()<::ASL::Int32>();
        CheckIntegralPaths.operator()<::ASL::UInt64>();
    }
    END_SECTION();

    CHECK_SECTION("Algorithms / Mathematics 图算法兼容失败语义");
    {
        ::ASL::Algorithms::Graph negativeGraph(2);
        CHECK(negativeGraph.AddEdge(0, 1, -1.0));
        ::ASL::Algorithms::ShortestPathResult result;
        ::ASL::String error;
        CHECK(!::ASL::Algorithms::ShortestPath::Dijkstra(negativeGraph, 0, result, error));
        CHECK(!error.IsEmpty());
        CHECK(!::ASL::Algorithms::ShortestPath::Dijkstra(negativeGraph, 2, result, error));

        ::ASL::Mathematics::WeightedGraph<::ASL::Float64> weightedNegative(2);
        weightedNegative.AddEdge(0, 1, -1.0);
        bool threw = false;
        try
        {
            (void)weightedNegative.ShortestPaths(0);
        }
        catch (const ::ASL::Runtime::InvalidOperationException&)
        {
            threw = true;
        }
        CHECK(threw);

        threw = false;
        try
        {
            (void)weightedNegative.ShortestPaths(2);
        }
        catch (const ::ASL::Runtime::ArgumentOutOfRangeException&)
        {
            threw = true;
        }
        CHECK(threw);
    }
    END_SECTION();
}
