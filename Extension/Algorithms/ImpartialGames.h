#pragma once

// ============================================================================
//  Extension/Algorithms/ImpartialGames.h
//  无偏组合游戏：Nim 的异或判据 / 必胜着法；减法游戏的胜负与 Grundy 数
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  博弈搜索在库里只有井字棋这种完全信息极小极大；Nim 与减法游戏属于
//  **无偏组合游戏**，用 SG 定理（Grundy 数）可以在多项式时间内判定胜负，
//  不需要搜索整棵博弈树。这两个模型也是许多取子游戏的原型。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * Nim：每堆可取任意正数，取走最后一枚者胜（normal play）；
//    异或和非 0 为必胜，必胜着法是把某堆减到 `heap ^ xor`；
//  * 减法游戏：给定可取集合（正数、可重复），无法行动者负；
//    `stones == 0` 为负局；
//  * 非法输入（空指针、取 0）返回 false / 0。
//
//  复杂度
//  --------------------------------------------------------------------------
//  Nim O(堆数)；减法游戏 DP O(stones · 取法数)，Grundy 另加 mex 排序。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>无偏组合游戏工具集。</summary>
    class ImpartialGames final
    {
    public:
        /// <summary>Nim 的异或和。</summary>
        /// <param name="heaps">各堆石子数。</param>
        /// <param name="count">堆数。</param>
        /// <returns>异或和；空指针返回 0。</returns>
        [[nodiscard]] static UInt32 NimXor(const UInt32* heaps, SizeType count) noexcept
        {
            if (heaps == nullptr)
            {
                return 0;
            }
            UInt32 value = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                value ^= heaps[i];
            }
            return value;
        }

        /// <summary>Nim 当前局面是否为必胜态。</summary>
        /// <returns>异或和非 0 返回 true。</returns>
        [[nodiscard]] static bool NimWinning(const UInt32* heaps, SizeType count) noexcept
        {
            return NimXor(heaps, count) != 0;
        }

        /// <summary>给出一个 Nim 必胜着法。</summary>
        /// <param name="heaps">各堆石子数。</param>
        /// <param name="count">堆数。</param>
        /// <param name="heapIndex">输出被操作的堆下标。</param>
        /// <param name="newSize">输出操作后的石子数。</param>
        /// <returns>存在必胜着法返回 true。</returns>
        [[nodiscard]] static bool NimBestMove(const UInt32* heaps, SizeType count,
                                              UInt32& heapIndex, UInt32& newSize) noexcept
        {
            if (heaps == nullptr)
            {
                return false;
            }
            const UInt32 total = NimXor(heaps, count);
            if (total == 0)
            {
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt32 target = heaps[i] ^ total;
                if (target < heaps[i])
                {
                    heapIndex = static_cast<UInt32>(i);
                    newSize = target;
                    return true;
                }
            }
            return false;
        }

        /// <summary>减法游戏是否先手必胜。</summary>
        /// <param name="moves">允许取走的石子数（正数）。</param>
        /// <param name="count">取法个数。</param>
        /// <param name="stones">初始石子数。</param>
        /// <returns>必胜返回 true；非法输入返回 false。</returns>
        [[nodiscard]] static bool SubtractionGameWinning(const UInt32* moves, SizeType count,
                                                         UInt32 stones)
        {
            if (!ValidateMoves(moves, count))
            {
                return false;
            }
            std::vector<UInt8> winning(static_cast<SizeType>(stones) + 1, 0);
            for (UInt32 value = 1; value <= stones; ++value)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    const UInt32 move = moves[i];
                    if (move <= value && winning[value - move] == 0)
                    {
                        winning[value] = 1;
                        break;
                    }
                }
            }
            return winning[stones] != 0;
        }

        /// <summary>减法游戏单个局面的 Grundy 数（SG 值）。</summary>
        /// <param name="moves">允许取走的石子数（正数）。</param>
        /// <param name="count">取法个数。</param>
        /// <param name="stones">石子数。</param>
        /// <returns>mex 值；非法输入返回 0。</returns>
        [[nodiscard]] static UInt32 SubtractionGameGrundy(const UInt32* moves, SizeType count,
                                                          UInt32 stones)
        {
            if (!ValidateMoves(moves, count))
            {
                return 0;
            }
            std::vector<UInt32> grundy(static_cast<SizeType>(stones) + 1, 0);
            std::vector<UInt32> reachable;
            reachable.reserve(count);
            for (UInt32 value = 1; value <= stones; ++value)
            {
                reachable.clear();
                for (SizeType i = 0; i < count; ++i)
                {
                    if (moves[i] <= value)
                    {
                        reachable.push_back(grundy[value - moves[i]]);
                    }
                }
                std::sort(reachable.begin(), reachable.end());
                reachable.erase(std::unique(reachable.begin(), reachable.end()), reachable.end());
                UInt32 mex = 0;
                for (UInt32 candidate : reachable)
                {
                    if (candidate == mex)
                    {
                        ++mex;
                    }
                    else if (candidate > mex)
                    {
                        break;
                    }
                }
                grundy[value] = mex;
            }
            return grundy[stones];
        }

    private:
        /// <summary>取法集合必须非空、无 0。</summary>
        [[nodiscard]] static bool ValidateMoves(const UInt32* moves, SizeType count) noexcept
        {
            if (moves == nullptr || count == 0)
            {
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (moves[i] == 0)
                {
                    return false;
                }
            }
            return true;
        }
    };
}  // namespace ASL::Algorithms
