// 由 tools/round210_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 最长无重复子串
    struct UqVCase { const char* text; int expected; };
    inline constexpr UqVCase UqVCases[] = {
        {
            "abcabcbb", 3
        },
        {
            "pwwkew", 3
        },
        {
            "dvdf", 3
        },
        {
            "abcdef", 6
        },
        {
            "aa", 1
        },
    };

    // 最小覆盖子串
    struct WinCovVCase { const char* text; const char* pattern; int expected; };
    inline constexpr WinCovVCase WinCovVCases[] = {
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
    };

    // 字母异位词索引
    struct AnagVCase { const char* text; const char* pattern; int indices[6]; int count; };
    inline constexpr AnagVCase AnagVCases[] = {
        {
            "cbaebabacd", "abc", { 0, 6, 0, 0, 0, 0 }, 2
        },
        {
            "abab", "ab", { 0, 1, 2, 0, 0, 0 }, 3
        },
        {
            "aaaa", "aa", { 0, 1, 2, 0, 0, 0 }, 3
        },
    };

    // K 个不同字符最长子串
    struct KdVCase { const char* text; int k; int expected; };
    inline constexpr KdVCase KdVCases[] = {
        {
            "eceba", 2, 3
        },
        {
            "aa", 1, 2
        },
        {
            "abc", 3, 3
        },
        {
            "abaccca", 2, 5
        },
    };

    // 水果篮
    struct FruitVCase { int count; int fruits[12]; int expected; };
    inline constexpr FruitVCase FruitVCases[] = {
        {
            6, { 1, 2, 1, 3, 2, 2, 0, 0, 0, 0, 0, 0 }, 3
        },
        {
            4, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 4
        },
        {
            5, { 1, 2, 3, 2, 2, 0, 0, 0, 0, 0, 0, 0 }, 4
        },
        {
            5, { 3, 3, 1, 2, 1, 0, 0, 0, 0, 0, 0, 0 }, 3
        },
    };

}  // namespace ASL::Test
