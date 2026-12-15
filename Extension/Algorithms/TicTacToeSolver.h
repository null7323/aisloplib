#pragma once

// ============================================================================
//  Extension/Algorithms/TicTacToeSolver.h
//  井字棋：合法性校验 + 完全信息极小极大（Alpha-Beta）求解
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里没有对抗搜索。井字棋状态空间只有 3^9 = 19683 个，适合作为
//  minimax / alpha-beta 的最小完整示例与测试夹具：给定局面能算出确切分值
//  和全部最优着法，不需要启发式。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 棋盘是长度 9 的字符数组，下标 0..8 行优先，取值 `'X'`、`'O'`、`'.'`；
//  * `Score` 返回"轮到 `player` 走"时该玩家的理论分值：赢 +1、和 0、输 -1；
//    终局局面直接返回结果，与轮到谁无关；
//  * `BestMove` 只在非终局调用有意义，返回第一个最优着法的下标；
//    终局或非法局面返回 -1，分值放在输出参数；
//  * 非法局面（双方同时连成线、X/O 数量差不在 {0,1}、X 赢却数量不等）
//    一律返回 `InvalidScore` / -1，不做猜测性修正。
//
//  复杂度
//  --------------------------------------------------------------------------
//  最坏 O(9!) 但 Alpha-Beta 剪枝后实际不到 2 万节点，单次求解远小于 1ms。
// ============================================================================

