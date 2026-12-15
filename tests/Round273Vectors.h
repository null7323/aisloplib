// 由 tools/round273_oracle.py 生成，请勿手改。
// 真值：暴力枚举 / 递归 DP（Python 独立实现）。
// 重新生成：python tools/round273_oracle.py
#pragma once

namespace ASL::Test
{
    struct Round273PartitionCase final
    {
        const char* Name;
        const char* Text;
        long long Expected;
    };

    struct Round273ReplacementCase final
    {
        const char* Name;
        const char* Text;
        unsigned int K;
        long long Expected;
    };

    struct Round273WindowCase final
    {
        const char* Name;
        const char* Source;
        const char* Pattern;
        long long Expected;
    };

    struct Round273ParenCase final
    {
        const char* Name;
        const char* Text;
        long long Expected;
    };

    inline constexpr Round273PartitionCase Round273PartitionCases[] = {
        { "classic", "ababcbacadefegdehijhklij", 3 },
        { "single", "a", 1 },
        { "all-same", "aaaa", 1 },
        { "distinct", "abcd", 4 },
        { "interleaved", "abcabc", 1 },
        { "empty", "", 0 },
        { "random", "acccdbadcaddcb", 1 },
    };

    inline constexpr Round273ReplacementCase Round273ReplacementCases[] = {
        { "classic", "ABAB", 2u, 4 },
        { "all-same", "AABABBA", 1u, 4 },
        { "no-replace", "ABCDE", 0u, 1 },
        { "full", "AAAA", 0u, 4 },
        { "k-large", "ABCD", 4u, 4 },
        { "empty", "", 3u, 0 },
        { "random", "DCDBBBACBDCA", 3u, 7 },
    };

    inline constexpr Round273WindowCase Round273WindowCases[] = {
        { "classic", "abcdebdde", "bde", 4 },
        { "single", "abc", "b", 1 },
        { "missing", "abc", "d", 0 },
        { "repeat", "aaaaab", "aab", 3 },
        { "pattern-empty", "abc", "", 0 },
        { "source-short", "ab", "abc", 0 },
        { "exact", "abc", "abc", 3 },
        { "random", "accaacbcccca", "bcc", 3 },
    };

    inline constexpr Round273ParenCase Round273ParenCases[] = {
        { "classic", "(*))", 1 },
        { "simple-valid", "(())", 1 },
        { "simple-invalid", "(()", 0 },
        { "wildcard", "*)", 1 },
        { "empty", "", 1 },
        { "only-star", "***", 1 },
        { "invalid-close", ")(", 0 },
        { "mixed", "(*)))", 0 },
        { "random", "***(()(*(", 0 },
    };
}  // namespace ASL::Test
