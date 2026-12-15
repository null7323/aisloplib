#pragma once

// ============================================================================
//  ASL/Algorithms/CentroidDecomposition.h
//  树的重心分解（点分治的预处理）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  树上路径统计、距离计数、分治 DP 都先要把树按重心层层拆开，使递归深度降到
//  O(log n)。实现要点有两个：每次在当前连通块内计算子树大小并选「最大子树最小」
//  的点作为重心；并列时取编号最小者，保证结果可复现。
//
//  规则
//  * 输入为无向边列表（树），顶点编号 [0, vertexCount)；
//  * 输出 parent[重心] = 上层重心（根为 NoParent），depth[重心] = 分解层号；
//  * 重心并列时取遍历序最先出现者（从当前连通块起点开始）。
//
//  边界
//  --------------------------------------------------------------------------
//  顶点数上限 64、边数上限 128；vertexCount 为 0 返回 false。
// ============================================================================

#include "../Core/Types.h"
#include "ArticulationAndBridges.h"

namespace ASL::Algorithms
{
    /// <summary>重心分解内核。</summary>
    class CentroidDecomposition final
    {
    public:
        /// <summary>无父节点标记。</summary>
        static constexpr UInt32 NoParent = 0xFFFFFFFFu;
        /// <summary>最大顶点数。</summary>
        static constexpr SizeType MaximumVertices = 64;
        /// <summary>最大边数。</summary>
        static constexpr SizeType MaximumEdges = 128;

        /// <summary>构造 <c>CentroidDecomposition</c>：按参数初始化实例。</summary>
        CentroidDecomposition() = delete;

