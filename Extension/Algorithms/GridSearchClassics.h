#pragma once

// ============================================================================
//  Extension/Algorithms/GridSearchClassics.h
//  网格搜索三件套：单词接龙（BFS）/ 岛屿数量（DFS 洪泛）/ 被围绕区域（边界洪泛）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  BFS/DFS 在隐式图（单词一位变化）与显式网格（二维矩阵）上的两类应用。
//  单词接龙考验"状态生成"，岛屿与区域填充考验"边界条件与原地标记"。
//  本文件集中实现，可用 Python 独立 BFS/DFS 对拍。
//
//  实现要点
//  * WordLadderLength：26 字母逐位替换 + 集合去重 BFS；
//  * CountIslands：四方向洪泛计数；
//  * SolveSurroundedRegions：从边界 O 出发标记安全区，其余 O 视为被围绕。
//
//  边界
//  --------------------------------------------------------------------------
//  网格用行主序扁平数组；区域问题的输入 1=O、0=X。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>网格与隐式图搜索。</summary>
    class GridSearchClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        GridSearchClassics() = delete;

        /// <summary>单词接龙最短步数。</summary>
        /// <param name="beginWord">起点。</param>
        /// <param name="endWord">终点。</param>
        /// <param name="words">词典数组。</param>
        /// <param name="wordCount">词典大小。</param>
        /// <returns>步数；不可达返回 -1。</returns>
        [[nodiscard]] static Int32 WordLadderLength(StringView beginWord, StringView endWord,
                                                    const char* const* words, SizeType wordCount)
        {
            std::vector<String> dictionary;
            for (SizeType i = 0; i < wordCount; ++i)
            {
                if (words[i] != nullptr) { dictionary.push_back(String(words[i])); }
            }
            String target(endWord);
            bool targetPresent = false;
            for (const String& word : dictionary)
            {
                if (word == StringView(target)) { targetPresent = true; break; }
            }
            if (!targetPresent) { return -1; }
            std::vector<String> frontier;
            frontier.push_back(String(beginWord));
            std::vector<String> visited;
            visited.push_back(String(beginWord));
            Int32 steps = 0;
            while (!frontier.empty())
            {
                ++steps;
                std::vector<String> nextFrontier;
                for (const String& current : frontier)
                {
                    for (SizeType position = 0; position < current.Length(); ++position)
                    {
                        String candidate(current);
                        for (char letter = 'a'; letter <= 'z'; ++letter)
                        {
                            candidate[position] = letter;
                            if (candidate == StringView(target)) { return steps; }
                            bool inDictionary = false;
                            for (const String& word : dictionary)
                            {
                                if (word == StringView(candidate)) { inDictionary = true; break; }
                            }
                            if (!inDictionary) { continue; }
                            bool seen = false;
                            for (const String& word : visited)
                            {
                                if (word == StringView(candidate)) { seen = true; break; }
                            }
                            if (!seen)
                            {
                                visited.push_back(candidate);
                                nextFrontier.push_back(candidate);
                            }
                        }
                    }
                }
                frontier = std::move(nextFrontier);
            }
            return -1;
        }

        /// <summary>岛屿数量。</summary>
        /// <param name="grid">行主序 0/1 网格。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <returns>岛屿数。</returns>
        [[nodiscard]] static SizeType CountIslands(const Int32* grid, SizeType rows,
                                                   SizeType columns) noexcept
        {
            if (grid == nullptr || rows == 0 || columns == 0) { return 0; }
            std::vector<UInt8> visited(rows * columns, 0);
            SizeType count = 0;
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    const SizeType index = row * columns + column;
                    if (grid[index] == 0 || visited[index]) { continue; }
                    ++count;
                    std::vector<SizeType> stack;
                    stack.push_back(index);
                    visited[index] = 1;
                    while (!stack.empty())
                    {
                        const SizeType current = stack.back();
                        stack.pop_back();
                        const SizeType currentRow = current / columns;
                        const SizeType currentColumn = current % columns;
                        if (currentRow > 0) { Flood(current - columns, grid, rows, columns, visited, stack); }
                        if (currentRow + 1 < rows) { Flood(current + columns, grid, rows, columns, visited, stack); }
                        if (currentColumn > 0) { Flood(current - 1, grid, rows, columns, visited, stack); }
                        if (currentColumn + 1 < columns) { Flood(current + 1, grid, rows, columns, visited, stack); }
                    }
                }
            }
            return count;
        }

        /// <summary>统计被围绕（不与边界相连）的 O 数量。</summary>
        /// <param name="grid">行主序，1=O、0=X。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <returns>被围绕的 O 数。</returns>
        [[nodiscard]] static SizeType CountSurroundedRegions(const Int32* grid, SizeType rows,
                                                             SizeType columns) noexcept
        {
            if (grid == nullptr || rows == 0 || columns == 0) { return 0; }
            std::vector<UInt8> safe(rows * columns, 0);
            std::vector<SizeType> stack;
            auto pushBoundary = [&](SizeType row, SizeType column)
            {
                const SizeType index = row * columns + column;
                if (grid[index] == 1 && !safe[index])
                {
                    safe[index] = 1;
                    stack.push_back(index);
                }
            };
            for (SizeType row = 0; row < rows; ++row)
            {
                pushBoundary(row, 0);
                pushBoundary(row, columns - 1);
            }
            for (SizeType column = 0; column < columns; ++column)
            {
                pushBoundary(0, column);
                pushBoundary(rows - 1, column);
            }
            while (!stack.empty())
            {
                const SizeType current = stack.back();
                stack.pop_back();
                const SizeType currentRow = current / columns;
                const SizeType currentColumn = current % columns;
                if (currentRow > 0) { Flood(current - columns, grid, rows, columns, safe, stack); }
                if (currentRow + 1 < rows) { Flood(current + columns, grid, rows, columns, safe, stack); }
                if (currentColumn > 0) { Flood(current - 1, grid, rows, columns, safe, stack); }
                if (currentColumn + 1 < columns) { Flood(current + 1, grid, rows, columns, safe, stack); }
            }
            SizeType enclosed = 0;
            for (SizeType i = 0; i < rows * columns; ++i)
            {
                if (grid[i] == 1 && !safe[i]) { ++enclosed; }
            }
            return enclosed;
        }

    private:
        /// <summary>四方向洪泛一步。</summary>
        static void Flood(SizeType next, const Int32* grid, SizeType rows, SizeType columns,
                          std::vector<UInt8>& visited, std::vector<SizeType>& stack) noexcept
        {
            if (grid[next] == 1 && !visited[next])
            {
                visited[next] = 1;
                stack.push_back(next);
            }
            (void)rows;
            (void)columns;
        }
    };
}  // namespace ASL::Algorithms
