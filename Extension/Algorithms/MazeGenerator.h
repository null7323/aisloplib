#pragma once

// ============================================================================
//  Extension/Algorithms/MazeGenerator.h
//  完美迷宫：随机回溯生成 + 最短路求解
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Algorithms/ 有图搜索与网格索引，但没有"生成一张保证连通且无环的网格
//  迷宫"这一层。随机回溯（recursive backtracker）生成的是**完美迷宫**：
//  任意两格之间恰有一条路径，边数恒为 `格子数 - 1`，没有回路。这类结构
//  常用于关卡生成、程序化内容与网格寻路测试。
//
//  实现要点
//  * 墙体用每格两个二进制位表示：bit0 = 右侧可通，bit1 = 下方可通；
//    边界墙不存储，访问器对越界返回 false；
//  * 随机数用固定 LCG（同一 seed 必然生成同一张迷宫），便于对拍；
//  * 生成用显式栈迭代，避免深递归；
//  * `Solve` 用 BFS 求最短路径，返回路径格子数（含起终点），并按容量把
//    路径从起点开始写入输出。
//
//  复杂度
//  --------------------------------------------------------------------------
//  生成 O(格子数)，求解 O(格子数)，两者都只分配线性大小的临时数组。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>完美迷宫生成器与求解器。</summary>
    class MazeGenerator final
    {
    public:
        /// <summary>构造指定尺寸与种子的迷宫。</summary>
        /// <param name="width">宽度（列数）。</param>
        /// <param name="height">高度（行数）。</param>
        /// <param name="seed">随机种子。</param>
        MazeGenerator(UInt32 width, UInt32 height, UInt64 seed)
            : width_(width)
            , height_(height)
            , seed_(seed)
            , state_(seed)
        {
        }

        /// <summary>用当前种子重新生成迷宫（重复调用结果一致）。</summary>
        void Generate()
        {
            open_.clear();
            const SizeType cells = CellCount();
            if (cells == 0 || cells > 0xFFFFFFFFull)
            {
                return;
            }
            state_ = seed_;
            open_.assign(cells, 0);
            std::vector<UInt8> visited(cells, 0);
            std::vector<UInt32> stack;
            stack.reserve(cells);
            stack.push_back(0);
            visited[0] = 1;

            while (!stack.empty())
            {
                const UInt32 cell = stack.back();
                const UInt32 x = cell % width_;
                const UInt32 y = cell / width_;
                UInt32 neighbours[4] = {};
                UInt32 neighbourCount = 0;
                if (x + 1 < width_ && visited[cell + 1] == 0)
                {
                    neighbours[neighbourCount++] = cell + 1;
                }
                if (x > 0 && visited[cell - 1] == 0)
                {
                    neighbours[neighbourCount++] = cell - 1;
                }
                if (y + 1 < height_ && visited[cell + width_] == 0)
                {
                    neighbours[neighbourCount++] = cell + width_;
                }
                if (y > 0 && visited[cell - width_] == 0)
                {
                    neighbours[neighbourCount++] = cell - width_;
                }
                if (neighbourCount == 0)
                {
                    stack.pop_back();
                    continue;
                }
                const UInt32 chosen = neighbours[NextRandom() % neighbourCount];
                const UInt32 chosenX = chosen % width_;
                const UInt32 chosenY = chosen / width_;
                if (chosenX == x + 1)
                {
                    open_[cell] |= 0x01u;
                }
                else if (chosenX + 1 == x)
                {
                    open_[chosen] |= 0x01u;
                }
                else if (chosenY == y + 1)
                {
                    open_[cell] |= 0x02u;
                }
                else
                {
                    open_[chosen] |= 0x02u;
                }
                visited[chosen] = 1;
                stack.push_back(chosen);
            }
        }

        /// <summary>宽度（列数）。</summary>
        [[nodiscard]] UInt32 Width() const noexcept { return width_; }

        /// <summary>高度（行数）。</summary>
        [[nodiscard]] UInt32 Height() const noexcept { return height_; }

        /// <summary>格子总数（未生成时为声明尺寸的乘积）。</summary>
        [[nodiscard]] SizeType CellCount() const noexcept
        {
            return static_cast<SizeType>(width_) * static_cast<SizeType>(height_);
        }

        /// <summary>右侧是否可通。</summary>
        /// <param name="x">列。</param>
        /// <param name="y">行。</param>
        /// <returns>可通返回 true；越界或边界墙返回 false。</returns>
        [[nodiscard]] bool IsOpenRight(UInt32 x, UInt32 y) const noexcept
        {
            if (x + 1 >= width_ || y >= height_)
            {
                return false;
            }
            const SizeType index = static_cast<SizeType>(y) * width_ + x;
            return index < open_.size() && (open_[index] & 0x01u) != 0;
        }

        /// <summary>下方是否可通。</summary>
        /// <param name="x">列。</param>
        /// <param name="y">行。</param>
        /// <returns>可通返回 true；越界或边界墙返回 false。</returns>
        [[nodiscard]] bool IsOpenDown(UInt32 x, UInt32 y) const noexcept
        {
            if (y + 1 >= height_ || x >= width_)
            {
                return false;
            }
            const SizeType index = static_cast<SizeType>(y) * width_ + x;
            return index < open_.size() && (open_[index] & 0x02u) != 0;
        }

        /// <summary>求两格之间的最短路径（BFS）。</summary>
        /// <param name="startX">起点列。</param>
        /// <param name="startY">起点行。</param>
        /// <param name="goalX">终点列。</param>
        /// <param name="goalY">终点行。</param>
        /// <param name="path">输出格子下标（行优先），从起点开始；可为空。</param>
        /// <param name="capacity">`path` 可写入的个数。</param>
        /// <returns>路径格子数（含起终点）；不可达或坐标越界返回 0。</returns>
        [[nodiscard]] SizeType Solve(UInt32 startX, UInt32 startY, UInt32 goalX, UInt32 goalY,
                                     UInt32* path, SizeType capacity) const
        {
            const SizeType cells = CellCount();
            if (cells == 0 || startX >= width_ || startY >= height_ ||
                goalX >= width_ || goalY >= height_ || open_.size() != cells)
            {
                return 0;
            }
            const UInt32 start = startY * width_ + startX;
            const UInt32 goal = goalY * width_ + goalX;
            if (start == goal)
            {
                if (path != nullptr && capacity != 0)
                {
                    path[0] = start;
                }
                return 1;
            }

            const UInt32 invalid = 0xFFFFFFFFu;
            std::vector<UInt32> parent(cells, invalid);
            std::vector<UInt32> queue;
            queue.reserve(cells);
            parent[start] = start;
            queue.push_back(start);
            SizeType head = 0;
            while (head < queue.size() && parent[goal] == invalid)
            {
                const UInt32 cell = queue[head++];
                const UInt32 x = cell % width_;
                const UInt32 y = cell / width_;
                UInt32 next[4] = {};
                UInt32 nextCount = 0;
                if (IsOpenRight(x, y))
                {
                    next[nextCount++] = cell + 1;
                }
                if (x > 0 && IsOpenRight(x - 1, y))
                {
                    next[nextCount++] = cell - 1;
                }
                if (IsOpenDown(x, y))
                {
                    next[nextCount++] = cell + width_;
                }
                if (y > 0 && IsOpenDown(x, y - 1))
                {
                    next[nextCount++] = cell - width_;
                }
                for (UInt32 k = 0; k < nextCount; ++k)
                {
                    if (parent[next[k]] == invalid)
                    {
                        parent[next[k]] = cell;
                        queue.push_back(next[k]);
                    }
                }
            }
            if (parent[goal] == invalid)
            {
                return 0;
            }

            SizeType length = 1;
            for (UInt32 cell = goal; cell != start; cell = parent[cell])
            {
                ++length;
            }
            if (path != nullptr)
            {
                SizeType position = length;
                UInt32 cell = goal;
                while (cell != start)
                {
                    --position;
                    if (position < capacity)
                    {
                        path[position] = cell;
                    }
                    cell = parent[cell];
                }
                if (capacity != 0)
                {
                    path[0] = start;
                }
            }
            return length;
        }

    private:
        /// <summary>固定 LCG：同一 seed 产生同一序列。</summary>
        [[nodiscard]] UInt32 NextRandom() noexcept
        {
            state_ = state_ * 6364136223846793005ull + 1442695040888963407ull;
            return static_cast<UInt32>(state_ >> 33);
        }

        /// <summary>宽度。</summary>
        UInt32 width_ = 0;
        /// <summary>高度。</summary>
        UInt32 height_ = 0;
        /// <summary>种子。</summary>
        UInt64 seed_ = 0;
        /// <summary>随机状态。</summary>
        UInt64 state_ = 0;
        /// <summary>每格墙位：bit0 右、bit1 下。</summary>
        std::vector<UInt8> open_;
    };
}  // namespace ASL::Algorithms