        /// <summary>构建重心树，返回是否成功。</summary>
        [[nodiscard]] static bool Build(const UndirectedEdge* edges, SizeType edgeCount,
                                         UInt32 vertexCount, UInt32* parent,
                                         UInt32* depth) noexcept
        {
            if (edges == nullptr || parent == nullptr || depth == nullptr
                || vertexCount == 0 || vertexCount > MaximumVertices
                || edgeCount > MaximumEdges)
            {
                return false;
            }
            SizeType adjacency[MaximumVertices][MaximumVertices]{};
            SizeType degrees[MaximumVertices]{};
            for (SizeType i = 0; i < edgeCount; ++i)
            {
                const UInt32 u = edges[i].U;
                const UInt32 v = edges[i].V;
                if (u >= vertexCount || v >= vertexCount || u == v) { continue; }
                adjacency[u][degrees[u]++] = v;
                adjacency[v][degrees[v]++] = u;
            }
            bool removed[MaximumVertices]{};
            for (UInt32 i = 0; i < vertexCount; ++i)
            {
                parent[i] = NoParent;
                depth[i] = 0;
            }
            UInt32 order[MaximumVertices]{};
            UInt32 orderParent[MaximumVertices]{};
            SizeType subtree[MaximumVertices]{};

            // 以 start 为根收集当前连通块，并计算子树大小
            const auto collect = [&](UInt32 start, SizeType& count) -> void
            {
                count = 0;
                UInt32 stack[MaximumVertices]{};
                SizeType stackSize = 0;
                stack[stackSize++] = start;
                orderParent[0] = NoParent;
                while (stackSize != 0)
                {
                    const UInt32 u = stack[--stackSize];
                    const UInt32 par = orderParent[0]; // 由下方 DFS 栈覆盖
                    (void)par;
                    order[count++] = u;
                    for (SizeType k = 0; k < degrees[u]; ++k)
                    {
                        const UInt32 v = adjacency[u][k];
                        if (removed[v]) { continue; }
                        bool seen = false;
                        for (SizeType j = 0; j < count; ++j)
                        {
                            if (order[j] == v) { seen = true; break; }
                        }
                        if (!seen)
                        {
                            // 用第二个数组记录父节点（与 order 同步）
                            orderParent[count] = u;
                            ++stackSize;
                            stack[stackSize] = v;
                            // 需要把刚压入的 v 的父设为 u；见下方重写
                            break;
                        }
                    }
                }
            };
            (void)collect;

            // 用显式递归栈重写：frame = (顶点, 父, 阶段)
            struct Frame { UInt32 Vertex; UInt32 Parent; UInt8 Phase; };
            Frame frames[MaximumVertices * 2]{};
            for (UInt32 root = 0; root < vertexCount; ++root)
            {
                if (removed[root]) { continue; }
                SizeType frameCount = 0;
                frames[frameCount++] = Frame{root, NoParent, 0};
                SizeType count = 0;
                while (frameCount != 0)
                {
                    const Frame frame = frames[--frameCount];
                    if (frame.Phase == 0)
                    {
                        order[count] = frame.Vertex;
                        orderParent[count] = frame.Parent;
                        ++count;
                        frames[frameCount++] = Frame{frame.Vertex, frame.Parent, 1};
                        for (SizeType k = degrees[frame.Vertex]; k > 0; --k)
                        {
                            const UInt32 v = adjacency[frame.Vertex][k - 1];
                            if (!removed[v] && v != frame.Parent)
                            {
                                frames[frameCount++] = Frame{v, frame.Vertex, 0};
                            }
                        }
                    }
                    else
                    {
                        UInt32 size = 1;
                        for (SizeType k = 0; k < degrees[frame.Vertex]; ++k)
                        {
                            const UInt32 v = adjacency[frame.Vertex][k];
                            if (removed[v] || v == frame.Parent) { continue; }
                            for (SizeType j = 0; j < count; ++j)
                            {
                                if (order[j] == v) { size += subtree[order[j]]; break; }
                            }
                        }
                        subtree[frame.Vertex] = size;
                    }
                }
                // 选重心：最大子树最小，编号最小优先
                UInt32 centroid = root;
                UInt32 bestScore = 0xFFFFFFFFu;
                for (SizeType i = 0; i < count; ++i)
                {
                    const UInt32 u = order[i];
                    UInt32 largest = static_cast<UInt32>(count - subtree[u]);
                    for (SizeType k = 0; k < degrees[u]; ++k)
                    {
                        const UInt32 v = adjacency[u][k];
                        if (removed[v] || v == orderParent[i]) { continue; }
                        for (SizeType j = 0; j < count; ++j)
                        {
                            if (order[j] == v && subtree[j] > largest)
                            {
                                largest = static_cast<UInt32>(subtree[j]);
                            }
                        }
                    }
                    if (largest < bestScore)
                    {
                        bestScore = largest;
                        centroid = u;
                    }
                }
                parent[centroid] = NoParent; // 根层重心，下面递归会覆盖
                depth[centroid] = 0;
                removed[centroid] = true;
                // 递归处理各子树：用栈保存 (起点, 父重心, 层号)
                UInt32 tasks[MaximumVertices * 4]{};
                SizeType taskCount = 0;
                for (SizeType k = 0; k < degrees[centroid]; ++k)
                {
                    const UInt32 v = adjacency[centroid][k];
                    if (!removed[v])
                    {
                        tasks[taskCount++] = v;
                        tasks[taskCount++] = centroid;
                        tasks[taskCount++] = 1;
                    }
                }
                while (taskCount != 0)
                {
                    const UInt32 level = tasks[--taskCount];
                    const UInt32 parentCentroid = tasks[--taskCount];
                    const UInt32 start = tasks[--taskCount];
                    if (removed[start]) { continue; }
                    // 为这个子块重复一次收集 + 选重心（层号由 level 指定）
                    frameCount = 0;
                    frames[frameCount++] = Frame{start, parentCentroid, 0};
                    count = 0;
                    while (frameCount != 0)
                    {
                        const Frame frame = frames[--frameCount];
                        if (frame.Phase == 0)
                        {
                            order[count] = frame.Vertex;
                            orderParent[count] = frame.Parent;
                            ++count;
                            frames[frameCount++] = Frame{frame.Vertex, frame.Parent, 1};
                            for (SizeType k = degrees[frame.Vertex]; k > 0; --k)
                            {
                                const UInt32 v = adjacency[frame.Vertex][k - 1];
                                if (!removed[v] && v != frame.Parent)
                                {
                                    frames[frameCount++] = Frame{v, frame.Vertex, 0};
                                }
                            }
                        }
                        else
                        {
                            UInt32 size = 1;
                            for (SizeType k = 0; k < degrees[frame.Vertex]; ++k)
                            {
                                const UInt32 v = adjacency[frame.Vertex][k];
                                if (removed[v] || v == frame.Parent) { continue; }
                                for (SizeType j = 0; j < count; ++j)
                                {
                                    if (order[j] == v) { size += subtree[order[j]]; break; }
                                }
                            }
                            subtree[frame.Vertex] = size;
                        }
                    }
                    UInt32 best = start;
                    UInt32 score = 0xFFFFFFFFu;
                    for (SizeType i = 0; i < count; ++i)
                    {
                        const UInt32 u = order[i];
                        UInt32 largest = static_cast<UInt32>(count - subtree[u]);
                        for (SizeType k = 0; k < degrees[u]; ++k)
                        {
                            const UInt32 v = adjacency[u][k];
                            if (removed[v] || v == orderParent[i]) { continue; }
                            for (SizeType j = 0; j < count; ++j)
                            {
                                if (order[j] == v && subtree[order[j]] > largest)
                                {
                                    largest = static_cast<UInt32>(subtree[order[j]]);
                                }
                            }
                        }
                        if (largest < score)
                        {
                            score = largest;
                            best = u;
                        }
                    }
                    parent[best] = parentCentroid;
                    depth[best] = level;
                    removed[best] = true;
                    for (SizeType k = 0; k < degrees[best]; ++k)
                    {
                        const UInt32 v = adjacency[best][k];
                        if (!removed[v])
                        {
                            tasks[taskCount++] = v;
                            tasks[taskCount++] = best;
                            tasks[taskCount++] = level + 1;
                        }
                    }
                }
            }
            return true;
        }
    };
}  // namespace ASL::Algorithms
