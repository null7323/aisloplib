#pragma once

// ============================================================================
//  Extension/Algorithms/MatrixDpClassics.h
//  矩阵 DP 四件套：最大正方形 / 最大加号 / 最长有效括号 / 计数二进制子串
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  二维 DP 与一维栈在"网格形状"与"括号配对"上的经典应用。最大正方形用
//  dp[i][j] = min(上,左,左上)+1；最大加号用四个方向的连续 1 长度；有效括号
//  用哨兵栈；二进制子串用游程分组。这些在图像分析和文本校验中都很实用。
//
//  实现要点
//  * MaximalSquare：滚动数组 DP；
//  * LargestPlusSign：四趟扫描求每格四方向连续 1，取最小值减一；
//  * LongestValidParentheses：栈底哨兵 -1，弹出后以栈顶为左边界；
//  * CountBinarySubstrings：按连续相同字符分组，累加相邻组较小值。
//
//  边界
//  --------------------------------------------------------------------------
//  网格用行主序扁平数组；括号串只含 '(' 与 ')'。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>矩阵 DP 与相关一维 DP。</summary>
    class MatrixDpClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        MatrixDpClassics() = delete;

        /// <summary>最大正方形边长。</summary>
        [[nodiscard]] static SizeType MaximalSquare(const Int32* cells, SizeType rows,
                                                    SizeType columns) noexcept
        {
            if (cells == nullptr || rows == 0 || columns == 0) { return 0; }
            std::vector<SizeType> dp(columns + 1, 0);
            SizeType best = 0;
            for (SizeType row = 0; row < rows; ++row)
            {
                SizeType previous = 0;
                for (SizeType column = 0; column < columns; ++column)
                {
                    const SizeType temporary = dp[column + 1];
                    if (cells[row * columns + column] != 0)
                    {
                        SizeType minimum = dp[column];
                        if (dp[column + 1] < minimum) { minimum = dp[column + 1]; }
                        if (previous < minimum) { minimum = previous; }
                        dp[column + 1] = minimum + 1;
                        if (dp[column + 1] > best) { best = dp[column + 1]; }
                    }
                    else
                    {
                        dp[column + 1] = 0;
                    }
                    previous = temporary;
                }
            }
            return best;
        }

        /// <summary>最大加号臂长（中心到四方向最近 0 的距离最小值 - 1）。</summary>
        [[nodiscard]] static SizeType LargestPlusSign(const Int32* cells, SizeType rows,
                                                      SizeType columns) noexcept
        {
            if (cells == nullptr || rows == 0 || columns == 0) { return 0; }
            std::vector<SizeType> left(rows * columns, 0);
            std::vector<SizeType> right(rows * columns, 0);
            std::vector<SizeType> up(rows * columns, 0);
            std::vector<SizeType> down(rows * columns, 0);
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    const SizeType index = row * columns + column;
                    if (cells[index] == 0) { continue; }
                    left[index] = (column == 0) ? 1 : left[index - 1] + 1;
                    up[index] = (row == 0) ? 1 : up[index - columns] + 1;
                }
            }
            for (SizeType row = rows; row-- > 0; )
            {
                for (SizeType column = columns; column-- > 0; )
                {
                    const SizeType index = row * columns + column;
                    if (cells[index] == 0) { continue; }
                    right[index] = (column + 1 == columns) ? 1 : right[index + 1] + 1;
                    down[index] = (row + 1 == rows) ? 1 : down[index + columns] + 1;
                }
            }
            SizeType best = 0;
            for (SizeType index = 0; index < rows * columns; ++index)
            {
                if (cells[index] == 0) { continue; }
                SizeType arm = left[index];
                if (right[index] < arm) { arm = right[index]; }
                if (up[index] < arm) { arm = up[index]; }
                if (down[index] < arm) { arm = down[index]; }
                if (arm > 0 && arm - 1 > best) { best = arm - 1; }
            }
            return best;
        }

        /// <summary>最长有效括号子串长度。</summary>
        [[nodiscard]] static SizeType LongestValidParentheses(StringView text) noexcept
        {
            std::vector<Int64> stack;
            stack.push_back(-1);   // 哨兵：作为最后一个未匹配的右括号位置
            SizeType best = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == '(')
                {
                    stack.push_back(static_cast<Int64>(i));
                }
                else
                {
                    stack.pop_back();
                    if (stack.empty())
                    {
                        stack.push_back(static_cast<Int64>(i));
                    }
                    else
                    {
                        const SizeType length = static_cast<SizeType>(
                            static_cast<Int64>(i) - stack.back());
                        if (length > best) { best = length; }
                    }
                }
            }
            return best;
        }

        /// <summary>计数特殊二进制子串（0/1 数量相等且各自连续）。</summary>
        [[nodiscard]] static Int64 CountBinarySubstrings(StringView text) noexcept
        {
            if (text.Length() == 0) { return 0; }
            std::vector<SizeType> groups;
            SizeType count = 1;
            for (SizeType i = 1; i < text.Length(); ++i)
            {
                if (text[i] == text[i - 1])
                {
                    ++count;
                }
                else
                {
                    groups.push_back(count);
                    count = 1;
                }
            }
            groups.push_back(count);
            Int64 total = 0;
            for (SizeType i = 0; i + 1 < groups.size(); ++i)
            {
                total += (groups[i] < groups[i + 1]) ? groups[i] : groups[i + 1];
            }
            return total;
        }
    };
}  // namespace ASL::Algorithms
