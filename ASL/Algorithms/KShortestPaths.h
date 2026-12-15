#pragma once

// ============================================================================
//  ASL/Algorithms/KShortestPaths.h
//  有向正权图的 K 条最短无环路径：Yen 算法（Dijkstra + 偏离点）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  单源最短路径只给一条路；路由备选、调度降级、可靠性分析需要第 2..K 条
//  次优路径。Yen 算法在最短路径树上逐个“偏离点”枚举候选，用 Dijkstra 求
//  偏离后的最短路，再去重排序，复杂度 O(K·N·(M log N))，实现简单且结果精确。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 只支持非负权；Dijkstra 用优先队列；
//  * 每个偏离点屏蔽“与已选路径共享同一前缀的后续边”和根路径上的节点，
//    保证新路径无环且不与已选路径重复；
//  * 候选集 B 用线性最小查找（K 通常很小），按代价、节点序列稳定取最小；
//  * 路径节点包含起点与终点；源点等于终点时返回单节点零代价路径。
//
//  边界
//  --------------------------------------------------------------------------
//  * k=0、源/终点越界、不可达返回空；
//  * 负权不做检测，结果无意义；调用方应保证权重 ≥0；
//  * 平行边按各自权重独立参与，但路径比较按节点序列去重。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <set>
#include <utility>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>一条带权有向边。</summary>
    struct KShortestEdge final
    {
        /// <summary>终点。</summary>
        UInt32 To = 0;
        /// <summary>非负权重。</summary>
        Float64 Weight = 0.0;
    };

    /// <summary>一条 K 短路结果。</summary>
    struct KShortestPath final
    {
        /// <summary>总代价。</summary>
        Float64 Cost = 0.0;
        /// <summary>节点序列（含起点与终点）。</summary>
        std::vector<UInt32> Nodes;
    };

    /// <summary>Yen K 短路算法。</summary>
    class KShortestPaths final
    {
    private:
        /// <summary>Dijkstra 核心；返回是否到达终点。</summary>
        static bool ShortestPath(
            const std::vector<std::vector<KShortestEdge>>& adjacency,
            UInt32 source, UInt32 target, const std::vector<UInt8>& blockedNodes,
            const std::set<std::pair<UInt32, UInt32>>& blockedEdges,
            std::vector<UInt32>& path, Float64& cost)
        {
            const SizeType count = adjacency.size();
            if (source >= count || target >= count) { return false; }
            const Float64 infinity = std::numeric_limits<Float64>::infinity();
            std::vector<Float64> distance(count, infinity);
            std::vector<Int32> parent(count, -1);
            using Entry = std::pair<Float64, UInt32>;
            std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;
            distance[source] = 0.0;
            queue.push({0.0, source});
            while (!queue.empty())
            {
                const Entry entry = queue.top();
                queue.pop();
                const Float64 current = entry.first;
                const UInt32 node = entry.second;
                if (current > distance[node]) { continue; }
                if (node == target) { break; }
                for (const KShortestEdge& edge : adjacency[node])
                {
                    if (edge.To >= count || edge.Weight < 0.0) { continue; }
                    if (edge.To != target && blockedNodes[edge.To] != 0) { continue; }
                    if (blockedEdges.find({node, edge.To}) != blockedEdges.end())
                    {
                        continue;
                    }
                    const Float64 next = current + edge.Weight;
                    if (next < distance[edge.To])
                    {
                        distance[edge.To] = next;
                        parent[edge.To] = static_cast<Int32>(node);
                        queue.push({next, edge.To});
                    }
                }
            }
            if (distance[target] == infinity) { return false; }
            path.clear();
            for (Int32 node = static_cast<Int32>(target); node >= 0;
                 node = parent[static_cast<SizeType>(node)])
            {
                path.push_back(static_cast<UInt32>(node));
                if (node == static_cast<Int32>(source)) { break; }
            }
            std::reverse(path.begin(), path.end());
            if (path.empty() || path.front() != source) { return false; }
            cost = distance[target];
            return true;
        }

        /// <summary>路径节点序列是否已存在。</summary>
        static bool Contains(const std::vector<KShortestPath>& paths,
                             const std::vector<UInt32>& nodes)
        {
            for (const KShortestPath& path : paths)
            {
                if (path.Nodes == nodes) { return true; }
            }
            return false;
        }

    public:
        /// <summary>构造 <c>KShortestPaths</c>：按参数初始化实例。</summary>
        KShortestPaths() = delete;

        /// <summary>计算 K 条最短无环路径。</summary>
        /// <param name="adjacency">邻接表。</param>
        /// <param name="source">起点。</param>
        /// <param name="target">终点。</param>
        /// <param name="k">路径数。</param>
        /// <returns>按代价升序的结果（可能少于 k，若不存在更多路径）。</returns>
        [[nodiscard]] static std::vector<KShortestPath> Compute(
            const std::vector<std::vector<KShortestEdge>>& adjacency, UInt32 source,
            UInt32 target, UInt32 k)
        {
            std::vector<KShortestPath> result;
            if (k == 0 || source >= adjacency.size() || target >= adjacency.size())
            {
                return result;
            }
            if (source == target)
            {
                result.push_back({0.0, {source}});
                return result;
            }

            const std::vector<UInt8> noBlocked(adjacency.size(), 0);
            const std::set<std::pair<UInt32, UInt32>> noEdges;
            std::vector<UInt32> firstPath;
            Float64 firstCost = 0.0;
            if (!ShortestPath(adjacency, source, target, noBlocked, noEdges,
                              firstPath, firstCost))
            {
                return result;
            }
            result.push_back({firstCost, firstPath});

            std::vector<KShortestPath> candidates;
            while (result.size() < k)
            {
                const KShortestPath& previous = result.back();
                for (SizeType spurIndex = 0; spurIndex + 1 < previous.Nodes.size();
                     ++spurIndex)
                {
                    const UInt32 spurNode = previous.Nodes[spurIndex];
                    std::vector<UInt32> rootPath(previous.Nodes.begin(),
                                                 previous.Nodes.begin()
                                                     + static_cast<std::ptrdiff_t>(
                                                         spurIndex + 1));
                    // 根路径代价。
                    Float64 rootCost = 0.0;
                    for (SizeType i = 0; i < rootPath.size(); ++i)
                    {
                        if (i + 1 >= rootPath.size()) { break; }
                        Float64 best = std::numeric_limits<Float64>::infinity();
                        for (const KShortestEdge& edge : adjacency[rootPath[i]])
                        {
                            if (edge.To == rootPath[i + 1] && edge.Weight < best)
                            {
                                best = edge.Weight;
                            }
                        }
                        if (best == std::numeric_limits<Float64>::infinity())
                        {
                            rootCost = best;
                            break;
                        }
                        rootCost += best;
                    }
                    if (!(rootCost < std::numeric_limits<Float64>::infinity()))
                    {
                        continue;
                    }

                    std::set<std::pair<UInt32, UInt32>> blockedEdges;
                    for (const KShortestPath& path : result)
                    {
                        if (path.Nodes.size() <= spurIndex + 1) { continue; }
                        bool shares = true;
                        for (SizeType i = 0; i <= spurIndex; ++i)
                        {
                            if (path.Nodes[i] != rootPath[i]) { shares = false; break; }
                        }
                        if (shares)
                        {
                            blockedEdges.insert({path.Nodes[spurIndex],
                                                 path.Nodes[spurIndex + 1]});
                        }
                    }
                    std::vector<UInt8> blockedNodes(adjacency.size(), 0);
                    for (SizeType i = 0; i < rootPath.size(); ++i)
                    {
                        if (i + 1 < rootPath.size()) { blockedNodes[rootPath[i]] = 1; }
                    }

                    std::vector<UInt32> spurPath;
                    Float64 spurCost = 0.0;
                    if (!ShortestPath(adjacency, spurNode, target, blockedNodes,
                                      blockedEdges, spurPath, spurCost))
                    {
                        continue;
                    }
                    std::vector<UInt32> total = rootPath;
                    total.insert(total.end(), spurPath.begin() + 1, spurPath.end());
                    if (Contains(result, total) || Contains(candidates, total))
                    {
                        continue;
                    }
                    candidates.push_back({rootCost + spurCost, std::move(total)});
                }
                if (candidates.empty()) { break; }
                SizeType bestIndex = 0;
                for (SizeType i = 1; i < candidates.size(); ++i)
                {
                    if (candidates[i].Cost < candidates[bestIndex].Cost
                        || (candidates[i].Cost == candidates[bestIndex].Cost
                            && candidates[i].Nodes < candidates[bestIndex].Nodes))
                    {
                        bestIndex = i;
                    }
                }
                result.push_back(std::move(candidates[bestIndex]));
                candidates.erase(candidates.begin()
                                 + static_cast<std::ptrdiff_t>(bestIndex));
            }
            return result;
        }
    };
}  // namespace ASL::Algorithms
