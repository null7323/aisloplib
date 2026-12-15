// 由 tools/round202_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 字母异位词分组数
    struct AnagramNCase { int count; const char* words[10]; int expected; };
    inline constexpr AnagramNCase AnagramNCases[] = {
        {
            6, { "eat", "tea", "tan", "ate", "nat", "bat", "", "", "", "" }, 3
        },
        {
            1, { "a", "", "", "", "", "", "", "", "", "" }, 1
        },
        {
            3, { "ab", "ba", "abc", "", "", "", "", "", "", "" }, 2
        },
        {
            2, { "", "", "", "", "", "", "", "", "", "" }, 1
        },
    };

    // 单词拆分
    struct WbrkCase { const char* text; int dictCount; const char* words[6]; int expected; };
    inline constexpr WbrkCase WbrkCases[] = {
        {
            "leetcode", 2, { "leet", "code", "", "", "", "" }, 1
        },
        {
            "applepenapple", 2, { "apple", "pen", "", "", "", "" }, 1
        },
        {
            "catsandog", 3, { "cats", "dog", "sand", "", "", "" }, 0
        },
        {
            "a", 1, { "a", "", "", "", "", "" }, 1
        },
    };

    // 回文分割方案数
    struct PalPartNCase { const char* text; int expected; };
    inline constexpr PalPartNCase PalPartNCases[] = {
        {
            "aab", 2
        },
        {
            "a", 1
        },
        {
            "aa", 2
        },
        {
            "abc", 1
        },
    };

    // 最长重复子串长度
    struct RepSubNCase { const char* text; int expected; };
    inline constexpr RepSubNCase RepSubNCases[] = {
        {
            "banana", 3
        },
        {
            "aaaa", 3
        },
        {
            "abcde", 0
        },
        {
            "abab", 2
        },
    };

    // 分割回文串最少切分
    struct PalCutNCase { const char* text; int expected; };
    inline constexpr PalCutNCase PalCutNCases[] = {
        {
            "aab", 1
        },
        {
            "a", 0
        },
        {
            "ab", 1
        },
        {
            "aba", 0
        },
    };

}  // namespace ASL::Test
