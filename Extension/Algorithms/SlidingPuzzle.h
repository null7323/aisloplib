#pragma once

// ============================================================================
//  Extension/Algorithms/SlidingPuzzle.h
//  8 数码（3×3 滑块）求解：可解性判定 + A*（曼哈顿距离）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  这是最短路径搜索的经典基准：状态数 9! = 362880（可解状态一半），
//  曼哈顿距离是**可采纳**启发式，A* 可以保证步数最少。库里既有通用图搜索，
//  但没有针对滑块的状态编码、可解性判定与移动序列输出，本文件补齐这一层。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 棋盘是长度 9 的字节数组，取值 0..8，0 表示空格，每个值恰好出现一次；
//  * 移动编码描述**空格**的移动方向：0 上、1 右、2 下、3 左；
//  * `Solve` 输出从 `start` 到 `goal` 的最短移动序列（空格视角）；
//    容量不足时只写前 `capacity` 步，但 `moveCount` 始终是完整步数；
//  * 可解性用"把起点按终点顺序映射后的逆序对奇偶"判定（3×3 只与奇偶有关）；
//  * 搜索节点上限 20 万，超过返回 `SearchLimit` 而不是无限占用内存。
//
//  复杂度
//  --------------------------------------------------------------------------
//  时间取决于状态数，最坏约 18 万个可解状态；空间 O(已访问状态)。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <queue>
#include <unordered_map>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>8 数码求解状态码。</summary>
    enum class SlidingPuzzleStatus : UInt8
    {
        /// <summary>已求出最短解。</summary>
        Solved = 0,
        /// <summary>输入不是 0..8 的排列。</summary>
        InvalidInput = 1,
        /// <summary>目标不可达（逆序对奇偶不符）。</summary>
        Unsolvable = 2,
        /// <summary>超过搜索节点上限。</summary>
        SearchLimit = 3
    };

    /// <summary>取状态码名称。</summary>
    /// <param name="status">状态码。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* SlidingPuzzleStatusName(SlidingPuzzleStatus status) noexcept
    {
        switch (status)
        {
        case SlidingPuzzleStatus::Solved: return "Solved";
        case SlidingPuzzleStatus::InvalidInput: return "InvalidInput";
        case SlidingPuzzleStatus::Unsolvable: return "Unsolvable";
        case SlidingPuzzleStatus::SearchLimit: return "SearchLimit";
        }
        return "Unknown";
    }

    /// <summary>3×3 滑块求解器。</summary>
    class SlidingPuzzle final
    {
    public:
        /// <summary>求从起点到终点的最短空格移动序列。</summary>
        /// <param name="start">起点棋盘（9 字节，0..8 的排列）。</param>
        /// <param name="goal">终点棋盘（同上）。</param>
        /// <param name="moves">输出移动序列，可为空。</param>
        /// <param name="capacity">`moves` 可写入的步数。</param>
        /// <param name="moveCount">输出完整最短步数。</param>
        /// <returns>状态码。</returns>
        [[nodiscard]] static SlidingPuzzleStatus Solve(const UInt8* start, const UInt8* goal,
                                                       UInt8* moves, SizeType capacity,
                                                       SizeType& moveCount)
        {
            moveCount = 0;
            if (start == nullptr || goal == nullptr || !IsPermutation(start) || !IsPermutation(goal))
            {
                return SlidingPuzzleStatus::InvalidInput;
            }
            const UInt64 startKey = Encode(start);
            const UInt64 goalKey = Encode(goal);
            if (startKey == goalKey)
            {
                return SlidingPuzzleStatus::Solved;
            }
            if (!IsSolvable(start, goal))
            {
                return SlidingPuzzleStatus::Unsolvable;
            }

            UInt8 goalPositions[9] = {};
            for (UInt32 i = 0; i < 9; ++i)
            {
                goalPositions[goal[i]] = static_cast<UInt8>(i);
            }

            struct Node final
            {
                UInt32 Estimate = 0;
                UInt32 Cost = 0;
                UInt64 Key = 0;
            };
            struct Compare final
            {
                bool operator()(const Node& left, const Node& right) const noexcept
                {
                    if (left.Estimate != right.Estimate)
                    {
                        return left.Estimate > right.Estimate;
                    }
                    return left.Cost < right.Cost;
                }
            };
            struct Parent final
            {
                UInt64 Key = 0;
                UInt8 Move = 0;
            };

            std::priority_queue<Node, std::vector<Node>, Compare> open;
            std::unordered_map<UInt64, UInt32> distance;
            std::unordered_map<UInt64, Parent> parent;
            distance.reserve(1u << 18);
            parent.reserve(1u << 18);

            distance[startKey] = 0;
            open.push(Node{Heuristic(start, goalPositions), 0, startKey});
            UInt64 currentKey = startKey;
            UInt32 expansions = 0;
            constexpr UInt32 kExpansionLimit = 200000;

            while (!open.empty())
            {
                const Node node = open.top();
                open.pop();
                const auto known = distance.find(node.Key);
                if (known == distance.end() || known->second != node.Cost)
                {
                    continue;
                }
                if (node.Key == goalKey)
                {
                    currentKey = node.Key;
                    break;
                }
                if (++expansions > kExpansionLimit)
                {
                    return SlidingPuzzleStatus::SearchLimit;
                }

                UInt8 board[9] = {};
                Decode(node.Key, board);
                UInt32 blank = 0;
                for (UInt32 i = 0; i < 9; ++i)
                {
                    if (board[i] == 0)
                    {
                        blank = i;
                        break;
                    }
                }
                const Int32 x = static_cast<Int32>(blank % 3);
                const Int32 y = static_cast<Int32>(blank / 3);
                static constexpr Int32 kDx[4] = {0, 1, 0, -1};
                static constexpr Int32 kDy[4] = {-1, 0, 1, 0};
                for (UInt32 move = 0; move < 4; ++move)
                {
                    const Int32 nx = x + kDx[move];
                    const Int32 ny = y + kDy[move];
                    if (nx < 0 || ny < 0 || nx >= 3 || ny >= 3)
                    {
                        continue;
                    }
                    const UInt32 target = static_cast<UInt32>(ny) * 3 + static_cast<UInt32>(nx);
                    UInt8 next[9] = {};
                    for (UInt32 i = 0; i < 9; ++i)
                    {
                        next[i] = board[i];
                    }
                    next[blank] = next[target];
                    next[target] = 0;
                    const UInt64 nextKey = Encode(next);
                    const UInt32 nextCost = node.Cost + 1;
                    const auto existing = distance.find(nextKey);
                    if (existing != distance.end() && existing->second <= nextCost)
                    {
                        continue;
                    }
                    distance[nextKey] = nextCost;
                    parent[nextKey] = Parent{node.Key, static_cast<UInt8>(move)};
                    open.push(Node{nextCost + Heuristic(next, goalPositions), nextCost, nextKey});
                }
            }
            if (currentKey != goalKey)
            {
                return SlidingPuzzleStatus::SearchLimit;
            }

            // 回溯并反转为从起点出发的顺序。
            std::vector<UInt8> reversed;
            UInt64 cursor = goalKey;
            while (cursor != startKey)
            {
                const auto entry = parent.find(cursor);
                if (entry == parent.end())
                {
                    return SlidingPuzzleStatus::SearchLimit;
                }
                reversed.push_back(entry->second.Move);
                cursor = entry->second.Key;
            }
            moveCount = reversed.size();
            if (moves != nullptr)
            {
                const SizeType limit = capacity < reversed.size() ? capacity : reversed.size();
                for (SizeType i = 0; i < limit; ++i)
                {
                    moves[i] = reversed[reversed.size() - 1 - i];
                }
            }
            return SlidingPuzzleStatus::Solved;
        }

        /// <summary>判断两个合法棋盘之间是否可达。</summary>
        /// <param name="start">起点。</param>
        /// <param name="goal">终点。</param>
        /// <returns>可达返回 true；输入非法也返回 false。</returns>
        [[nodiscard]] static bool IsSolvable(const UInt8* start, const UInt8* goal) noexcept
        {
            if (start == nullptr || goal == nullptr || !IsPermutation(start) || !IsPermutation(goal))
            {
                return false;
            }
            UInt8 goalOrder[9] = {};
            for (UInt32 i = 0; i < 9; ++i)
            {
                goalOrder[goal[i]] = static_cast<UInt8>(i);
            }
            UInt32 mapped[8] = {};
            UInt32 mappedCount = 0;
            for (UInt32 i = 0; i < 9; ++i)
            {
                if (start[i] != 0)
                {
                    mapped[mappedCount] = goalOrder[start[i]];
                    ++mappedCount;
                }
            }
            UInt32 inversions = 0;
            for (UInt32 i = 0; i < mappedCount; ++i)
            {
                for (UInt32 j = i + 1; j < mappedCount; ++j)
                {
                    if (mapped[i] > mapped[j])
                    {
                        ++inversions;
                    }
                }
            }
            return (inversions & 1u) == 0;
        }

    private:
        /// <summary>校验是否为 0..8 的排列。</summary>
        [[nodiscard]] static bool IsPermutation(const UInt8* board) noexcept
        {
            bool seen[9] = {};
            for (UInt32 i = 0; i < 9; ++i)
            {
                if (board[i] > 8 || seen[board[i]])
                {
                    return false;
                }
                seen[board[i]] = true;
            }
            return true;
        }

        /// <summary>把 9 个 4 位块打包成 36 位键。</summary>
        [[nodiscard]] static UInt64 Encode(const UInt8* board) noexcept
        {
            UInt64 key = 0;
            for (UInt32 i = 0; i < 9; ++i)
            {
                key |= static_cast<UInt64>(board[i]) << (4 * i);
            }
            return key;
        }

        /// <summary>解包。</summary>
        static void Decode(UInt64 key, UInt8* board) noexcept
        {
            for (UInt32 i = 0; i < 9; ++i)
            {
                board[i] = static_cast<UInt8>((key >> (4 * i)) & 0x0F);
            }
        }

        /// <summary>曼哈顿距离之和。</summary>
        [[nodiscard]] static UInt32 Heuristic(const UInt8* board,
                                              const UInt8* goalPositions) noexcept
        {
            UInt32 distance = 0;
            for (UInt32 i = 0; i < 9; ++i)
            {
                const UInt8 tile = board[i];
                if (tile == 0)
                {
                    continue;
                }
                const UInt32 target = goalPositions[tile];
                const Int32 dx = static_cast<Int32>(i % 3) - static_cast<Int32>(target % 3);
                const Int32 dy = static_cast<Int32>(i / 3) - static_cast<Int32>(target / 3);
                distance += static_cast<UInt32>((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy));
            }
            return distance;
        }
    };
}  // namespace ASL::Algorithms
