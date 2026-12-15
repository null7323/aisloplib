// 由 tools/round194_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 有效括号
    struct VpNCase { const char* text; int valid; };
    inline constexpr VpNCase VpNCases[] = {
        {
            "()", 1
        },
        {
            "()[]{}", 1
        },
        {
            "(]", 0
        },
        {
            "([)]", 0
        },
        {
            "{[]}", 1
        },
        {
            "", 1
        },
        {
            "(((", 0
        },
        {
            "())", 0
        },
    };

    // 最长回文子串长度
    struct LpNCase { const char* text; int length; };
    inline constexpr LpNCase LpNCases[] = {
        {
            "babad", 3
        },
        {
            "cbbd", 2
        },
        {
            "a", 1
        },
        {
            "ac", 1
        },
        {
            "forgeeksskeegfor", 10
        },
        {
            "aaaa", 4
        },
    };

    // 无重复最长子串
    struct LsNCase { const char* text; int length; };
    inline constexpr LsNCase LsNCases[] = {
        {
            "abcabcbb", 3
        },
        {
            "bbbbb", 1
        },
        {
            "pwwkew", 3
        },
        {
            "", 0
        },
        {
            "dvdf", 3
        },
        {
            "abba", 2
        },
    };

    // 最小覆盖子串
    struct MwNCase { const char* text; const char* pattern; int length; };
    inline constexpr MwNCase MwNCases[] = {
        {
            "ADOBECODEBANC", "ABC", 4
        },
        {
            "a", "a", 1
        },
        {
            "a", "aa", -1
        },
        {
            "abc", "b", 1
        },
        {
            "", "a", -1
        },
    };

    // 柱状图最大矩形
    struct HrNCase { int count; int heights[10]; int expected; };
    inline constexpr HrNCase HrNCases[] = {
        {
            6, { 2, 1, 5, 6, 2, 3, 0, 0, 0, 0 }, 10
        },
        {
            1, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
        {
            2, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
        {
            6, { 4, 2, 0, 3, 2, 5, 0, 0, 0, 0 }, 6
        },
    };

    // 二进制矩阵最大矩形
    struct MrNCase { int rows; int cols; int matrix[20]; int expected; };
    inline constexpr MrNCase MrNCases[] = {
        {
            4, 5, { 1, 0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1 }, 10
        },
        {
            1, 1, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
        {
            1, 4, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
        {
            3, 4, { 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 9
        },
    };

    // 最长连续序列
    struct LcNCase { int count; int values[12]; int expected; };
    inline constexpr LcNCase LcNCases[] = {
        {
            6, { 100, 4, 200, 1, 3, 2, 0, 0, 0, 0, 0, 0 }, 4
        },
        {
            10, { 0, 3, 7, 2, 5, 8, 4, 6, 0, 1, 0, 0 }, 9
        },
        {
            11, { 9, 1, 4, 7, 3, -1, 0, 5, 8, -1, 6, 0 }, 7
        },
        {
            3, { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
    };

}  // namespace ASL::Test