#include "../../ASL/Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>井字棋完全信息求解器。</summary>
    class TicTacToeSolver final
    {
    public:
        /// <summary>非法局面的分值。</summary>
        static constexpr Int32 InvalidScore = -2;
        /// <summary>和棋分值。</summary>
        static constexpr Int32 DrawScore = 0;
        /// <summary>非法/无需着法时的着法下标。</summary>
        static constexpr Int32 InvalidMove = -1;

        /// <summary>校验局面是否合法。</summary>
        /// <param name="board">长度 9 的棋盘。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const char* board) noexcept
        {
            if (board == nullptr)
            {
                return false;
            }
            UInt32 countX = 0;
            UInt32 countO = 0;
            for (UInt32 i = 0; i < 9; ++i)
            {
                if (board[i] == 'X')
                {
                    ++countX;
                }
                else if (board[i] == 'O')
                {
                    ++countO;
                }
                else if (board[i] != '.')
                {
                    return false;
                }
            }
            if (countX != countO && countX != countO + 1)
            {
                return false;
            }
            const bool xWins = HasLine(board, 'X');
            const bool oWins = HasLine(board, 'O');
            if (xWins && oWins)
            {
                return false;
            }
            if (xWins && countX != countO + 1)
            {
                return false;
            }
            if (oWins && countX != countO)
            {
                return false;
            }
            return true;
        }

        /// <summary>计算轮到某玩家时的理论分值。</summary>
        /// <param name="board">长度 9 的棋盘（调用方保证以 `\0` 结尾更安全）。</param>
        /// <param name="player">`'X'` 或 `'O'`。</param>
        /// <returns>+1 / 0 / -1；非法返回 `InvalidScore`。</returns>
        [[nodiscard]] static Int32 Score(const char* board, char player) noexcept
        {
            if (board == nullptr || (player != 'X' && player != 'O') || !IsValid(board))
            {
                return InvalidScore;
            }
            char working[9] = {};
            for (UInt32 i = 0; i < 9; ++i)
            {
                working[i] = board[i];
            }
            const Int32 value = Minimax(working, player, -1, 1);
            return (player == 'X') ? value : -value;
        }

        /// <summary>求最佳着法与该着法下的分值。</summary>
        /// <param name="board">长度 9 的棋盘。</param>
        /// <param name="player">轮到走的玩家。</param>
        /// <param name="score">输出该玩家的理论分值。</param>
        /// <returns>最优着法下标；终局或非法返回 -1。</returns>
        [[nodiscard]] static Int32 BestMove(const char* board, char player, Int32& score) noexcept
        {
            score = InvalidScore;
            if (board == nullptr || (player != 'X' && player != 'O') || !IsValid(board))
            {
                return InvalidMove;
            }
            char working[9] = {};
            bool hasEmpty = false;
            for (UInt32 i = 0; i < 9; ++i)
            {
                working[i] = board[i];
                if (working[i] == '.')
                {
                    hasEmpty = true;
                }
            }
            if (!hasEmpty || HasLine(working, 'X') || HasLine(working, 'O'))
            {
                score = Score(board, player);
                return InvalidMove;
            }

            const char opponent = (player == 'X') ? 'O' : 'X';
            Int32 bestValue = (player == 'X') ? -2 : 2;
            Int32 bestCell = InvalidMove;
            for (UInt32 i = 0; i < 9; ++i)
            {
                if (working[i] != '.')
                {
                    continue;
                }
                working[i] = player;
                const Int32 value = Minimax(working, opponent, -1, 1);
                working[i] = '.';
                if (player == 'X')
                {
                    if (value > bestValue)
                    {
                        bestValue = value;
                        bestCell = static_cast<Int32>(i);
                    }
                }
                else
                {
                    if (value < bestValue)
                    {
                        bestValue = value;
                        bestCell = static_cast<Int32>(i);
                    }
                }
            }
            score = (player == 'X') ? bestValue : -bestValue;
            return bestCell;
        }

        /// <summary>求最佳着法（丢弃分值）。</summary>
        /// <param name="board">长度 9 的棋盘。</param>
        /// <param name="player">轮到走的玩家。</param>
        /// <returns>最优着法下标；终局或非法返回 -1。</returns>
        [[nodiscard]] static Int32 BestMove(const char* board, char player) noexcept
        {
            Int32 score = InvalidScore;
            return BestMove(board, player, score);
        }

    private:
        /// <summary>八条连线的三格下标。</summary>
        static constexpr UInt32 Lines[8][3] = {
            {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
            {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
            {0, 4, 8}, {2, 4, 6}
        };

        /// <summary>某玩家是否已连成线。</summary>
        [[nodiscard]] static bool HasLine(const char* board, char player) noexcept
        {
            for (UInt32 line = 0; line < 8; ++line)
            {
                if (board[Lines[line][0]] == player && board[Lines[line][1]] == player &&
                    board[Lines[line][2]] == player)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>棋盘是否已满。</summary>
        [[nodiscard]] static bool IsFull(const char* board) noexcept
        {
            for (UInt32 i = 0; i < 9; ++i)
            {
                if (board[i] == '.')
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>极小极大（X 视角，带 Alpha-Beta 剪枝）。</summary>
        [[nodiscard]] static Int32 Minimax(char* board, char sideToMove, Int32 alpha,
                                           Int32 beta) noexcept
        {
            if (HasLine(board, 'X'))
            {
                return 1;
            }
            if (HasLine(board, 'O'))
            {
                return -1;
            }
            if (IsFull(board))
            {
                return 0;
            }
            if (sideToMove == 'X')
            {
                Int32 best = -1;
                for (UInt32 i = 0; i < 9; ++i)
                {
                    if (board[i] != '.')
                    {
                        continue;
                    }
                    board[i] = 'X';
                    const Int32 value = Minimax(board, 'O', alpha, beta);
                    board[i] = '.';
                    if (value > best)
                    {
                        best = value;
                    }
                    if (value > alpha)
                    {
                        alpha = value;
                    }
                    if (alpha >= beta)
                    {
                        break;
                    }
                }
                return best;
            }
            Int32 best = 1;
            for (UInt32 i = 0; i < 9; ++i)
            {
                if (board[i] != '.')
                {
                    continue;
                }
                board[i] = 'O';
                const Int32 value = Minimax(board, 'X', alpha, beta);
                board[i] = '.';
                if (value < best)
                {
                    best = value;
                }
                if (value < beta)
                {
                    beta = value;
                }
                if (alpha >= beta)
                {
                    break;
                }
            }
            return best;
        }
    };
}  // namespace ASL::Algorithms
