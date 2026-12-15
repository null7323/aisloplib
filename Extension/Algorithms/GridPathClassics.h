#pragma once

// ============================================================================
//  Extension/Algorithms/GridPathClassics.h
//  网格与图路径四件套：BFS 最短路 / 岛屿周长 / 最大瓶颈路径 / 前缀词统计
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  这些是"写工具/服务时常用的补充能力"（地图寻路、区域统计、网络带宽），
//  按项目约定物理分组到 Extension，命名空间仍为 ASL::*。
//
//  实现要点
//  * GridShortestPath：四方向 BFS，障碍为 1，返回步数；
//  * IslandPerimeter：每格贡献 4，相邻格各扣 2；
//  * WidestPath：最大堆变体 Dijkstra，路径权重取 min；
//  * CountWordsWithPrefix：线性扫描（小数据）或配合 TrieLite。
//
//  边界
//  --------------------------------------------------------------------------
//  空图/不可达返回 -1；索引用 SizeType，队列用 std::queue。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <queue>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>网格与图路径算法。</summary>
    class GridPathClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        GridPathClassics() = delete;

        /// <summary>网格最短路径（左上到右下，0 通路 1 障碍）。</summary>
        [[nodiscard]] static Int32 GridShortestPath(const Int32* cells, SizeType rows,
                                                    SizeType columns) noexcept
        {
            if (cells == nullptr || rows == 0 || columns == 0) { return -1; }
            if (cells[0] != 0 || cells[(rows - 1) * columns + columns - 1] != 0) { return -1; }
            std::vector<Int32> distance(rows * columns, -1);
            std::queue<SizeType> queue;
            distance[0] = 0;
            queue.push(0);
            while (!queue.empty())
            {
                const SizeType current = queue.front();
                queue.pop();
                const SizeType row = current / columns;
                const SizeType column = current % columns;
                if (row == rows - 1 && column == columns - 1) { return distance[current]; }
                // 必须用有符号：邻居方向含 -1，存进 SizeType 会下溢成 SIZE_MAX
                const Int32 neighbors[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
                for (const auto& delta : neighbors)
                {
                    // 用有符号计算，避免 row+delta 在 0 处下溢
                    const Int64 nextRow = static_cast<Int64>(row) + delta[0];
                    const Int64 nextColumn = static_cast<Int64>(column) + delta[1];
                    if (nextRow < 0 || nextColumn < 0
                        || nextRow >= static_cast<Int64>(rows)
                        || nextColumn >= static_cast<Int64>(columns))
                    {
                        continue;
                    }
                    const SizeType next = static_cast<SizeType>(nextRow) * columns
                        + static_cast<SizeType>(nextColumn);
                    if (cells[next] == 0 && distance[next] < 0)
                    {
                        distance[next] = distance[current] + 1;
                        queue.push(next);
                    }
                }
            }
            return -1;
        }

        /// <summary>岛屿周长（1 陆地 0 水）。</summary>
        [[nodiscard]] static Int32 IslandPerimeter(const Int32* cells, SizeType rows,
                                                    SizeType columns) noexcept
        {
            if (cells == nullptr || rows == 0 || columns == 0) { return 0; }
            Int32 perimeter = 0;
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    if (cells[row * columns + column] == 0) { continue; }
                    perimeter += 4;
                    if (row > 0 && cells[(row - 1) * columns + column] != 0) { perimeter -= 2; }
                    if (column > 0 && cells[row * columns + column - 1] != 0) { perimeter -= 2; }
                }
            }
            return perimeter;
        }

        /// <summary>最大瓶颈路径：最大化路径上最小的边权（无则返回 -1）。</summary>
        /// <param name="edges">扁平三元组 (u, v, weight)。</param>
        /// <param name="edgeCount">边数。</param>
        /// <param name="nodeCount">节点数。</param>
        /// <param name="source">起点。</param>
        /// <param name="target">终点。</param>
        [[nodiscard]] static Int32 WidestPath(const Int32* edges, SizeType edgeCount,
                                              SizeType nodeCount, SizeType source,
                                              SizeType target) noexcept
        {
            if (edges == nullptr || nodeCount == 0 || source >= nodeCount || target >= nodeCount)
            {
                return -1;
            }
            std::vector<std::vector<std::pair<SizeType, Int32>>> adjacency(nodeCount);
            for (SizeType i = 0; i < edgeCount; ++i)
            {
                const SizeType u = static_cast<SizeType>(edges[i * 3]);
                const SizeType v = static_cast<SizeType>(edges[i * 3 + 1]);
                const Int32 weight = edges[i * 3 + 2];
                if (u < nodeCount && v < nodeCount)
                {
                    adjacency[u].push_back(std::make_pair(v, weight));
                    adjacency[v].push_back(std::make_pair(u, weight));
                }
            }
            const Int32 infinity = 0x7FFFFFFF;
            std::vector<Int32> best(nodeCount, -1);
            using Entry = std::pair<Int32, SizeType>;   // (负瓶颈, 节点)
            std::priority_queue<Entry> heap;
            best[source] = infinity;
            heap.push(Entry(-infinity, source));
            while (!heap.empty())
            {
                const Entry current = heap.top();
                heap.pop();
                const Int32 value = -current.first;
                if (value < best[current.second]) { continue; }
                for (const auto& next : adjacency[current.second])
                {
                    const Int32 candidate = (std::min)(value, next.second);
                    if (candidate > best[next.first])
                    {
                        best[next.first] = candidate;
                        heap.push(Entry(-candidate, next.first));
                    }
                }
            }
            return best[target];
        }

        /// <summary>统计以 prefix 开头的词数（线性扫描）。</summary>
        [[nodiscard]] static SizeType CountWordsWithPrefix(const char* const* words,
                                                           SizeType wordCount,
                                                           StringView prefix) noexcept
        {
            if (words == nullptr) { return 0; }
            SizeType count = 0;
            for (SizeType i = 0; i < wordCount; ++i)
            {
                const char* word = words[i];
                if (word == nullptr) { continue; }
                const StringView view(word);
                if (view.Length() >= prefix.Length()
                    && view.SubView(0, prefix.Length()) == prefix)
                {
                    ++count;
                }
            }
            return count;
        }
    };
}  // namespace ASL::Algorithms
