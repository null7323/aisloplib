#pragma once

// ============================================================================
//  ASL/Graphics/MeshTopology.h
//  三角网格拓扑：边表 / 边界边 / 非流形边 / 连通分量
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  网格处理（补洞、平滑、简化、法线修复）都要先知道“谁和谁相邻”。逐条边
//  两两比较是 O(F²)，三角形一多就不可用；本文件把 3F 条有向边编码成
//  (较小顶点, 较大顶点, 三角形) 后排序，用一次线性扫描完成分组。
//
//  约定
//  --------------------------------------------------------------------------
//  * 输入是扁平索引数组，每 3 个 UInt32 一个三角形；
//  * 边按无向处理：First = min(a,b)，Second = max(a,b)；
//  * 分组计数为 1 的边是边界边，计数大于 2 的边是非流形边；
//  * 连通分量只统计出现在三角形中的顶点，孤立顶点不计入；
//  * 索引越界、空指针返回失败值（BuildEdges 返回 0，CountComponents 返回 0）。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Graphics
{
    /// <summary>一条无向边的一次出现。</summary>
    struct MeshEdge final
    {
        /// <summary>较小顶点。</summary>
        UInt32 First = 0;
        /// <summary>较大顶点。</summary>
        UInt32 Second = 0;
        /// <summary>所属三角形下标。</summary>
        UInt32 Triangle = 0;
    };

    /// <summary>网格拓扑分析。</summary>
    class MeshTopology final
    {
    public:
        /// <summary>构造 <c>MeshTopology</c>：按参数初始化实例。</summary>
        MeshTopology() = delete;

        /// <summary>构建排序后的边表（每个三角形 3 条边）。</summary>
        /// <param name="indices">三角形索引（3 × triangleCount）。</param>
        /// <param name="triangleCount">三角形个数。</param>
        /// <param name="edges">输出边表，按 (First, Second, Triangle) 排序。</param>
        /// <returns>边出现次数（3 × triangleCount）；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType BuildEdges(const UInt32* indices, SizeType triangleCount,
                                                 std::vector<MeshEdge>& edges)
        {
            edges.clear();
            if (indices == nullptr || triangleCount == 0)
            {
                return 0;
            }
            edges.resize(triangleCount * 3);
            SizeType cursor = 0;
            for (SizeType triangle = 0; triangle < triangleCount; ++triangle)
            {
                const UInt32 a = indices[triangle * 3];
                const UInt32 b = indices[triangle * 3 + 1];
                const UInt32 c = indices[triangle * 3 + 2];
                const UInt32 vertices[3][2] = {{a, b}, {b, c}, {c, a}};
                for (const auto& pair : vertices)
                {
                    MeshEdge& edge = edges[cursor++];
                    edge.First = (pair[0] < pair[1]) ? pair[0] : pair[1];
                    edge.Second = (pair[0] < pair[1]) ? pair[1] : pair[0];
                    edge.Triangle = static_cast<UInt32>(triangle);
                }
            }
            std::sort(edges.begin(), edges.end(),
                      [](const MeshEdge& left, const MeshEdge& right)
                      {
                          if (left.First != right.First) { return left.First < right.First; }
                          if (left.Second != right.Second) { return left.Second < right.Second; }
                          return left.Triangle < right.Triangle;
                      });
            return edges.size();
        }

        /// <summary>统计边界边与非流形边。</summary>
        /// <param name="edges">BuildEdges 产生的有序边表。</param>
        /// <param name="boundary">输出边界边数（只出现一次）。</param>
        /// <param name="nonManifold">输出非流形边数（出现三次及以上）。</param>
        /// <returns>边表为空返回 false。</returns>
        [[nodiscard]] static bool ClassifyEdges(const std::vector<MeshEdge>& edges,
                                                SizeType& boundary,
                                                SizeType& nonManifold) noexcept
        {
            boundary = 0;
            nonManifold = 0;
            if (edges.empty())
            {
                return false;
            }
            SizeType index = 0;
            const SizeType edgesSize = edges.size();
            while (index < edgesSize)
            {
                SizeType end = index + 1;
                while (end < edges.size() && edges[end].First == edges[index].First
                       && edges[end].Second == edges[index].Second)
                {
                    ++end;
                }
                const SizeType occurrences = end - index;
                if (occurrences == 1) { ++boundary; }
                else if (occurrences > 2) { ++nonManifold; }
                index = end;
            }
            return true;
        }

        /// <summary>统计连通分量数（并查集，只统计被三角形引用的顶点）。</summary>
        [[nodiscard]] static SizeType CountComponents(SizeType vertexCount,
                                                      const UInt32* indices,
                                                      SizeType triangleCount)
        {
            if (indices == nullptr || vertexCount == 0 || triangleCount == 0)
            {
                return 0;
            }
            std::vector<UInt32> parent(vertexCount);
            std::vector<bool> used(vertexCount, false);
            for (SizeType i = 0; i < vertexCount; ++i)
            {
                parent[i] = static_cast<UInt32>(i);
            }
            const auto findRoot = [&parent](UInt32 value) -> UInt32
            {
                UInt32 root = value;
                while (parent[root] != root) { root = parent[root]; }
                while (parent[value] != value)
                {
                    const UInt32 next = parent[value];
                    parent[value] = root;
                    value = next;
                }
                return root;
            };
            for (SizeType triangle = 0; triangle < triangleCount; ++triangle)
            {
                const UInt32 a = indices[triangle * 3];
                const UInt32 b = indices[triangle * 3 + 1];
                const UInt32 c = indices[triangle * 3 + 2];
                if (a >= vertexCount || b >= vertexCount || c >= vertexCount)
                {
                    return 0;
                }
                used[a] = true;
                used[b] = true;
                used[c] = true;
                const UInt32 rootA = findRoot(a);
                const UInt32 rootB = findRoot(b);
                const UInt32 rootC = findRoot(c);
                if (rootB != rootA) { parent[rootB] = rootA; }
                if (rootC != rootA) { parent[rootC] = rootA; }
            }
            SizeType components = 0;
            for (SizeType i = 0; i < vertexCount; ++i)
            {
                if (used[i] && parent[i] == i) { ++components; }
            }
            return components;
        }
    };
}  // namespace ASL::Graphics
