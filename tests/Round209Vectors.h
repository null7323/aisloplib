// 由 tools/round209_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // KMP 匹配
    struct KmpVCase { const char* text; const char* pattern; int expected; };
    inline constexpr KmpVCase KmpVCases[] = {
        {
            "ababcabcabababd", "ababd", 10
        },
        {
            "aaaa", "aaa", 0
        },
        {
            "abc", "d", -1
        },
        {
            "hello", "llo", 2
        },
    };

    // Rabin-Karp 匹配
    struct RkVCase { const char* text; const char* pattern; int expected; };
    inline constexpr RkVCase RkVCases[] = {
        {
            "abcdef", "cd", 2
        },
        {
            "aaaa", "aa", 0
        },
        {
            "abc", "abcd", -1
        },
        {
            "mississippi", "issi", 1
        },
    };

    // Z 函数
    struct ZfVCase { const char* text; int z[10]; };
    inline constexpr ZfVCase ZfVCases[] = {
        {
            "aabcaab", { 0, 1, 0, 0, 3, 1, 0, 0, 0, 0 }
        },
        {
            "aaaaa", { 0, 4, 3, 2, 1, 0, 0, 0, 0, 0 }
        },
        {
            "abcabc", { 0, 0, 0, 3, 0, 0, 0, 0, 0, 0 }
        },
    };

    // Manacher 最长回文长度
    struct ManchVCase { const char* text; int expected; };
    inline constexpr ManchVCase ManchVCases[] = {
        {
            "babad", 3
        },
        {
            "cbbd", 2
        },
        {
            "aaaa", 4
        },
        {
            "forgeeksskeegfor", 10
        },
    };

}  // namespace ASL::Test
