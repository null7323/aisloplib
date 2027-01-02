#pragma once

// ============================================================================
//  ASL/Mathematics/GraphAlgorithms.h
//  WeightedGraph —— 轻量邻接表图 + 常用图算法
//
//  内容
//  --------------------------------------------------------------------------
//    * BFS / DFS 遍历（按插入顺序，结果确定）
//    * Dijkstra 单源最短路（非负权；不可达为 +∞）与路径还原
//    * Kahn 拓扑排序（有环抛异常）+ IsAcyclic
//    * 无向连通分量标号
//    * Kruskal 最小生成树 / 最小生成森林
//
//  约定
//  --------------------------------------------------------------------------
//    * 顶点用 [0, VertexCount()) 的连续下标，AddVertex 返回下标；
//    * 边是有向的；AddUndirectedEdge 等价于加两条方向相反的边；
//    * 连通分量 / 最小生成树把图当作无向图处理（忽略方向）；
//    * 所有方法都不修改图，可在同一张图上重复查询。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "ScalarTraits.h"
#include "../Runtime/Exceptions.h"
#include "../Algorithms/GraphKernels.h"
#include "../Algorithms/UnionFind.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>带权邻接表图。</summary>
    template <typename T = Float64>
    class WeightedGraph final
    {
    public:
        /// <summary>有向边。</summary>
        struct Edge
        {
            /// <summary>起点。</summary>
            SizeType From = 0;
            /// <summary>终点。</summary>
            SizeType To = 0;
            /// <summary>权重。</summary>
            T Weight = ScalarTraits<T>::One();
        };

        /// <summary>Dijkstra 结果。</summary>
        struct ShortestPathResult
        {
            /// <summary>每个顶点的最短距离，不可达为 +∞。</summary>
            Collections::List<T> Distances;
            /// <summary>每个顶点在最短路径上的前驱，无前驱为 -1。</summary>
            Collections::List<Int64> Previous;
        };

        /// <summary>最小生成（森）林结果。</summary>
        struct SpanningTree
        {
            /// <summary>选中的边。</summary>
            Collections::List<Edge> Edges;
            /// <summary>选中边的权重之和。</summary>
            T Weight = ScalarTraits<T>::Zero();
        };

    private:
        /// <summary>邻接表。</summary>
        std::vector<std::vector<Edge>> adjacency_;
        /// <summary>边数。</summary>
        SizeType edgeCount_ = 0;

        /// <summary>校验顶点下标。</summary>
        /// <param name="vertex">顶点下标。</param>
        void RequireVertex(SizeType vertex) const
        {
            if (vertex >= adjacency_.size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("vertex");
            }
        }

    public:
        /// <summary>构造空图。</summary>
        WeightedGraph() = default;

        /// <summary>按顶点数构造。</summary>
        /// <param name="vertexCount">初始顶点数。</param>
        explicit WeightedGraph(SizeType vertexCount) : adjacency_(vertexCount)
        {}

        /// <summary>追加一个顶点。</summary>
        /// <returns>新顶点下标。</returns>
        SizeType AddVertex()
        {
            adjacency_.emplace_back();
            return adjacency_.size() - 1;
        }

        /// <summary>顶点数。</summary>
        /// <returns>顶点数。</returns>
        [[nodiscard]] SizeType VertexCount() const noexcept { return adjacency_.size(); }

        /// <summary>有向边数（AddUndirectedEdge 记 2 条）。</summary>
        /// <returns>边数。</returns>
        [[nodiscard]] SizeType EdgeCount() const noexcept { return edgeCount_; }

        /// <summary>读取某顶点的出边。</summary>
        /// <param name="vertex">顶点下标。</param>
        /// <returns>出边列表。</returns>
        [[nodiscard]] const std::vector<Edge>& OutEdges(SizeType vertex) const
        {
            RequireVertex(vertex);
            return adjacency_[vertex];
        }

        /// <summary>添加有向边。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <param name="weight">权重。</param>
        void AddEdge(SizeType from, SizeType to, T weight = ScalarTraits<T>::One())
        {
            RequireVertex(from);
            RequireVertex(to);
            adjacency_[from].push_back(Edge{from, to, weight});
            ++edgeCount_;
        }

        /// <summary>添加无向边（两条有向边）。</summary>
        /// <param name="first">顶点 A。</param>
        /// <param name="second">顶点 B。</param>
        /// <param name="weight">权重。</param>
        void AddUndirectedEdge(SizeType first, SizeType second, T weight = ScalarTraits<T>::One())
        {
            AddEdge(first, second, weight);
            AddEdge(second, first, weight);
        }

        /// <summary>广度优先遍历。</summary>
        /// <param name="start">起点。</param>
        /// <returns>访问顺序。</returns>
        [[nodiscard]] Collections::List<SizeType> BreadthFirstSearch(SizeType start) const
        {
            RequireVertex(start);
            return ::ASL::Algorithms::Implementation::BreadthFirstOrder(VertexCount(), start,
                [this](SizeType vertex) -> const auto& { return adjacency_[vertex]; });
        }

        /// <summary>深度优先遍历（迭代实现，避免深图递归栈溢出）。</summary>
        /// <param name="start">起点。</param>
        /// <returns>访问顺序。</returns>
        [[nodiscard]] Collections::List<SizeType> DepthFirstSearch(SizeType start) const
        {
            RequireVertex(start);
            return ::ASL::Algorithms::Implementation::DepthFirstOrder(VertexCount(), start,
                [this](SizeType vertex) -> const auto& { return adjacency_[vertex]; });
        }

        /// <summary>Dijkstra 单源最短路（要求所有边权非负）。</summary>
        /// <param name="start">起点。</param>
        /// <returns>距离与前驱数组。</returns>
        [[nodiscard]] ShortestPathResult ShortestPaths(SizeType start) const
        {
            static_assert(ScalarTraits<T>::HasInfinity,
                          "Dijkstra needs an infinity sentinel; use a floating-point "
                          "weight type (BigInt/BigFloat cannot express unreachable).");
            RequireVertex(start);
            const SizeType n = adjacency_.size();
            const T infinity = ScalarTraits<T>::Infinity();
            for (SizeType vertex = 0; vertex < n; ++vertex)
            {
                for (const Edge& edge : adjacency_[vertex])
                {
                    if (edge.Weight < ScalarTraits<T>::Zero())
                    {
                        Runtime::ThrowHelpers::ThrowInvalidOperation(
                            "Dijkstra needs non-negative edge weights");
                    }
                }
            }
            std::vector<T> distances(n, infinity);
            std::vector<Int64> previous(n, -1);
            distances[start] = ScalarTraits<T>::Zero();
            ASL::Algorithms::Implementation::RunDijkstra(start, ScalarTraits<T>::Zero(),
                [&](SizeType vertex) -> const std::vector<Edge>&
                {
                    return adjacency_[vertex];
                },
                distances,
                [&](SizeType vertex, SizeType predecessor)
                {
                    previous[vertex] = static_cast<Int64>(predecessor);
                });
            ShortestPathResult result;
            for (SizeType i = 0; i < n; ++i)
            {
                result.Distances.Add(distances[i]);
                result.Previous.Add(previous[i]);
            }
            return result;
        }

        /// <summary>由最短路结果还原 start → target 的顶点序列。</summary>
        /// <param name="result">最短路结果。</param>
        /// <param name="target">目标顶点。</param>
        /// <returns>顶点序列；不可达时为空。</returns>
        [[nodiscard]] Collections::List<SizeType> PathTo(const ShortestPathResult& result,
                                                         SizeType target) const
        {
            RequireVertex(target);
            Collections::List<SizeType> path;
            if (target >= result.Distances.Count() ||
                !std::isfinite(result.Distances[target]))
            {
                return path;
            }
            Int64 current = static_cast<Int64>(target);
            while (current >= 0)
            {
                path.Add(static_cast<SizeType>(current));
                current = result.Previous[static_cast<SizeType>(current)];
            }
            Collections::List<SizeType> reversed;
            for (SizeType i = path.Count(); i > 0; --i) { reversed.Add(path[i - 1]); }
            return reversed;
        }

        /// <summary>Kahn 拓扑排序；存在环时抛 InvalidOperationException。</summary>
        /// <returns>拓扑序。</returns>
        [[nodiscard]] Collections::List<SizeType> TopologicalOrder() const
        {
            const SizeType count = VertexCount();
            Collections::List<SizeType> order;
            const SizeType processed = ::ASL::Algorithms::Implementation::RunKahn(count,
                [this](SizeType vertex) -> const auto& { return adjacency_[vertex]; },
                [&](SizeType vertex) { order.PushBack(vertex); });
            if (processed != count)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("graph contains a cycle");
            }
            return order;
        }

        /// <summary>是否为有向无环图。</summary>
        /// <returns>无环时 true。</returns>
        [[nodiscard]] bool IsAcyclic() const
        {
            const SizeType count = VertexCount();
            return ::ASL::Algorithms::Implementation::RunKahn(count,
                [this](SizeType vertex) -> const auto& { return adjacency_[vertex]; },
                [](SizeType) {}) == count;
        }

        /// <summary>把图当无向图，给出每个顶点的连通分量编号。</summary>
        /// <returns>分量编号列表（编号按首次发现顺序）。</returns>
        [[nodiscard]] Collections::List<SizeType> ConnectedComponents() const
        {
            Collections::List<SizeType> result;
            result.Reserve(VertexCount());
            ::ASL::Algorithms::Implementation::VisitWeakComponents(VertexCount(),
                [this](SizeType vertex) -> const auto& { return adjacency_[vertex]; },
                [&](SizeType, SizeType component) { result.PushBack(component); });
            return result;
        }

        /// <summary>Kruskal 最小生成树；非连通图返回最小生成森林。</summary>
        /// <returns>选中的边与总权重。</returns>
        [[nodiscard]] SpanningTree MinimumSpanningTree() const
        {
            std::vector<Edge> edges;
            edges.reserve(edgeCount_);
            const SizeType adjacency_Size = adjacency_.size();
            for (SizeType vertex = 0; vertex < adjacency_Size; ++vertex)
            {
                for (const Edge& edge : adjacency_[vertex]) { edges.push_back(edge); }
            }
            SpanningTree result;
            ::ASL::Algorithms::Implementation::RunKruskal(VertexCount(), edges,
                [&](const Edge& edge)
                {
                    result.Edges.PushBack(edge);
                    result.Weight += edge.Weight;
                });
            return result;
        }
    };
}
