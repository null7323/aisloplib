#pragma once

// ============================================================================
//  Extension/Algorithms/BacktrackingClassics.h
//  回溯六件套：去重全排列 / 组合总和 / 不同子集 / N 皇后 / 括号生成 / 单词搜索
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  这些是"具体问题求解"（算法题经典），按项目约定物理分组到 Extension，
//  命名空间仍为 ASL::*。核心只保留通用算法设施。
//
//  实现要点
//  * CountDistinctPermutations：排序 + used 标记，同层跳过相同字符去重；
//  * CountCombinationSums：排序后 DFS(start, remaining)，允许重复取当前元素；
//  * CountDistinctSubsets：排序 + 同层去重，每个位置"取/不取"两分支；
//  * CountNQueens：位掩码表示列与两条对角线，avail = full & ~(cols|d1|d2)；
//  * CountValidParentheses：DFS(open, close)，先放左括号保证前缀合法；
//  * WordSearchExists：网格 DFS，进入前改字符为哨兵避免重复访问，回溯时还原。
//
//  边界
//  --------------------------------------------------------------------------
//  空输入按数学定义返回（空排列 1、空子集 1、pairs=0 返回 1、n=0 皇后返回 0）；
//  单词长度超过格子数时直接返回 false。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>回溯类经典问题。</summary>
    class BacktrackingClassics final
    {
    private:
        /// <summary>全排列递归。</summary>
        static void Permute(const std::vector<char>& values, std::vector<UInt8>& used,
                            SizeType depth, SizeType& counter)
        {
            if (depth == values.size())
            {
                ++counter;
                return;
            }
            for (SizeType i = 0; i < values.size(); ++i)
            {
                if (used[i]) { continue; }
                // 同层去重：相同字符只允许第一个未使用的被选中
                if (i > 0 && values[i] == values[i - 1] && !used[i - 1]) { continue; }
                used[i] = 1;
                Permute(values, used, depth + 1, counter);
                used[i] = 0;
            }
        }

        /// <summary>组合总和递归。</summary>
        static void CombinationSum(const std::vector<Int32>& values, SizeType start,
                                   Int64 remaining, Int64& counter)
        {
            if (remaining == 0)
            {
                ++counter;
                return;
            }
            for (SizeType i = start; i < values.size(); ++i)
            {
                if (values[i] > remaining) { break; }   // 已排序，后面只会更大
                CombinationSum(values, i, remaining - values[i], counter);
            }
        }

        /// <summary>子集递归。</summary>
        static void Subsets(const std::vector<Int32>& values, SizeType index, Int64& counter)
        {
            if (index == values.size())
            {
                ++counter;
                return;
            }
            // 选当前值
            Subsets(values, index + 1, counter);
            // 不选当前值；若与后一个相同则跳过，避免重复子集
            SizeType next = index + 1;
            while (next < values.size() && values[next] == values[index]) { ++next; }
            Subsets(values, next, counter);
        }

        /// <summary>N 皇后递归（位掩码）。</summary>
        static void Queens(SizeType full, SizeType columns, SizeType diagonal1,
                           SizeType diagonal2, SizeType& counter)
        {
            if (columns == full)
            {
                ++counter;
                return;
            }
            // 还可放置的列：full 中不在列/两条对角线上的位
            SizeType available = full & ~(columns | diagonal1 | diagonal2);
            while (available != 0)
            {
                const SizeType bit = available & (~available + 1);   // 最低位
                available ^= bit;
                Queens(full, columns | bit, (diagonal1 | bit) << 1, (diagonal2 | bit) >> 1,
                       counter);
            }
        }

        /// <summary>括号生成递归。</summary>
        static void Parentheses(SizeType pairs, SizeType open, SizeType close, Int64& counter)
        {
            if (open == pairs && close == pairs)
            {
                ++counter;
                return;
            }
            if (open < pairs) { Parentheses(pairs, open + 1, close, counter); }
            if (close < open) { Parentheses(pairs, open, close + 1, counter); }
        }

        /// <summary>单词搜索递归。</summary>
        static bool SearchWord(std::vector<char>& cells, SizeType rows, SizeType columns,
                               SizeType row, SizeType column, StringView word, SizeType depth)
        {
            if (depth == word.Length()) { return true; }
            if (row >= rows || column >= columns) { return false; }
            const SizeType index = row * columns + column;
            if (cells[index] != word[depth]) { return false; }
            const char saved = cells[index];
            cells[index] = '\x01';   // 占位，阻止同一次搜索重复进入
            // 当前字符已消费完整个词 → 直接成功。
            // 少了这一句，单字符词在无邻居的格子上永远走不到基线（1x1 网格必错）。
            if (depth + 1 == word.Length())
            {
                cells[index] = saved;
                return true;
            }
            const Int32 deltas[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            bool found = false;
            for (const auto& delta : deltas)
            {
                const Int64 nextRow = static_cast<Int64>(row) + delta[0];
                const Int64 nextColumn = static_cast<Int64>(column) + delta[1];
                if (nextRow < 0 || nextColumn < 0
                    || nextRow >= static_cast<Int64>(rows)
                    || nextColumn >= static_cast<Int64>(columns))
                {
                    continue;
                }
                if (SearchWord(cells, rows, columns, static_cast<SizeType>(nextRow),
                               static_cast<SizeType>(nextColumn), word, depth + 1))
                {
                    found = true;
                    break;
                }
            }
            cells[index] = saved;   // 回溯还原
            return found;
        }

    public:
        /// <summary>静态工具类：禁止构造。</summary>
        BacktrackingClassics() = delete;

        /// <summary>去重全排列个数。</summary>
        [[nodiscard]] static SizeType CountDistinctPermutations(StringView text)
        {
            std::vector<char> values(text.Length());
            for (SizeType i = 0; i < text.Length(); ++i) { values[i] = text[i]; }
            std::sort(values.begin(), values.end());
            std::vector<UInt8> used(values.size(), 0);
            SizeType counter = 0;
            Permute(values, used, 0, counter);
            return counter;
        }

        /// <summary>和为 target 的组合个数（元素可重复使用）。</summary>
        [[nodiscard]] static Int64 CountCombinationSums(const Int32* values, SizeType count,
                                                        Int32 target)
        {
            if (values == nullptr || count == 0 || target < 0) { return 0; }
            std::vector<Int32> sorted(values, values + count);
            std::sort(sorted.begin(), sorted.end());
            Int64 counter = 0;
            CombinationSum(sorted, 0, target, counter);
            return counter;
        }

        /// <summary>不同子集个数（含空集）。</summary>
        [[nodiscard]] static Int64 CountDistinctSubsets(const Int32* values, SizeType count)
        {
            if (values == nullptr || count == 0) { return 1; }
            std::vector<Int32> sorted(values, values + count);
            std::sort(sorted.begin(), sorted.end());
            Int64 counter = 0;
            Subsets(sorted, 0, counter);
            return counter;
        }

        /// <summary>N 皇后方案数。</summary>
        [[nodiscard]] static SizeType CountNQueens(SizeType n)
        {
            if (n == 0 || n > 20) { return 0; }   // 超过 20 位掩码放不下
            const SizeType full = (static_cast<SizeType>(1) << n) - 1;
            SizeType counter = 0;
            Queens(full, 0, 0, 0, counter);
            return counter;
        }

        /// <summary>n 对括号的合法序列个数（Catalan 数）。</summary>
        [[nodiscard]] static Int64 CountValidParentheses(SizeType pairs)
        {
            Int64 counter = 0;
            Parentheses(pairs, 0, 0, counter);
            return counter;
        }

        /// <summary>网格中是否存在一条路径拼出 word。</summary>
        /// <param name="cells">行主序字符网格。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <param name="word">目标词。</param>
        [[nodiscard]] static bool WordSearchExists(const char* cells, SizeType rows,
                                                   SizeType columns, StringView word)
        {
            if (cells == nullptr || rows == 0 || columns == 0 || word.Length() == 0)
            {
                return false;
            }
            if (word.Length() > rows * columns) { return false; }
            std::vector<char> grid(cells, cells + rows * columns);
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    if (SearchWord(grid, rows, columns, row, column, word, 0)) { return true; }
                }
            }
            return false;
        }
    };
}  // namespace ASL::Algorithms
