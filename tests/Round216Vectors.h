// 由 tools/round216_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 去重全排列个数
    struct PermuteCase { const char* text; int expected; };
    inline constexpr PermuteCase PermuteCases[] = {
        {
            "aab", 3
        },
        {
            "abc", 6
        },
        {
            "aaa", 1
        },
        {
            "abcd", 24
        },
    };

    // 组合总和个数（可重复取）
    struct CombSumCase { int count; int values[8]; int target; int expected; };
    inline constexpr CombSumCase CombSumCases[] = {
        {
            4, { 2, 3, 6, 7, 0, 0, 0, 0 }, 7, 2
        },
        {
            3, { 2, 3, 5, 0, 0, 0, 0, 0 }, 8, 3
        },
        {
            1, { 2, 0, 0, 0, 0, 0, 0, 0 }, 1, 0
        },
        {
            1, { 1, 0, 0, 0, 0, 0, 0, 0 }, 2, 1
        },
    };

    // 不同子集个数
    struct SubsetCase { int count; int values[10]; int expected; };
    inline constexpr SubsetCase SubsetCases[] = {
        {
            3, { 1, 2, 2, 0, 0, 0, 0, 0, 0, 0 }, 6
        },
        {
            3, { 1, 2, 3, 0, 0, 0, 0, 0, 0, 0 }, 8
        },
        {
            1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2
        },
        {
            3, { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 }, 4
        },
    };

    // N 皇后方案数
    struct QueenCase { int n; int expected; };
    inline constexpr QueenCase QueenCases[] = {
        {
            1, 1
        },
        {
            4, 2
        },
        {
            5, 10
        },
        {
            6, 4
        },
        {
            8, 92
        },
    };

    // 合法括号序列个数
    struct ParenGenCase { int pairs; int expected; };
    inline constexpr ParenGenCase ParenGenCases[] = {
        {
            0, 1
        },
        {
            1, 1
        },
        {
            2, 2
        },
        {
            3, 5
        },
        {
            4, 14
        },
    };

    // 网格单词搜索
    struct WordSearchCase { int rows; int cols; char cells[20]; const char* word; int expected; };
    inline constexpr WordSearchCase WordSearchCases[] = {
        {
            3, 4, { 'A', 'B', 'C', 'E', 'S', 'F', 'C', 'S', 'A', 'D', 'E', 'E', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z' }, "ABCCED", 1
        },
        {
            3, 4, { 'A', 'B', 'C', 'E', 'S', 'F', 'C', 'S', 'A', 'D', 'E', 'E', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z' }, "SEE", 1
        },
        {
            3, 4, { 'A', 'B', 'C', 'E', 'S', 'F', 'C', 'S', 'A', 'D', 'E', 'E', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z' }, "ABCB", 0
        },
        {
            1, 1, { 'A', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z' }, "A", 1
        },
    };

}  // namespace ASL::Test
