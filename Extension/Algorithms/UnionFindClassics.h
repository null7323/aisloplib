#pragma once

// ============================================================================
//  Extension/Algorithms/UnionFindClassics.h
//  并查集经典题：省份数量 / 冗余连接 / 连通分量计数
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  并查集本身是核心 `ASL/Algorithms/UnionFind.h` 的通用设施；这里只放带明确
//  题面语义的三个求解器，按项目约定物理分组到 Extension，命名空间仍为 ASL::*。
//  复用核心实现，不重复维护 parent / size 数组。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * `CountProvinces`：邻接矩阵 `count × count`，非零表示直接相连，返回连通
//    分量个数（省份数）；空输入返回 0；
//  * `RedundantConnection`：边以 `(u, v)` 对扁平给出，按输入顺序逐条加入，
//    返回**第一条**使两端已连通的边下标（0 起）；没有成环边返回 `Unreachable`；
//  * `CountComponents`：只 union 给定边，在 `nodeCount` 个编号
//    `[0, nodeCount)` 的节点上统计连通分量；空边集返回 `nodeCount`；
//  * 端点超出 `[0, nodeCount)`、负下标或指针为空（数量大于 0）时，函数返回
//    失败值而不抛异常；`RedundantConnection` 的节点数取所有端点的最大值 + 1。
//
//  复杂度
//  --------------------------------------------------------------------------
//  均为 O((n + m) α(n))，额外空间 O(n)；核心并查集带路径压缩与按大小合并。
// ============================================================================

#include "../../ASL/Algorithms/UnionFind.h"
#include "../../ASL/Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>并查集经典问题求解器。</summary>
    class UnionFindClassics final
    {
    public:
        /// <summary>无法给出结果时的下标哨兵。</summary>
        static constexpr SizeType Unreachable = ~static_cast<SizeType>(0);

        /// <summary>统计邻接矩阵中的连通分量（省份）个数。</summary>
        /// <param name="adjacency">`count × count` 邻接矩阵，非零表示相连。</param>
        /// <param name="count">节点数。</param>
        /// <returns>连通分量个数；空输入或指针为空返回 0。</returns>
        [[nodiscard]] static SizeType CountProvinces(const Int32* adjacency, SizeType count)
        {
            if (adjacency == nullptr || count == 0)
            {
                return 0;
            }
            UnionFind sets(count);
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType j = i + 1; j < count; ++j)
                {
                    if (adjacency[i * count + j] != 0)
                    {
                        (void)sets.Union(i, j);
                    }
                }
            }
            return sets.ComponentCount();
        }

        /// <summary>按顺序找第一条使两端已连通的边。</summary>
        /// <param name="edges">扁平的 `(u, v)` 对。</param>
        /// <param name="edgeCount">边数。</param>
        /// <returns>成环边的下标；无成环边或输入非法返回 `Unreachable`。</returns>
        [[nodiscard]] static SizeType RedundantConnection(const Int32* edges, SizeType edgeCount)
        {
            if (edges == nullptr || edgeCount == 0)
            {
                return Unreachable;
            }
            Int32 maximum = -1;
            for (SizeType i = 0; i < edgeCount * 2; ++i)
            {
                if (edges[i] < 0)
                {
                    return Unreachable;
                }
                if (edges[i] > maximum)
                {
                    maximum = edges[i];
                }
            }
            const SizeType nodeCount = static_cast<SizeType>(maximum) + 1;
            UnionFind sets(nodeCount);
            for (SizeType i = 0; i < edgeCount; ++i)
            {
                const SizeType from = static_cast<SizeType>(edges[i * 2]);
                const SizeType to = static_cast<SizeType>(edges[i * 2 + 1]);
                if (!sets.Union(from, to))
                {
                    return i;
                }
            }
            return Unreachable;
        }

        /// <summary>统计 `[0, nodeCount)` 上的连通分量数。</summary>
        /// <param name="edges">扁平的 `(u, v)` 对。</param>
        /// <param name="edgeCount">边数。</param>
        /// <param name="nodeCount">节点数。</param>
        /// <returns>连通分量数；输入非法返回 0。</returns>
        [[nodiscard]] static SizeType CountComponents(const Int32* edges, SizeType edgeCount,
                                                      SizeType nodeCount)
        {
            if (nodeCount == 0)
            {
                return 0;
            }
            if (edgeCount > 0 && edges == nullptr)
            {
                return 0;
            }
            for (SizeType i = 0; i < edgeCount * 2; ++i)
            {
                if (edges[i] < 0 || static_cast<SizeType>(edges[i]) >= nodeCount)
                {
                    return 0;
                }
            }
            UnionFind sets(nodeCount);
            for (SizeType i = 0; i < edgeCount; ++i)
            {
                (void)sets.Union(static_cast<SizeType>(edges[i * 2]),
                                 static_cast<SizeType>(edges[i * 2 + 1]));
            }
            return sets.ComponentCount();
        }
    };
}  // namespace ASL::Algorithms
