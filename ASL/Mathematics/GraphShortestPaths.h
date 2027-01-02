#pragma once

// ============================================================================
//  ASL/Mathematics/GraphShortestPaths.h
//  单源 / 全源最短路与启发式搜索（GraphAlgorithms.h 的补充）
//
//  内容
//  --------------------------------------------------------------------------
//    BellmanFord   —— 允许负权，检测源点可达的负环，O(V·E)
//    FloydWarshall —— 全源最短路，允许负权，检测任意负环，O(V³)
//    AStar         —— 邻接表 + 启发函数的最优路径搜索（h 需可采纳）
//
//  约定
//  --------------------------------------------------------------------------
//    * 顶点是 [0, vertexCount) 的连续下标；边是有向的，平行边取最小权；
//    * 不可达距离为 +∞，`Previous` 为 -1；负环存在时距离不再有意义，
//      调用方应先看 HasNegativeCycle；
//    * AStar 的启发函数接收目标顶点无关的当前顶点（h(v) 估计 v 到目标的
//      代价），必须满足 h(target)=0 且不高估，否则只能得到可行路径而非最优；
//    * 全部实现确定性，无随机数。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "ScalarTraits.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>带权有向边。</summary>
    template <typename T = Float64>
    struct WeightedEdge
    {
        /// <summary>起点。</summary>
        SizeType From = 0;
        /// <summary>终点。</summary>
        SizeType To = 0;
        /// <summary>权重（可为负）。</summary>
        T Weight = ScalarTraits<T>::Zero();
    };

    /// <summary>邻接表中的一条出边。</summary>
    template <typename T = Float64>
    struct WeightedArc
    {
        /// <summary>终点。</summary>
        SizeType To = 0;
        /// <summary>权重（A* 通常要求非负）。</summary>
        T Weight = ScalarTraits<T>::Zero();
    };

    /// <summary>单源最短路结果。</summary>
    template <typename T = Float64>
    struct PathTreeResult
    {
        /// <summary>到各顶点的最短距离，不可达为 +∞。</summary>
        Collections::List<T> Distances;
        /// <summary>最短路前驱，无前驱为 -1。</summary>
        Collections::List<Int64> Previous;
        /// <summary>是否存在源点可达的负环。</summary>
        bool HasNegativeCycle = false;
    };

    /// <summary>全源最短路结果。</summary>
    template <typename T = Float64>
    struct AllPairsResult
    {
        /// <summary>距离矩阵，不可达为 +∞。</summary>
        Collections::List<Collections::List<T>> Distances;
        /// <summary>是否存在负环。</summary>
        bool HasNegativeCycle = false;
    };

    /// <summary>A* 搜索结果。</summary>
    template <typename T = Float64>
    struct AStarResult
    {
        /// <summary>从起点到终点的顶点序列（含两端）。</summary>
        Collections::List<SizeType> Path;
        /// <summary>路径代价。</summary>
        T Distance = ScalarTraits<T>::Zero();
        /// <summary>是否找到路径。</summary>
        bool Found = false;
        /// <summary>展开的顶点数。</summary>
        SizeType Expanded = 0;
    };

    /// <summary>最短路算法静态门面。</summary>
    template <typename T = Float64>
    class GraphShortestPaths final
    {
    private:
        /// <summary>无穷大。</summary>
        /// <returns>+∞。</returns>
        [[nodiscard]] static T Infinity() noexcept
        {
            return ScalarTraits<T>::Infinity();
        }

        /// <summary>校验顶点数与边。</summary>
        /// <param name="vertexCount">顶点数。</param>
        /// <param name="edges">边列表。</param>
        static void Validate(SizeType vertexCount, const Collections::List<WeightedEdge<T>>& edges)
        {
            if (vertexCount == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("vertexCount");
            }
            for (SizeType i = 0; i < edges.Count(); ++i)
            {
                if (edges[i].From >= vertexCount || edges[i].To >= vertexCount)
                {
                    Runtime::ThrowHelpers::ThrowArgumentOutOfRange("edge indices");
                }
            }
        }

    public:
        /// <summary>Bellman-Ford 单源最短路（允许负权）。</summary>
        /// <param name="vertexCount">顶点数。</param>
        /// <param name="edges">有向边。</param>
        /// <param name="source">源点。</param>
        /// <returns>距离、前驱与负环标志。</returns>
        [[nodiscard]] static PathTreeResult<T> BellmanFord(
            SizeType vertexCount, const Collections::List<WeightedEdge<T>>& edges,
            SizeType source)
        {
            static_assert(ScalarTraits<T>::HasInfinity,
                          "BellmanFord needs an infinity sentinel; use float, double or "
                          "long double (BigInt/BigFloat have no infinity).");
            Validate(vertexCount, edges);
            if (source >= vertexCount)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("source");
            }
            std::vector<T> distances(vertexCount, Infinity());
            std::vector<Int64> previous(vertexCount, -1);
            distances[source] = ScalarTraits<T>::Zero();
            for (SizeType round = 1; round < vertexCount; ++round)
            {
                bool changed = false;
                for (SizeType i = 0; i < edges.Count(); ++i)
                {
                    const WeightedEdge<T>& edge = edges[i];
                    if (distances[edge.From] == Infinity()) { continue; }
                    const T candidate = distances[edge.From] + edge.Weight;
                    if (candidate < distances[edge.To])
                    {
                        distances[edge.To] = candidate;
                        previous[edge.To] = static_cast<Int64>(edge.From);
                        changed = true;
                    }
                }
                if (!changed) { break; }
            }
            PathTreeResult<T> result;
            for (SizeType i = 0; i < edges.Count(); ++i)
            {
                const WeightedEdge<T>& edge = edges[i];
                if (distances[edge.From] == Infinity()) { continue; }
                if (distances[edge.From] + edge.Weight < distances[edge.To])
                {
                    result.HasNegativeCycle = true;
                    break;
                }
            }
            for (SizeType i = 0; i < vertexCount; ++i)
            {
                result.Distances.Add(distances[i]);
                result.Previous.Add(previous[i]);
            }
            return result;
        }

        /// <summary>Floyd-Warshall 全源最短路（允许负权）。</summary>
        /// <param name="vertexCount">顶点数。</param>
        /// <param name="edges">有向边。</param>
        /// <returns>距离矩阵与负环标志。</returns>
        [[nodiscard]] static AllPairsResult<T> FloydWarshall(
            SizeType vertexCount, const Collections::List<WeightedEdge<T>>& edges)
        {
            static_assert(ScalarTraits<T>::HasInfinity,
                          "FloydWarshall needs an infinity sentinel; use a floating-point type.");
            Validate(vertexCount, edges);
            std::vector<std::vector<T>> distances(
                vertexCount, std::vector<T>(vertexCount, Infinity()));
            for (SizeType i = 0; i < vertexCount; ++i) { distances[i][i] = ScalarTraits<T>::Zero(); }
            for (SizeType i = 0; i < edges.Count(); ++i)
            {
                const WeightedEdge<T>& edge = edges[i];
                if (edge.Weight < distances[edge.From][edge.To])
                {
                    distances[edge.From][edge.To] = edge.Weight;
                }
            }
            for (SizeType k = 0; k < vertexCount; ++k)
            {
                for (SizeType i = 0; i < vertexCount; ++i)
                {
                    if (distances[i][k] == Infinity()) { continue; }
                    for (SizeType j = 0; j < vertexCount; ++j)
                    {
                        if (distances[k][j] == Infinity()) { continue; }
                        const T candidate = distances[i][k] + distances[k][j];
                        if (candidate < distances[i][j]) { distances[i][j] = candidate; }
                    }
                }
            }
            AllPairsResult<T> result;
            for (SizeType i = 0; i < vertexCount; ++i)
            {
                Collections::List<T> row;
                for (SizeType j = 0; j < vertexCount; ++j)
                {
                    row.Add(distances[i][j]);
                    if (i == j && distances[i][j] < ScalarTraits<T>::Zero())
                    {
                        result.HasNegativeCycle = true;
                    }
                }
                result.Distances.Add(row);
            }
            return result;
        }

        template <typename Heuristic>
        /// <summary>A* 最优路径搜索（启发函数需可采纳）。</summary>
        /// <typeparam name="Heuristic">启发函数类型：T operator()(SizeType)。</typeparam>
        /// <param name="adjacency">邻接表。</param>
        /// <param name="source">起点。</param>
        /// <param name="target">终点。</param>
        /// <param name="heuristic">h(v)：v 到 target 的代价下界。</param>
        /// <returns>路径、代价与展开数。</returns>
        [[nodiscard]] static AStarResult<T> AStar(
            const Collections::List<Collections::List<WeightedArc<T>>>& adjacency,
            SizeType source, SizeType target, Heuristic heuristic)
        {
            static_assert(ScalarTraits<T>::HasInfinity,
                          "AStar needs an infinity sentinel; use a floating-point type.");
            const SizeType n = adjacency.Count();
            if (n == 0 || source >= n || target >= n)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("adjacency/source/target");
            }
            for (SizeType i = 0; i < n; ++i)
            {
                for (SizeType j = 0; j < adjacency[i].Count(); ++j)
                {
                    if (adjacency[i][j].To >= n)
                    {
                        Runtime::ThrowHelpers::ThrowArgumentOutOfRange("arc indices");
                    }
                    if (adjacency[i][j].Weight < ScalarTraits<T>::Zero())
                    {
                        Runtime::ThrowHelpers::ThrowArgumentOutOfRange("negative arc weight");
                    }
                }
            }
            struct Item final
            {
                T F;
                T G;
                SizeType Vertex;
                bool operator>(const Item& other) const noexcept { return F > other.F; }
            };
            std::priority_queue<Item, std::vector<Item>, std::greater<Item>> frontier;
            std::vector<T> cost(n, Infinity());
            std::vector<Int64> previous(n, -1);
            cost[source] = ScalarTraits<T>::Zero();
            frontier.push(Item{heuristic(source), ScalarTraits<T>::Zero(), source});
            AStarResult<T> result;
            while (!frontier.empty())
            {
                const Item current = frontier.top();
                frontier.pop();
                const SizeType vertex = current.Vertex;
                if (current.G != cost[vertex]) { continue; }
                ++result.Expanded;
                if (vertex == target) { break; }
                for (const WeightedArc<T>& arc : adjacency[vertex])
                {
                    const T candidate = cost[vertex] + arc.Weight;
                    if (candidate < cost[arc.To])
                    {
                        cost[arc.To] = candidate;
                        previous[arc.To] = static_cast<Int64>(vertex);
                        frontier.push(Item{candidate + heuristic(arc.To), candidate, arc.To});
                    }
                }
            }
            if (cost[target] == Infinity()) { return result; }
            std::vector<SizeType> reversed;
            Int64 cursor = static_cast<Int64>(target);
            while (cursor >= 0)
            {
                reversed.push_back(static_cast<SizeType>(cursor));
                cursor = previous[static_cast<SizeType>(cursor)];
            }
            for (SizeType i = reversed.size(); i > 0; --i)
            {
                result.Path.Add(reversed[i - 1]);
            }
            result.Distance = cost[target];
            result.Found = true;
            return result;
        }
    };
}
