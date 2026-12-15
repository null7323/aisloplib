#pragma once

// ============================================================================
//  ASL/Algorithms/GraphKernels.h
//  Shared graph-algorithm kernels for graph containers with compatible edge fields.
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "UnionFind.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <type_traits>
#include <utility>
#include <vector>

namespace ASL::Algorithms::Implementation
{
    /// <summary>按插入顺序遍历出边，直接用结果列表作为 FIFO。</summary>
    /// <param name="count">顶点数。</param>
    /// <param name="start">已校验的起点。</param>
    /// <param name="neighbors">返回原图出边的回调。</param>
    /// <returns>广度优先访问顺序。</returns>
    template <typename Neighbors>
    Collections::List<SizeType> BreadthFirstOrder(SizeType count, SizeType start,
                                                 const Neighbors& neighbors)
    {
        std::vector<UInt8> visited(count, 0);
        Collections::List<SizeType> order;
        visited[start] = 1;
        order.PushBack(start);
        for (SizeType index = 0; index < order.Count(); ++index)
        {
            for (const auto& edge : neighbors(order[index]))
            {
                if (visited[edge.To] == 0)
                {
                    visited[edge.To] = 1;
                    order.PushBack(edge.To);
                }
            }
        }
        return order;
    }

    /// <summary>用每帧的边游标复现递归 DFS 的前序，只为实际深度分配栈。</summary>
    /// <param name="count">顶点数。</param>
    /// <param name="start">已校验的起点。</param>
    /// <param name="neighbors">返回可索引出边序列的回调。</param>
    /// <returns>深度优先访问顺序。</returns>
    template <typename Neighbors>
    Collections::List<SizeType> DepthFirstOrder(SizeType count, SizeType start,
                                               const Neighbors& neighbors)
    {
        struct Frame
        {
            SizeType Vertex;
            SizeType Next;
        };
        std::vector<Frame> stack;
        std::vector<UInt8> visited(count, 0);
        Collections::List<SizeType> order;
        stack.push_back({ start, 0 });
        visited[start] = 1;
        order.PushBack(start);
        while (!stack.empty())
        {
            Frame& frame = stack.back();
            const auto& edges = neighbors(frame.Vertex);
            if (frame.Next == edges.size())
            {
                stack.pop_back();
                continue;
            }
            const SizeType target = edges[frame.Next++].To;
            if (visited[target] == 0)
            {
                visited[target] = 1;
                order.PushBack(target);
                stack.push_back({ target, 0 });
            }
        }
        return order;
    }

    /// <summary>以 FIFO 顺序处理入度归零的顶点，返回已处理的顶点数量。</summary>
    /// <param name="count">顶点数。</param>
    /// <param name="neighbors">返回原图出边的回调。</param>
    /// <param name="visit">每处理一个顶点时调用；可用于记录访问顺序。</param>
    /// <returns>有环时小于 count；否则等于 count。</returns>
    template <typename Neighbors, typename Visit>
    SizeType RunKahn(SizeType count, const Neighbors& neighbors, const Visit& visit)
    {
        std::vector<SizeType> indegree(count, 0);
        for (SizeType vertex = 0; vertex < count; ++vertex)
        {
            for (const auto& edge : neighbors(vertex))
            {
                ++indegree[edge.To];
            }
        }
        std::queue<SizeType> ready;
        for (SizeType vertex = 0; vertex < count; ++vertex)
        {
            if (indegree[vertex] == 0)
            {
                ready.push(vertex);
            }
        }
        SizeType processed = 0;
        while (!ready.empty())
        {
            const SizeType vertex = ready.front();
            ready.pop();
            visit(vertex);
            ++processed;
            for (const auto& edge : neighbors(vertex))
            {
                if (--indegree[edge.To] == 0)
                {
                    ready.push(edge.To);
                }
            }
        }
        return processed;
    }

