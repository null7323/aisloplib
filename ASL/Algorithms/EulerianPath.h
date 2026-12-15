#pragma once

// ============================================================================
//  ASL/Algorithms/EulerianPath.h
//  欧拉路径 / 欧拉回路（Hierholzer 算法）
//
//  背景
//  --------------------------------------------------------------------------
//  欧拉路径要求每条边恰好经过一次。无向图存在欧拉路径当且仅当奇度顶点为
//  0 或 2 个且所有非孤立边在同一连通分量；有向图要求每个顶点入度等于出度，
//  或恰有一个出度比入度大 1 的起点与一个入度比出度大 1 的终点。Hierholzer
//  用「不断走到无路可走再回退」的方式在 O(V+E) 内构造路径。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 顶点编号必须落在 0..n-1，越界邻接返回 false；
//  * 无向图要求对称邻接表：边 (u,v) 在 u、v 两处各出现一次，平行边重复；
//  * 无向自环不受支持（返回 false），有向自环正常处理；
//  * 空图（没有边）返回空路径并视为成功；孤立顶点被忽略；
//  * 不连通（忽略孤立点）或度条件不满足时返回 false；
//  * 路径为顶点序列，长度等于（唯一）边数 + 1。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>欧拉路径类型。</summary>
    enum class EulerianKind : UInt8
    {
        /// <summary>不存在。</summary>
        None = 0,
        /// <summary>存在开放路径（起点与终点不同）。</summary>
        Trail = 1,
        /// <summary>存在回路（起点与终点相同）。</summary>
        Circuit = 2
    };

    /// <summary>欧拉路径求解器。</summary>
    class EulerianPath final
    {
    public:
        /// <summary>构造 <c>EulerianPath</c>：按参数初始化实例。</summary>
        EulerianPath() = delete;

        /// <summary>判定无向图的欧拉类型。</summary>
        /// <param name="adjacency">对称邻接表，平行边重复出现。</param>
        /// <returns>None / Trail / Circuit。</returns>
        [[nodiscard]] static EulerianKind ClassifyUndirected(
            const std::vector<std::vector<SizeType>>& adjacency)
        {
            std::vector<SizeType> degree;
            std::vector<std::pair<SizeType, SizeType>> edges;
            if (!BuildUndirected(adjacency, degree, edges))
            {
                return EulerianKind::None;
            }
            if (edges.empty())
            {
                return EulerianKind::Circuit;
            }
            SizeType odd = 0;
            SizeType start = adjacency.size();
            for (SizeType vertex = 0; vertex < degree.size(); ++vertex)
            {
                if ((degree[vertex] & 1u) != 0u)
                {
                    ++odd;
                }
                if (degree[vertex] > 0 && start == adjacency.size())
                {
                    start = vertex;
                }
            }
            if (odd != 0 && odd != 2)
            {
                return EulerianKind::None;
            }
            if (!IsConnectedUndirected(adjacency, start))
            {
                return EulerianKind::None;
            }
            return odd == 0 ? EulerianKind::Circuit : EulerianKind::Trail;
        }

        /// <summary>求无向图的一条欧拉路径。</summary>
        /// <param name="adjacency">对称邻接表，平行边重复出现。</param>
        /// <param name="path">输出顶点序列。</param>
        /// <returns>存在时返回 true。</returns>
        [[nodiscard]] static bool FindUndirected(
            const std::vector<std::vector<SizeType>>& adjacency,
            std::vector<SizeType>& path)
        {
            path.clear();
            const SizeType vertices = adjacency.size();
            std::vector<SizeType> degree;
            std::vector<std::pair<SizeType, SizeType>> edges;
            if (!BuildUndirected(adjacency, degree, edges))
            {
                return false;
            }
            if (edges.empty())
            {
                return true;
            }
            SizeType odd = 0;
            SizeType start = vertices;
            for (SizeType vertex = 0; vertex < vertices; ++vertex)
            {
                if ((degree[vertex] & 1u) != 0u)
                {
                    ++odd;
                    if (odd == 1)
                    {
                        start = vertex;
                    }
                }
            }
            if (odd != 0 && odd != 2)
            {
                return false;
            }
            if (odd == 0)
            {
                for (SizeType vertex = 0; vertex < vertices; ++vertex)
                {
                    if (degree[vertex] > 0)
                    {
                        start = vertex;
                        break;
                    }
                }
            }
            std::vector<std::vector<std::pair<SizeType, SizeType>>> incident(
                vertices);
            for (SizeType edge = 0; edge < edges.size(); ++edge)
            {
                const SizeType first = edges[edge].first;
                const SizeType second = edges[edge].second;
                incident[first].push_back({second, edge});
                incident[second].push_back({first, edge});
            }
            std::vector<UInt8> used(edges.size(), 0);
            std::vector<SizeType> cursor(vertices, 0);
            std::vector<SizeType> stack;
            std::vector<SizeType> reversed;
            stack.push_back(start);
            while (!stack.empty())
            {
                const SizeType vertex = stack.back();
                bool advanced = false;
                while (cursor[vertex] < incident[vertex].size())
                {
                    const auto& entry = incident[vertex][cursor[vertex]];
                    ++cursor[vertex];
                    if (used[entry.second] != 0)
                    {
                        continue;
                    }
                    used[entry.second] = 1;
                    stack.push_back(entry.first);
                    advanced = true;
                    break;
                }
                if (!advanced)
                {
                    reversed.push_back(vertex);
                    stack.pop_back();
                }
            }
            if (reversed.size() != edges.size() + 1)
            {
                return false;
            }
            path.assign(reversed.rbegin(), reversed.rend());
            return true;
        }

        /// <summary>判定有向图的欧拉类型。</summary>
        /// <param name="adjacency">邻接表，adjacency[u] 为 u 的出边终点。</param>
        /// <returns>None / Trail / Circuit。</returns>
        [[nodiscard]] static EulerianKind ClassifyDirected(
            const std::vector<std::vector<SizeType>>& adjacency)
        {
            const SizeType vertices = adjacency.size();
            std::vector<SizeType> inDegree(vertices, 0);
            std::vector<SizeType> outDegree(vertices, 0);
            SizeType edges = 0;
            for (SizeType vertex = 0; vertex < vertices; ++vertex)
            {
                for (SizeType neighbour : adjacency[vertex])
                {
                    if (neighbour >= vertices)
                    {
                        return EulerianKind::None;
                    }
                    ++outDegree[vertex];
                    ++inDegree[neighbour];
                    ++edges;
                }
            }
            if (edges == 0)
            {
                return EulerianKind::Circuit;
            }
            SizeType start = vertices;
            for (SizeType vertex = 0; vertex < vertices; ++vertex)
            {
                if (outDegree[vertex] > 0 && start == vertices)
                {
                    start = vertex;
                }
            }
            if (!IsConnectedDirected(adjacency, start))
            {
                return EulerianKind::None;
            }
            SizeType starts = 0;
            SizeType ends = 0;
            for (SizeType vertex = 0; vertex < vertices; ++vertex)
            {
                if (outDegree[vertex] == inDegree[vertex])
                {
                    continue;
                }
                if (outDegree[vertex] == inDegree[vertex] + 1)
                {
                    ++starts;
                }
                else if (inDegree[vertex] == outDegree[vertex] + 1)
                {
                    ++ends;
                }
                else
                {
                    return EulerianKind::None;
                }
            }
            if (starts == 0 && ends == 0)
            {
                return EulerianKind::Circuit;
            }
            if (starts == 1 && ends == 1)
            {
                return EulerianKind::Trail;
            }
            return EulerianKind::None;
        }

        /// <summary>求有向图的一条欧拉路径。</summary>
        /// <param name="adjacency">邻接表。</param>
        /// <param name="path">输出顶点序列。</param>
        /// <returns>存在时返回 true。</returns>
        [[nodiscard]] static bool FindDirected(
            const std::vector<std::vector<SizeType>>& adjacency,
            std::vector<SizeType>& path)
        {
            path.clear();
            const SizeType vertices = adjacency.size();
            std::vector<SizeType> inDegree(vertices, 0);
            std::vector<SizeType> outDegree(vertices, 0);
            SizeType edgeCount = 0;
            for (SizeType vertex = 0; vertex < vertices; ++vertex)
            {
                for (SizeType neighbour : adjacency[vertex])
                {
                    if (neighbour >= vertices)
                    {
                        return false;
                    }
                    ++outDegree[vertex];
                    ++inDegree[neighbour];
                    ++edgeCount;
                }
            }
            if (edgeCount == 0)
            {
                return true;
            }
            SizeType start = vertices;
            SizeType startCount = 0;
            SizeType endCount = 0;
            for (SizeType vertex = 0; vertex < vertices; ++vertex)
            {
                if (outDegree[vertex] == inDegree[vertex])
                {
                    continue;
                }
                if (outDegree[vertex] == inDegree[vertex] + 1)
                {
                    start = vertex;
                    ++startCount;
                }
                else if (inDegree[vertex] == outDegree[vertex] + 1)
                {
                    ++endCount;
                }
                else
                {
                    return false;
                }
            }
            if (!((startCount == 1 && endCount == 1)
                  || (startCount == 0 && endCount == 0)))
            {
                return false;
            }
            if (startCount == 0)
            {
                for (SizeType vertex = 0; vertex < vertices; ++vertex)
                {
                    if (outDegree[vertex] > 0)
                    {
                        start = vertex;
                        break;
                    }
                }
            }
            std::vector<SizeType> cursor(vertices, 0);
            std::vector<SizeType> stack;
            std::vector<SizeType> reversed;
            stack.push_back(start);
            while (!stack.empty())
            {
                const SizeType vertex = stack.back();
                if (cursor[vertex] < adjacency[vertex].size())
                {
                    const SizeType neighbour = adjacency[vertex][cursor[vertex]];
                    ++cursor[vertex];
                    stack.push_back(neighbour);
                }
                else
                {
                    reversed.push_back(vertex);
                    stack.pop_back();
                }
            }
            if (reversed.size() != edgeCount + 1)
            {
                return false;
            }
            path.assign(reversed.rbegin(), reversed.rend());
            return true;
        }

    private:
        /// <summary>把对称邻接表规约为唯一无向边并计算度数。</summary>
        /// <param name="adjacency">对称邻接表。</param>
        /// <param name="degree">输出各顶点度数。</param>
        /// <param name="edges">输出唯一无向边（每条平行边一项）。</param>
        /// <returns>越界、自环或不对称时返回 false。</returns>
        [[nodiscard]] static bool BuildUndirected(
            const std::vector<std::vector<SizeType>>& adjacency,
            std::vector<SizeType>& degree,
            std::vector<std::pair<SizeType, SizeType>>& edges)
        {
            const SizeType vertices = adjacency.size();
            std::vector<std::vector<SizeType>> sorted(vertices);
            degree.assign(vertices, 0);
            edges.clear();
            for (SizeType vertex = 0; vertex < vertices; ++vertex)
            {
                sorted[vertex] = adjacency[vertex];
                std::sort(sorted[vertex].begin(), sorted[vertex].end());
                for (SizeType neighbour : sorted[vertex])
                {
                    if (neighbour >= vertices)
                    {
                        return false;
                    }
                    if (neighbour == vertex)
                    {
                        return false;
                    }
                }
                degree[vertex] = sorted[vertex].size();
            }
            for (SizeType vertex = 0; vertex < vertices; ++vertex)
            {
                const auto& list = sorted[vertex];
                for (SizeType index = 0; index < list.size(); ++index)
                {
                    if (index > 0 && list[index] == list[index - 1])
                    {
                        continue;
                    }
                    const SizeType neighbour = list[index];
                    if (neighbour < vertex)
                    {
                        continue;
                    }
                    const auto forward = std::equal_range(
                        list.begin(), list.end(), neighbour);
                    const auto backward = std::equal_range(
                        sorted[neighbour].begin(), sorted[neighbour].end(),
                        vertex);
                    const SizeType forwardCount =
                        static_cast<SizeType>(forward.second - forward.first);
                    const SizeType backwardCount =
                        static_cast<SizeType>(backward.second - backward.first);
                    if (forwardCount != backwardCount)
                    {
                        return false;
                    }
                    for (SizeType copy = 0; copy < forwardCount; ++copy)
                    {
                        edges.push_back({vertex, neighbour});
                    }
                }
            }
            return true;
        }

        /// <summary>忽略孤立点的无向连通性检查。</summary>
        [[nodiscard]] static bool IsConnectedUndirected(
            const std::vector<std::vector<SizeType>>& adjacency,
            SizeType start)
        {
            const SizeType vertices = adjacency.size();
            std::vector<UInt8> visited(vertices, 0);
            std::vector<SizeType> stack;
            stack.push_back(start);
            visited[start] = 1;
            while (!stack.empty())
            {
                const SizeType vertex = stack.back();
                stack.pop_back();
                for (SizeType neighbour : adjacency[vertex])
                {
                    if (visited[neighbour] == 0)
                    {
                        visited[neighbour] = 1;
                        stack.push_back(neighbour);
                    }
                }
            }
            for (SizeType vertex = 0; vertex < vertices; ++vertex)
            {
                if (!adjacency[vertex].empty() && visited[vertex] == 0)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>忽略孤立点的弱连通性检查（有向图按无向遍历）。</summary>
        [[nodiscard]] static bool IsConnectedDirected(
            const std::vector<std::vector<SizeType>>& adjacency,
            SizeType start)
        {
            const SizeType vertices = adjacency.size();
            std::vector<std::vector<SizeType>> undirected(vertices);
            for (SizeType vertex = 0; vertex < vertices; ++vertex)
            {
                for (SizeType neighbour : adjacency[vertex])
                {
                    undirected[vertex].push_back(neighbour);
                    undirected[neighbour].push_back(vertex);
                }
            }
            return IsConnectedUndirected(undirected, start);
        }
    };
}  // namespace ASL::Algorithms
