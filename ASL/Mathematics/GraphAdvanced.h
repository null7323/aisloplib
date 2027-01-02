#pragma once

// ============================================================================
//  ASL/Mathematics/GraphAdvanced.h
//  高级图算法（在 GraphAlgorithms.h 的 BFS/DFS/Dijkstra/MST 之外）
//
//  内容
//  --------------------------------------------------------------------------
//    FlowNetwork                 —— Dinic 最大流 / 最小割 / 原边流量
//    BipartiteMatcher            —— Kuhn 增广路二分图最大匹配 / 二分图判定
//    StronglyConnectedComponents —— Kosaraju 强连通分量（两遍迭代 DFS）
//
//  约定
//  --------------------------------------------------------------------------
//    * 顶点一律是 [0, VertexCount()) 的连续下标；
//    * FlowNetwork 的容量必须非负；MaxFlow 在**当前残余网络**上继续增广，
//      首次调用前残余网络即原图，因此返回最大流；ClearFlows 可复位；
//    * 最小割的源侧是残量网络中从 source 可达的顶点集合；
//    * 匹配算法用递归增广，强连通分量用迭代 DFS（避免超深图爆栈）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "ScalarTraits.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>二分图的一条边。</summary>
    struct BipartiteEdge
    {
        /// <summary>左侧顶点。</summary>
        SizeType Left = 0;
        /// <summary>右侧顶点。</summary>
        SizeType Right = 0;
    };

    /// <summary>Dinic 最大流网络。</summary>
    template <typename T = Float64>
    class FlowNetwork final
    {
    private:
        /// <summary>残量边。</summary>
        struct Edge
        {
            /// <summary>终点。</summary>
            SizeType To = 0;
            /// <summary>反向边下标。</summary>
            SizeType Reverse = 0;
            /// <summary>容量。</summary>
            T Capacity = ScalarTraits<T>::Zero();
            /// <summary>当前流量。</summary>
            T Flow = ScalarTraits<T>::Zero();
        };

        /// <summary>原边定位。</summary>
        struct Original
        {
            /// <summary>起点。</summary>
            SizeType From = 0;
            /// <summary>在邻接表中的下标。</summary>
            SizeType Index = 0;
        };

        /// <summary>邻接表。</summary>
        std::vector<std::vector<Edge>> graph_;
        /// <summary>原边定位表。</summary>
        std::vector<Original> originals_;
        /// <summary>累计最大流。</summary>
        T totalFlow_ = ScalarTraits<T>::Zero();
        /// <summary>各边容量之和：作为单次增广的上限，替代与类型无关的"无穷大"。</summary>
        T totalCapacity_ = ScalarTraits<T>::Zero();
        /// <summary>BFS 层次。</summary>
        std::vector<Int32> level_;
        /// <summary>当前弧。</summary>
        std::vector<SizeType> current_;

        /// <summary>残量 > 0。</summary>
        /// <param name="edge">边。</param>
        /// <returns>可增广时 true。</returns>
        [[nodiscard]] static bool Residual(const Edge& edge) noexcept
        {
            return !ScalarTraits<T>::IsZero(edge.Capacity - edge.Flow);
        }

        /// <summary>BFS 构建层次图。</summary>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <returns>汇点可达时 true。</returns>
        [[nodiscard]] bool BuildLevels(SizeType source, SizeType sink)
        {
            std::fill(level_.begin(), level_.end(), -1);
            std::queue<SizeType> queue;
            level_[source] = 0;
            queue.push(source);
            while (!queue.empty())
            {
                const SizeType vertex = queue.front();
                queue.pop();
                for (const Edge& edge : graph_[vertex])
                {
                    if (Residual(edge) && level_[edge.To] < 0)
                    {
                        level_[edge.To] = level_[vertex] + 1;
                        queue.push(edge.To);
                    }
                }
            }
            return level_[sink] >= 0;
        }

        /// <summary>在层次图上找一条增广路。</summary>
        /// <param name="vertex">当前顶点。</param>
        /// <param name="sink">汇点。</param>
        /// <param name="available">可推送量。</param>
        /// <returns>实际推送量。</returns>
        T Augment(SizeType vertex, SizeType sink, T available)
        {
            if (vertex == sink) { return available; }
            for (SizeType& index = current_[vertex]; index < graph_[vertex].size(); ++index)
            {
                Edge& edge = graph_[vertex][index];
                if (!Residual(edge) || level_[edge.To] != level_[vertex] + 1) { continue; }
                const T pushed = Augment(edge.To, sink,
                                               std::min(available, edge.Capacity - edge.Flow));
                if (pushed > ScalarTraits<T>::Zero())
                {
                    edge.Flow += pushed;
                    graph_[edge.To][edge.Reverse].Flow -= pushed;
                    return pushed;
                }
            }
            return ScalarTraits<T>::Zero();
        }

        /// <summary>校验顶点下标。</summary>
        /// <param name="vertex">顶点。</param>
        void RequireVertex(SizeType vertex) const
        {
            if (vertex >= graph_.size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("vertex");
            }
        }

    public:
        /// <summary>按顶点数构造空网络。</summary>
        /// <param name="vertexCount">顶点数，至少 2。</param>
        explicit FlowNetwork(SizeType vertexCount)
            : graph_(vertexCount), level_(vertexCount, -1), current_(vertexCount, 0)
        {
            if (vertexCount < 2)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("vertexCount");
            }
        }

        /// <summary>顶点数。</summary>
        /// <returns>顶点数。</returns>
        [[nodiscard]] SizeType VertexCount() const noexcept { return graph_.size(); }

        /// <summary>输入的有向边数。</summary>
        /// <returns>边数。</returns>
        [[nodiscard]] SizeType EdgeCount() const noexcept { return originals_.size(); }

        /// <summary>添加有向边（容量非负）。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <param name="capacity">容量。</param>
        void AddEdge(SizeType from, SizeType to, T capacity)
        {
            RequireVertex(from);
            RequireVertex(to);
            if (!(capacity >= ScalarTraits<T>::Zero()))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("capacity");
            }
            Original original;
            original.From = from;
            original.Index = graph_[from].size();
            originals_.push_back(original);
            totalCapacity_ += capacity;
            Edge forward;
            forward.To = to;
            forward.Reverse = graph_[to].size();
            forward.Capacity = capacity;
            Edge backward;
            backward.To = from;
            backward.Reverse = graph_[from].size();
            backward.Capacity = ScalarTraits<T>::Zero();
            graph_[from].push_back(forward);
            graph_[to].push_back(backward);
        }

        /// <summary>求最大流（从当前残余网络继续增广）。</summary>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <returns>累计最大流。</returns>
        T MaxFlow(SizeType source, SizeType sink)
        {
            RequireVertex(source);
            RequireVertex(sink);
            if (source == sink)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("source/sink");
            }
            while (BuildLevels(source, sink))
            {
                std::fill(current_.begin(), current_.end(), 0);
                while (true)
                {
                    const T pushed = Augment(
                        source, sink, totalCapacity_);
                    if (pushed <= ScalarTraits<T>::Zero()) { break; }
                    totalFlow_ += pushed;
                }
            }
            return totalFlow_;
        }

        /// <summary>复位所有流量（保留拓扑与容量）。</summary>
        void ClearFlows() noexcept
        {
            for (std::vector<Edge>& row : graph_)
            {
                for (Edge& edge : row) { edge.Flow = ScalarTraits<T>::Zero(); }
            }
            totalFlow_ = ScalarTraits<T>::Zero();
        }

        /// <summary>查询某条输入边的流量。</summary>
        /// <param name="edgeIndex">AddEdge 返回顺序的下标。</param>
        /// <returns>流量。</returns>
        [[nodiscard]] T FlowOn(SizeType edgeIndex) const
        {
            if (edgeIndex >= originals_.size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("edgeIndex");
            }
            const Original& original = originals_[edgeIndex];
            return graph_[original.From][original.Index].Flow;
        }

        /// <summary>最小割结果。</summary>
        struct MinCutResult
        {
            /// <summary>割容量（等于最大流）。</summary>
            T Capacity = ScalarTraits<T>::Zero();
            /// <summary>残量网络中源点可达的顶点（升序）。</summary>
            Collections::List<SizeType> SourceSide;
        };

        /// <summary>求最小割（先运行最大流，再按残量可达性划分）。</summary>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <returns>割容量与源侧顶点。</returns>
        [[nodiscard]] MinCutResult MinCut(SizeType source, SizeType sink)
        {
            (void)MaxFlow(source, sink);
            std::vector<UInt8> reachable(graph_.size(), 0);
            std::queue<SizeType> queue;
            reachable[source] = 1;
            queue.push(source);
            while (!queue.empty())
            {
                const SizeType vertex = queue.front();
                queue.pop();
                for (const Edge& edge : graph_[vertex])
                {
                    if (Residual(edge) && reachable[edge.To] == 0)
                    {
                        reachable[edge.To] = 1;
                        queue.push(edge.To);
                    }
                }
            }
            MinCutResult result;
            result.Capacity = totalFlow_;
            for (SizeType i = 0; i < reachable.size(); ++i)
            {
                if (reachable[i] != 0) { result.SourceSide.Add(i); }
            }
            return result;
        }
    };

    /// <summary>二分图匹配与判定。</summary>
    class BipartiteMatcher final
    {
    private:
        /// <summary>Kuhn 增广。</summary>
        /// <param name="left">左顶点。</param>
        /// <param name="adjacency">左到右的邻接表。</param>
        /// <param name="visited">右侧访问标记。</param>
        /// <param name="matchRight">右侧匹配对象。</param>
        /// <param name="matchLeft">左侧匹配对象。</param>
        /// <returns>找到增广路时 true。</returns>
        static bool TryKuhn(SizeType left,
                             const std::vector<std::vector<SizeType>>& adjacency,
                             std::vector<UInt8>& visited, std::vector<SizeType>& matchRight,
                             std::vector<SizeType>& matchLeft)
        {
            for (SizeType right : adjacency[left])
            {
                if (visited[right] != 0) { continue; }
                visited[right] = 1;
                if (matchRight[right] == static_cast<SizeType>(-1) ||
                    TryKuhn(matchRight[right], adjacency, visited, matchRight, matchLeft))
                {
                    matchRight[right] = left;
                    matchLeft[left] = right;
                    return true;
                }
            }
            return false;
        }

    public:
        /// <summary>二分图最大匹配（Kuhn 增广路）。</summary>
        /// <param name="leftCount">左侧顶点数。</param>
        /// <param name="rightCount">右侧顶点数。</param>
        /// <param name="edges">边列表。</param>
        /// <param name="matchLeft">左侧匹配输出（未匹配为 -1）。</param>
        /// <returns>匹配边数。</returns>
        static SizeType MaximumMatching(SizeType leftCount, SizeType rightCount,
                                        const Collections::List<BipartiteEdge>& edges,
                                        Collections::List<SizeType>& matchLeft)
        {
            std::vector<std::vector<SizeType>> adjacency(leftCount);
            for (SizeType i = 0; i < edges.Count(); ++i)
            {
                const BipartiteEdge& edge = edges[i];
                if (edge.Left >= leftCount || edge.Right >= rightCount)
                {
                    Runtime::ThrowHelpers::ThrowArgumentOutOfRange("edge");
                }
                adjacency[edge.Left].push_back(edge.Right);
            }
            std::vector<SizeType> matchRight(rightCount, static_cast<SizeType>(-1));
            std::vector<SizeType> leftMatch(leftCount, static_cast<SizeType>(-1));
            SizeType matching = 0;
            for (SizeType left = 0; left < leftCount; ++left)
            {
                std::vector<UInt8> visited(rightCount, 0);
                if (TryKuhn(left, adjacency, visited, matchRight, leftMatch))
                {
                    ++matching;
                }
            }
            matchLeft = Collections::List<SizeType>();
            for (SizeType left = 0; left < leftCount; ++left)
            {
                matchLeft.Add(leftMatch[left]);
            }
            return matching;
        }

        /// <summary>二分图判定（BFS 二着色）。</summary>
        /// <param name="adjacency">无向邻接表。</param>
        /// <param name="colors">着色输出（0/1；非二分图时内容无意义）。</param>
        /// <returns>是二分图时 true。</returns>
        static bool IsBipartite(
            const Collections::List<Collections::List<SizeType>>& adjacency,
            Collections::List<Int32>& colors)
        {
            const SizeType n = adjacency.Count();
            std::vector<Int32> color(n, -1);
            for (SizeType start = 0; start < n; ++start)
            {
                if (color[start] >= 0) { continue; }
                std::queue<SizeType> queue;
                color[start] = 0;
                queue.push(start);
                while (!queue.empty())
                {
                    const SizeType vertex = queue.front();
                    queue.pop();
                    for (SizeType next : adjacency[vertex])
                    {
                        if (next >= n)
                        {
                            Runtime::ThrowHelpers::ThrowArgumentOutOfRange("adjacency");
                        }
                        if (color[next] < 0)
                        {
                            color[next] = 1 - color[vertex];
                            queue.push(next);
                        }
                        else if (color[next] == color[vertex])
                        {
                            return false;
                        }
                    }
                }
            }
            colors = Collections::List<Int32>();
            for (SizeType i = 0; i < n; ++i) { colors.Add(color[i]); }
            return true;
        }
    };

    /// <summary>强连通分量（Kosaraju 两遍迭代 DFS）。</summary>
    class StronglyConnectedComponents final
    {
    public:
        /// <summary>计算每个顶点的强连通分量编号。</summary>
        /// <param name="adjacency">有向邻接表。</param>
        /// <returns>分量编号（按发现顺序从 0 开始）。</returns>
        static Collections::List<SizeType> Compute(
            const Collections::List<Collections::List<SizeType>>& adjacency)
        {
            const SizeType n = adjacency.Count();
            std::vector<std::vector<SizeType>> forward(n);
            std::vector<std::vector<SizeType>> backward(n);
            for (SizeType vertex = 0; vertex < n; ++vertex)
            {
                for (SizeType next : adjacency[vertex])
                {
                    if (next >= n)
                    {
                        Runtime::ThrowHelpers::ThrowArgumentOutOfRange("adjacency");
                    }
                    forward[vertex].push_back(next);
                    backward[next].push_back(vertex);
                }
            }
            // 第一遍：迭代 DFS 求完成顺序
            std::vector<UInt8> visited(n, 0);
            std::vector<SizeType> order;
            order.reserve(n);
            std::vector<std::pair<SizeType, SizeType>> stack;
            for (SizeType start = 0; start < n; ++start)
            {
                if (visited[start] != 0) { continue; }
                visited[start] = 1;
                stack.emplace_back(start, 0);
                while (!stack.empty())
                {
                    std::pair<SizeType, SizeType>& top = stack.back();
                    const SizeType vertex = top.first;
                    if (top.second < forward[vertex].size())
                    {
                        const SizeType next = forward[vertex][top.second];
                        ++top.second;
                        if (visited[next] == 0)
                        {
                            visited[next] = 1;
                            stack.emplace_back(next, 0);
                        }
                    }
                    else
                    {
                        order.push_back(vertex);
                        stack.pop_back();
                    }
                }
            }
            // 第二遍：按逆完成顺序在反向图上标号
            Collections::List<SizeType> component;
            for (SizeType i = 0; i < n; ++i) { component.Add(static_cast<SizeType>(-1)); }
            SizeType current = 0;
            std::vector<SizeType> stack2;
            for (SizeType index = order.size(); index > 0; --index)
            {
                const SizeType start = order[index - 1];
                if (component[start] != static_cast<SizeType>(-1)) { continue; }
                component[start] = current;
                stack2.push_back(start);
                while (!stack2.empty())
                {
                    const SizeType vertex = stack2.back();
                    stack2.pop_back();
                    for (SizeType next : backward[vertex])
                    {
                        if (component[next] == static_cast<SizeType>(-1))
                        {
                            component[next] = current;
                            stack2.push_back(next);
                        }
                    }
                }
                ++current;
            }
            return component;
        }

        /// <summary>是否强连通（空图与单点图视为 true）。</summary>
        /// <param name="adjacency">有向邻接表。</param>
        /// <returns>强连通时 true。</returns>
        static bool IsStronglyConnected(
            const Collections::List<Collections::List<SizeType>>& adjacency)
        {
            if (adjacency.Count() <= 1) { return true; }
            Collections::List<SizeType> component = Compute(adjacency);
            for (SizeType i = 1; i < component.Count(); ++i)
            {
                if (component[i] != component[0]) { return false; }
            }
            return true;
        }
    };
}
