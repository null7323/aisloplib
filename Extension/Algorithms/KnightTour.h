#pragma once

// ============================================================================
//  Extension/Algorithms/KnightTour.h
//  骑士巡游：Warnsdorff 启发式 + 回溯，求覆盖全盘的骑士路径
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Algorithms/ 有通用图搜索、Hamilton 路相关的精确覆盖，但没有"棋盘上按
//  骑士步法一次走遍所有格子"的专用求解器。朴素的 DFS 在 8×8 上几乎必然
//  爆炸；Warnsdorff 规则（优先走"后继最少"的格子）把搜索压到可接受范围，
//  失败时再回溯，保证找到的路径合法且覆盖全盘。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 路径以格子下标（行优先）输出，长度等于 `width * height`；
//  * 只支持格子数 ≤ 64（8×8）的棋盘，超过返回 false；
//  * 起点越界、宽或高为 0 返回 false；
//  * `path` 容量不足时仍返回 true，只写入前 `capacity` 个格子；
//  * 候选后继按"后续可走步数"升序尝试，平局按固定偏移顺序，结果确定。
//
//  复杂度
//  --------------------------------------------------------------------------
//  最坏指数级，但 Warnsdorff 排序把常见棋盘（5×6 以上）压到近线性；
//  额外空间 O(格子数)。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>骑士巡游求解器。</summary>
    class KnightTour final
    {
    public:
        /// <summary>支持的最大格子数。</summary>
        static constexpr UInt32 MaxCells = 64;

        /// <summary>求一条覆盖全盘的骑士路径。</summary>
        /// <param name="width">棋盘宽。</param>
        /// <param name="height">棋盘高。</param>
        /// <param name="startX">起点列。</param>
        /// <param name="startY">起点行。</param>
        /// <param name="path">输出格子下标（行优先），可为空。</param>
        /// <param name="capacity">`path` 可写入的个数。</param>
        /// <returns>找到完整巡游返回 true。</returns>
        [[nodiscard]] static bool FindTour(UInt32 width, UInt32 height, UInt32 startX,
                                           UInt32 startY, UInt32* path, SizeType capacity)
        {
            if (width == 0 || height == 0 || startX >= width || startY >= height)
            {
                return false;
            }
            const SizeType cells = static_cast<SizeType>(width) * height;
            if (cells > MaxCells)
            {
                return false;
            }
            std::vector<UInt8> visited(cells, 0);
            std::vector<UInt32> route;
            route.reserve(cells);
            const UInt32 start = startY * width + startX;
            visited[start] = 1;
            route.push_back(start);
            if (!Search(start, cells, width, height, visited, route))
            {
                return false;
            }
            if (path != nullptr)
            {
                const SizeType limit = capacity < cells ? capacity : cells;
                for (SizeType i = 0; i < limit; ++i)
                {
                    path[i] = route[i];
                }
            }
            return true;
        }

    private:
        /// <summary>骑士的八个偏移。</summary>
        static constexpr Int32 Offsets[8][2] = {
            {1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}
        };

        /// <summary>从某格出发还能走多少步。</summary>
        [[nodiscard]] static UInt32 OnwardDegree(UInt32 cell, UInt32 width, UInt32 height,
                                                 const std::vector<UInt8>& visited) noexcept
        {
            const Int32 x = static_cast<Int32>(cell % width);
            const Int32 y = static_cast<Int32>(cell / width);
            UInt32 degree = 0;
            for (UInt32 k = 0; k < 8; ++k)
            {
                const Int32 nx = x + Offsets[k][0];
                const Int32 ny = y + Offsets[k][1];
                if (nx < 0 || ny < 0 || nx >= static_cast<Int32>(width) ||
                    ny >= static_cast<Int32>(height))
                {
                    continue;
                }
                const UInt32 next = static_cast<UInt32>(ny) * width + static_cast<UInt32>(nx);
                if (visited[next] == 0)
                {
                    ++degree;
                }
            }
            return degree;
        }

        /// <summary>按 Warnsdorff 顺序递归回溯。</summary>
        [[nodiscard]] static bool Search(UInt32 cell, SizeType total, UInt32 width, UInt32 height,
                                         std::vector<UInt8>& visited, std::vector<UInt32>& route)
        {
            if (route.size() == total)
            {
                return true;
            }
            const Int32 x = static_cast<Int32>(cell % width);
            const Int32 y = static_cast<Int32>(cell / width);
            UInt32 candidates[8] = {};
            UInt32 degrees[8] = {};
            UInt32 count = 0;
            for (UInt32 k = 0; k < 8; ++k)
            {
                const Int32 nx = x + Offsets[k][0];
                const Int32 ny = y + Offsets[k][1];
                if (nx < 0 || ny < 0 || nx >= static_cast<Int32>(width) ||
                    ny >= static_cast<Int32>(height))
                {
                    continue;
                }
                const UInt32 next = static_cast<UInt32>(ny) * width + static_cast<UInt32>(nx);
                if (visited[next] != 0)
                {
                    continue;
                }
                const UInt32 degree = OnwardDegree(next, width, height, visited);
                // 插入排序：按后续步数升序，平局保持偏移顺序。
                UInt32 position = count;
                while (position > 0 && degrees[position - 1] > degree)
                {
                    candidates[position] = candidates[position - 1];
                    degrees[position] = degrees[position - 1];
                    --position;
                }
                candidates[position] = next;
                degrees[position] = degree;
                ++count;
            }
            for (UInt32 i = 0; i < count; ++i)
            {
                const UInt32 next = candidates[i];
                visited[next] = 1;
                route.push_back(next);
                if (Search(next, total, width, height, visited, route))
                {
                    return true;
                }
                route.pop_back();
                visited[next] = 0;
            }
            return false;
        }
    };
}  // namespace ASL::Algorithms
