#pragma once

// ============================================================================
//  Extension/Algorithms/GridComponentClassics.h
//  网格连通经典题：腐烂橘子 / 最短桥 / 太平洋大西洋 / 最大岛屿面积
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  四题都是明确的网格 BFS/DFS 题面求解；核心 `Algorithms/` 只保留通用图算法。
//  按项目约定物理分组到 Extension，命名空间仍为 ASL::*。实现统一使用
//  行优先网格与显式队列（std::vector 充当 BFS 队列），不递归、不爆栈。
//
//  网格约定
//  --------------------------------------------------------------------------
//  * 行优先展平，`rows × cols`；越界/空输入按各函数返回失败值；
//  * `RottingOranges`：0 空、1 新鲜、2 腐烂；每轮四邻扩散，返回分钟数，
//    无法全部腐烂返回 -1；
//  * `ShortestBridge`：0 水、1 陆，保证恰有两座四连通岛；返回最少填海格数，
//    输入非法或不是两座岛返回 -1；
//  * `PacificAtlantic`：左上边缘为太平洋、右下边缘为大西洋；水向不高于自己的
//    四邻流动，返回同时能到达两洋的格子数；
//  * `MaxIslandArea`：0 水、1 陆，返回最大四连通岛屿面积。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>网格连通经典问题求解器。</summary>
    class GridComponentClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        GridComponentClassics() = delete;

        /// <summary>腐烂橘子扩散时间。</summary>
        /// <param name="grid">0 空 / 1 新鲜 / 2 腐烂。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>全部腐烂所需分钟；不可能返回 -1。</returns>
        [[nodiscard]] static Int32 RottingOranges(const Int32* grid, SizeType rows,
                                                  SizeType cols)
        {
            if (grid == nullptr || rows == 0 || cols == 0)
            {
                return 0;
            }
            const SizeType total = rows * cols;
            std::vector<Int32> cells(grid, grid + total);
            std::vector<SizeType> queue;
            queue.reserve(total);
            SizeType fresh = 0;
            for (SizeType index = 0; index < total; ++index)
            {
                if (cells[index] == 1)
                {
                    ++fresh;
                }
                else if (cells[index] == 2)
                {
                    queue.push_back(index);
                }
            }
            if (fresh == 0)
            {
                return 0;
            }
            Int32 minutes = 0;
            SizeType begin = 0;
            while (begin < queue.size())
            {
                const SizeType end = queue.size();
                bool spread = false;
                for (; begin < end; ++begin)
                {
                    const SizeType index = queue[begin];
                    const SizeType row = index / cols;
                    const SizeType col = index % cols;
                    const SizeType neighbours[4] = {
                        (row > 0) ? index - cols : total,
                        (row + 1 < rows) ? index + cols : total,
                        (col > 0) ? index - 1 : total,
                        (col + 1 < cols) ? index + 1 : total,
                    };
                    for (const SizeType next : neighbours)
                    {
                        if (next < total && cells[next] == 1)
                        {
                            cells[next] = 2;
                            --fresh;
                            queue.push_back(next);
                            spread = true;
                        }
                    }
                }
                if (spread)
                {
                    ++minutes;
                }
            }
            return (fresh == 0) ? minutes : -1;
        }

        /// <summary>连接两座岛的最少填海格数。</summary>
        /// <param name="grid">0 水 / 1 陆。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>最少填海数；非法或岛数不为 2 返回 -1。</returns>
        [[nodiscard]] static Int32 ShortestBridge(const Int32* grid, SizeType rows,
                                                  SizeType cols)
        {
            if (grid == nullptr || rows == 0 || cols == 0)
            {
                return -1;
            }
            const SizeType total = rows * cols;
            std::vector<UInt8> island(total, 0);
            std::vector<SizeType> stack;
            SizeType first = total;
            for (SizeType index = 0; index < total; ++index)
            {
                if (grid[index] == 1)
                {
                    if (first == total)
                    {
                        first = index;
                    }
                }
            }
            if (first == total)
            {
                return -1;
            }
            // 洪泛第一座岛，并把与它相邻的水格作为 BFS 起点。
            stack.push_back(first);
            island[first] = 1;
            std::vector<SizeType> queue;
            while (!stack.empty())
            {
                const SizeType index = stack.back();
                stack.pop_back();
                const SizeType row = index / cols;
                const SizeType col = index % cols;
                const SizeType neighbours[4] = {
                    (row > 0) ? index - cols : total,
                    (row + 1 < rows) ? index + cols : total,
                    (col > 0) ? index - 1 : total,
                    (col + 1 < cols) ? index + 1 : total,
                };
                for (const SizeType next : neighbours)
                {
                    if (next >= total)
                    {
                        continue;
                    }
                    if (grid[next] == 1 && island[next] == 0)
                    {
                        island[next] = 1;
                        stack.push_back(next);
                    }
                    else if (grid[next] == 0 && island[next] == 0)
                    {
                        island[next] = 2;   // 第一圈水，距离 1
                        queue.push_back(next);
                    }
                }
            }
            // 多源 BFS：越过水格直到碰到另一座岛的陆地。
            Int32 distance = 1;
            SizeType begin = 0;
            while (begin < queue.size())
            {
                const SizeType end = queue.size();
                for (; begin < end; ++begin)
                {
                    const SizeType index = queue[begin];
                    const SizeType row = index / cols;
                    const SizeType col = index % cols;
                    const SizeType neighbours[4] = {
                        (row > 0) ? index - cols : total,
                        (row + 1 < rows) ? index + cols : total,
                        (col > 0) ? index - 1 : total,
                        (col + 1 < cols) ? index + 1 : total,
                    };
                    for (const SizeType next : neighbours)
                    {
                        if (next >= total || island[next] != 0)
                        {
                            continue;
                        }
                        if (grid[next] == 1)
                        {
                            return distance;
                        }
                        island[next] = 2;
                        queue.push_back(next);
                    }
                }
                ++distance;
            }
            return -1;
        }

        /// <summary>同时流向太平洋与大西洋的格子数。</summary>
        /// <param name="heights">高度数组。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>格子数；空输入返回 0。</returns>
        [[nodiscard]] static SizeType PacificAtlantic(const Int32* heights, SizeType rows,
                                                      SizeType cols)
        {
            if (heights == nullptr || rows == 0 || cols == 0)
            {
                return 0;
            }
            const SizeType total = rows * cols;
            std::vector<UInt8> pacific(total, 0);
            std::vector<UInt8> atlantic(total, 0);
            std::vector<SizeType> queue;
            queue.reserve(total);
            for (SizeType row = 0; row < rows; ++row)
            {
                const SizeType index = row * cols;
                if (pacific[index] == 0)
                {
                    pacific[index] = 1;
                    queue.push_back(index);
                }
            }
            for (SizeType col = 0; col < cols; ++col)
            {
                if (pacific[col] == 0)
                {
                    pacific[col] = 1;
                    queue.push_back(col);
                }
            }
            FloodHigher(heights, rows, cols, pacific, queue);
            std::vector<SizeType> atlanticQueue;
            atlanticQueue.reserve(total);
            for (SizeType row = 0; row < rows; ++row)
            {
                const SizeType index = row * cols + (cols - 1);
                if (atlantic[index] == 0)
                {
                    atlantic[index] = 1;
                    atlanticQueue.push_back(index);
                }
            }
            for (SizeType col = 0; col < cols; ++col)
            {
                const SizeType index = (rows - 1) * cols + col;
                if (atlantic[index] == 0)
                {
                    atlantic[index] = 1;
                    atlanticQueue.push_back(index);
                }
            }
            FloodHigher(heights, rows, cols, atlantic, atlanticQueue);

            SizeType count = 0;
            for (SizeType index = 0; index < total; ++index)
            {
                if (pacific[index] != 0 && atlantic[index] != 0)
                {
                    ++count;
                }
            }
            return count;
        }

        /// <summary>最大四连通岛屿面积。</summary>
        /// <param name="grid">0 水 / 1 陆。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>最大面积；空输入或全水返回 0。</returns>
        [[nodiscard]] static SizeType MaxIslandArea(const Int32* grid, SizeType rows,
                                                    SizeType cols)
        {
            if (grid == nullptr || rows == 0 || cols == 0)
            {
                return 0;
            }
            const SizeType total = rows * cols;
            std::vector<UInt8> visited(total, 0);
            std::vector<SizeType> stack;
            SizeType best = 0;
            for (SizeType start = 0; start < total; ++start)
            {
                if (grid[start] != 1 || visited[start] != 0)
                {
                    continue;
                }
                visited[start] = 1;
                stack.push_back(start);
                SizeType area = 0;
                while (!stack.empty())
                {
                    const SizeType index = stack.back();
                    stack.pop_back();
                    ++area;
                    const SizeType row = index / cols;
                    const SizeType col = index % cols;
                    const SizeType neighbours[4] = {
                        (row > 0) ? index - cols : total,
                        (row + 1 < rows) ? index + cols : total,
                        (col > 0) ? index - 1 : total,
                        (col + 1 < cols) ? index + 1 : total,
                    };
                    for (const SizeType next : neighbours)
                    {
                        if (next < total && grid[next] == 1 && visited[next] == 0)
                        {
                            visited[next] = 1;
                            stack.push_back(next);
                        }
                    }
                }
                if (area > best)
                {
                    best = area;
                }
            }
            return best;
        }

    private:
        /// <summary>从已入队边界向高度不降的四邻洪泛。</summary>
        static void FloodHigher(const Int32* heights, SizeType rows, SizeType cols,
                                std::vector<UInt8>& reached, std::vector<SizeType>& queue)
        {
            const SizeType total = rows * cols;
            SizeType begin = 0;
            while (begin < queue.size())
            {
                const SizeType index = queue[begin++];
                const SizeType row = index / cols;
                const SizeType col = index % cols;
                const SizeType neighbours[4] = {
                    (row > 0) ? index - cols : total,
                    (row + 1 < rows) ? index + cols : total,
                    (col > 0) ? index - 1 : total,
                    (col + 1 < cols) ? index + 1 : total,
                };
                for (const SizeType next : neighbours)
                {
                    if (next < total && reached[next] == 0 && heights[next] >= heights[index])
                    {
                        reached[next] = 1;
                        queue.push_back(next);
                    }
                }
            }
        }
    };
}  // namespace ASL::Algorithms
