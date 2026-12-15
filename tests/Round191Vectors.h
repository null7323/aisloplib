// 由 tools/round191_oracle.py 生成，请勿手改。
// 真值：子数组极值用暴力枚举（含并列规则）；作业调度用子集枚举 +
//       截止期可行性判定；跳跃最少次数用 BFS；路径数用 O(n²) 累加；
//       最小代价用朴素 O(n·maxStep) 动态规划。
// 重新生成：python tools/round191_oracle.py
#pragma once

namespace ASL::Test
{
    struct Round191SubarrayCase final
    {
        const char* Name;
        unsigned int Count;
        long long Data[32];
        long long MaxSum;
        unsigned int MaxBegin;
        unsigned int MaxEnd;
        long long MinSum;
        unsigned int MinBegin;
        unsigned int MinEnd;
        long long AllowEmpty;
        long long Circular;
        long long OneDeletion;
    };

    struct Round191JobCase final
    {
        const char* Name;
        unsigned int Count;
        unsigned long long Deadline[16];
        long long Profit[16];
        long long MaxProfit;
        unsigned int LateCount;
        int Feasible;
    };

    struct Round191JumpCase final
    {
        const char* Name;
        unsigned int Count;
        unsigned int Steps[96];
        unsigned long long MinJumps;
        int Reachable;
        unsigned long long PathWays;
        int PathOverflow;
    };

    struct Round191FrogCase final
    {
        const char* Name;
        unsigned int Count;
        unsigned int MaxStep;
        long long Costs[32];
        long long MinCost;
    };

    inline constexpr Round191SubarrayCase Round191SubarrayCases[] = {
        { "classic", 9u, { -2, 1, -3, 4, -1, 2, 1, -5, 4 }, 6, 3u, 7u, -5, 7u, 8u, 6, 6, 10 },
        { "all-negative", 3u, { -3, -1, -2 }, -1, 1u, 2u, -6, 0u, 3u, 0, -1, -1 },
        { "all-zero", 3u, { 0, 0, 0 }, 0, 0u, 1u, 0, 0u, 1u, 0, 0, 0 },
        { "single", 1u, { 7 }, 7, 0u, 1u, 7, 0u, 1u, 7, 7, 7 },
        { "tie", 3u, { 1, -1, 1 }, 1, 0u, 1u, -1, 1u, 2u, 1, 2, 2 },
        { "wrap", 3u, { 5, -3, 5 }, 7, 0u, 3u, -3, 1u, 2u, 7, 10, 10 },
        { "positive", 4u, { 1, 2, 3, 4 }, 10, 0u, 4u, 1, 0u, 1u, 10, 10, 10 },
        { "zero-tie", 4u, { -1, 0, 0, -1 }, 0, 1u, 2u, -2, 0u, 4u, 0, 0, 0 },
        { "two", 2u, { -1, 2 }, 2, 1u, 2u, -1, 0u, 1u, 2, 2, 2 },
        { "alternating", 5u, { 2, -1, 2, -1, 2 }, 4, 0u, 5u, -1, 1u, 2u, 4, 5, 5 },
        { "one-deletion", 4u, { 1, -2, 0, 3 }, 3, 2u, 4u, -2, 1u, 2u, 3, 4, 4 },
        { "neg-big", 4u, { -7, -4, -9, -2 }, -2, 3u, 4u, -22, 0u, 4u, 0, -2, -2 },
    };

    inline constexpr Round191JobCase Round191JobCases[] = {
        { "classic", 5u, { 2ull, 1ull, 2ull, 1ull, 3ull }, { 100, 19, 27, 25, 15 }, 142, 2u, 0 },
        { "all-fit", 3u, { 1ull, 2ull, 3ull }, { 5, 6, 7 }, 18, 0u, 1 },
        { "deadline-zero", 2u, { 0ull, 2ull }, { 10, 5 }, 5, 1u, 0 },
        { "negative", 3u, { 2ull, 2ull, 2ull }, { -5, 3, 4 }, 7, 1u, 0 },
        { "tie-profit", 3u, { 1ull, 2ull, 2ull }, { 5, 5, 5 }, 10, 1u, 0 },
        { "huge-deadline", 2u, { 1000000000000000000ull, 1ull }, { 5, 7 }, 12, 0u, 1 },
        { "zero-profit", 1u, { 1ull }, { 0 }, 0, 0u, 1 },
        { "many", 6u, { 4ull, 2ull, 4ull, 1ull, 3ull, 4ull }, { 70, 60, 50, 40, 30, 20 }, 220, 2u, 0 },
        { "same-deadline", 3u, { 3ull, 3ull, 3ull }, { 10, 20, 30 }, 60, 0u, 1 },
        { "negative-all", 2u, { 2ull, 2ull }, { -1, -2 }, 0, 0u, 1 },
        { "one-late", 3u, { 1ull, 1ull, 2ull }, { 10, 20, 30 }, 50, 1u, 0 },
        { "zero-and-positive", 3u, { 0ull, 1ull, 2ull }, { 50, 5, 6 }, 11, 1u, 0 },
    };

    inline constexpr Round191JumpCase Round191JumpCases[] = {
        { "book", 5u, { 2, 3, 1, 1, 4 }, 2ull, 1, 4ull, 0 },
        { "blocked", 5u, { 3, 2, 1, 0, 4 }, 18446744073709551615ull, 0, 0ull, 0 },
        { "single-zero", 1u, { 0 }, 0ull, 1, 1ull, 0 },
        { "two-blocked", 2u, { 0, 1 }, 18446744073709551615ull, 0, 0ull, 0 },
        { "ones", 4u, { 1, 1, 1, 1 }, 3ull, 1, 1ull, 0 },
        { "two-first", 3u, { 2, 0, 0 }, 1ull, 1, 1ull, 0 },
        { "big-first", 4u, { 5, 0, 0, 0 }, 1ull, 1, 1ull, 0 },
        { "trap", 3u, { 1, 0, 1 }, 18446744073709551615ull, 0, 0ull, 0 },
        { "zeros-long", 3u, { 0, 0, 0 }, 18446744073709551615ull, 0, 0ull, 0 },
        { "last-step", 3u, { 1, 2, 0 }, 2ull, 1, 1ull, 0 },
        { "path-small", 3u, { 2, 2, 2 }, 1ull, 1, 2ull, 0 },
        { "path-composition", 3u, { 1, 2, 3 }, 2ull, 1, 1ull, 0 },
        { "path-ones", 3u, { 1, 1, 1 }, 2ull, 1, 1ull, 0 },
        { "path-big", 4u, { 3, 3, 3, 3 }, 1ull, 1, 4ull, 0 },

        { "path-overflow", 96u, { 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95, 95 }, 1ull, 1, 0ull, 1 },
    };

    inline constexpr Round191FrogCase Round191FrogCases[] = {
        { "small", 5u, 2u, { 0, 1, 2, 3, 4 }, 6 },
        { "step-one", 3u, 1u, { 10, 15, 20 }, 45 },
        { "step-two", 3u, 2u, { 10, 15, 20 }, 30 },
        { "negative", 4u, 2u, { -5, 10, -3, 5 }, -3 },
        { "full-jump", 3u, 2u, { 10, 15, 20 }, 30 },
        { "single", 1u, 0u, { 42 }, 42 },
        { "no-step", 3u, 0u, { 3, 4, 5 }, 9223372036854775807 },
        { "big-step", 5u, 3u, { 9, -2, 4, -7, 6 }, 6 },
    };
}
