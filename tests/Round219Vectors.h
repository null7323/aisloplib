// 由 tools/round219_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 和 >= K 的最短子数组
    struct SkKCase { int count; int values[12]; int target; int expected; };
    inline constexpr SkKCase SkKCases[] = {
        {
            1, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1, 1
        },
        {
            2, { 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 4, -1
        },
        {
            3, { 2, -1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 3, 3
        },
        {
            5, { 84, -37, 32, 40, 95, 0, 0, 0, 0, 0, 0, 0 }, 167, 3
        },
        {
            5, { -28, 81, -20, 28, -29, 0, 0, 0, 0, 0, 0, 0 }, 89, 3
        },
    };

    // 绝对差 <= limit 的最长子数组
    struct AdCase { int count; int values[12]; int limit; int expected; };
    inline constexpr AdCase AdCases[] = {
        {
            4, { 8, 2, 4, 7, 0, 0, 0, 0, 0, 0, 0, 0 }, 4, 2
        },
        {
            6, { 10, 1, 2, 4, 7, 2, 0, 0, 0, 0, 0, 0 }, 5, 4
        },
        {
            8, { 4, 2, 2, 2, 4, 4, 2, 2, 0, 0, 0, 0 }, 0, 3
        },
        {
            9, { 1, 5, 6, 7, 8, 10, 6, 5, 6, 0, 0, 0 }, 4, 5
        },
    };

    // 最多替换 K 次的最长重复字符子数组
    struct LrKCase { const char* text; int k; int expected; };
    inline constexpr LrKCase LrKCases[] = {
        {
            "ABAB", 2, 4
        },
        {
            "AABABBA", 1, 4
        },
        {
            "AAAA", 0, 4
        },
        {
            "ABCDE", 1, 2
        },
    };

    // 最多翻转 K 个 0 的最长全 1 子数组
    struct FlipOnesCase { int count; int values[24]; int flips; int expected; };
    inline constexpr FlipOnesCase FlipOnesCases[] = {
        {
            11, { 1, 1, 1, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2, 6
        },
        {
            19, { 0, 0, 1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0 }, 3, 10
        },
        {
            2, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0, 1
        },
    };

}  // namespace ASL::Test