    /// <summary>忽略边方向，从原邻接表计算弱连通划分，无需反向邻接表。</summary>
    /// <param name="count">顶点数。</param>
    /// <param name="neighbors">返回原图出边的回调。</param>
    /// <param name="visit">按顶点升序接收 (顶点, 分量)；分量按最小成员编号升序编号。</param>
    template <typename Neighbors, typename Visit>
    void VisitWeakComponents(SizeType count, const Neighbors& neighbors, const Visit& visit)
    {
        UnionFind sets(count);
        for (SizeType vertex = 0; vertex < count; ++vertex)
        {
            for (const auto& edge : neighbors(vertex))
            {
                (void)sets.Union(vertex, edge.To);
            }
        }
        std::vector<SizeType> componentOfRoot(count, InvalidIndex);
        SizeType nextComponent = 0;
        for (SizeType vertex = 0; vertex < count; ++vertex)
        {
            SizeType& component = componentOfRoot[sets.Find(vertex)];
            if (component == InvalidIndex)
            {
                component = nextComponent++;
            }
            visit(vertex, component);
        }
    }

    /// <summary>按权重和端点排序候选边，再输出 Kruskal 森林选中的边。</summary>
    /// <param name="count">顶点数。</param>
    /// <param name="candidates">调用方按自身语义筛选的候选边；就地排序。</param>
    /// <param name="choose">接收依次选中的边，用于填充各门面的返回类型。</param>
    template <typename Edge, typename Choose>
    void RunKruskal(SizeType count, std::vector<Edge>& candidates, const Choose& choose)
    {
        std::sort(candidates.begin(), candidates.end(),
            [](const Edge& left, const Edge& right)
            {
                if (left.Weight != right.Weight)
                {
                    return left.Weight < right.Weight;
                }
                if (left.From != right.From)
                {
                    return left.From < right.From;
                }
                return left.To < right.To;
            });
        UnionFind sets(count);
        for (const Edge& candidate : candidates)
        {
            if (sets.Union(candidate.From, candidate.To))
            {
                choose(candidate);
                if (sets.ComponentCount() == 1)
                {
                    break;
                }
            }
        }
    }

    /// <summary>在调用方提供的距离与前驱存储上执行 Dijkstra 松弛内核。</summary>
    /// <typeparam name="T">可比较且可相加的权重类型。</typeparam>
    /// <typeparam name="Neighbors">按顶点返回可 range-for 的出边序列的函数类型。</typeparam>
    /// <typeparam name="Distances">可按顶点编号读写的距离存储类型。</typeparam>
    /// <typeparam name="SetPrevious">把改进路径的前驱写入调用方结果的回调类型。</typeparam>
    /// <param name="source">已初始化为零距离的源点。</param>
    /// <param name="zero">权重类型的加法单位元。</param>
    /// <param name="neighbors">直接访问原图邻接表的回调，不构造或复制图表示。</param>
    /// <param name="distances">调用方预初始化的距离数组。</param>
    /// <param name="setPrevious">写入目标顶点前驱的回调。</param>
    /// <remarks>
    /// 参数与错误语义由各公共门面负责。内核仅做非负权 Dijkstra 的优先队列松弛，
    /// 保留两门面各自的源点前驱哨兵和容器类型；邻接表按引用访问，因此没有建图或边拷贝。
    /// 整数上界是现有的不可达哨兵；达到或超出该值的路径不参与松弛。
    /// </remarks>
    template <typename T, typename Neighbors, typename Distances, typename SetPrevious>
    void RunDijkstra(SizeType source, const T& zero, Neighbors&& neighbors,
                     Distances& distances, SetPrevious&& setPrevious)
    {
        using Entry = std::pair<T, SizeType>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> pending;
        pending.emplace(zero, source);

        while (!pending.empty())
        {
            const Entry current = pending.top();
            pending.pop();
            if (current.first > distances[current.second])
            {
                continue;
            }

            for (const auto& edge : neighbors(current.second))
            {
                if constexpr (std::is_integral_v<T>)
                {
                    // 两个加数非负。先检查上界，避免有符号溢出或无符号回绕。
                    if (current.first >= (std::numeric_limits<T>::max)() - edge.Weight)
                    {
                        continue;
                    }
                }
                const T candidate = current.first + edge.Weight;
                if (candidate < distances[edge.To])
                {
                    distances[edge.To] = candidate;
                    setPrevious(edge.To, current.second);
                    pending.emplace(candidate, edge.To);
                }
            }
        }
    }
}
