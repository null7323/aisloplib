// 由 tools/round188_oracle.py 生成，请勿手改。
// 真值：8 数码用 BFS；装箱用独立模拟 + 回溯最优；排列用 permutations
//       枚举下标与阶乘进制贪心。
// 重新生成：python tools/round188_oracle.py
#pragma once

namespace ASL::Test
{
    struct Round188SlidingCase final
    {
        const char* Name;
        unsigned char Start[9];
        unsigned char Goal[9];
        int Status;
        unsigned int Length;
    };

    struct Round188BinCase final
    {
        const char* Name;
        unsigned int Count;
        unsigned int Items[13];
        unsigned int Capacity;
        unsigned int Ffd;
        unsigned int Bfd;
        unsigned int LowerBound;
        unsigned int Optimal;
    };

    struct Round188RankCase final
    {
        const char* Name;
        unsigned int Count;
        unsigned int Permutation[20];
        unsigned long long Rank;
    };

    struct Round188UnrankCase final
    {
        const char* Name;
        unsigned int Count;
        unsigned long long Rank;
        unsigned int Permutation[20];
    };

    inline constexpr Round188SlidingCase Round188SlidingCases[] = {
        // solved
        { "solved", { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 0u },
        // one-move
        { "one-move", { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 0u, 8u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 1u },
        // two-move
        { "two-move", { 1u, 2u, 3u, 4u, 5u, 6u, 0u, 7u, 8u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 2u },
        // random-00
        { "random-00", { 7u, 1u, 5u, 6u, 8u, 2u, 4u, 0u, 3u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 19u },
        // random-01
        { "random-01", { 4u, 7u, 6u, 0u, 2u, 5u, 8u, 3u, 1u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 25u },
        // random-02
        { "random-02", { 3u, 8u, 1u, 4u, 2u, 6u, 5u, 0u, 7u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 19u },
        // random-03
        { "random-03", { 7u, 3u, 6u, 5u, 0u, 4u, 2u, 1u, 8u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 18u },
        // random-04
        { "random-04", { 5u, 3u, 4u, 6u, 0u, 2u, 7u, 1u, 8u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 22u },
        // random-05
        { "random-05", { 2u, 7u, 6u, 3u, 8u, 5u, 0u, 1u, 4u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 22u },
        // random-06
        { "random-06", { 8u, 7u, 5u, 0u, 2u, 1u, 6u, 3u, 4u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 23u },
        // random-07
        { "random-07", { 0u, 4u, 1u, 5u, 3u, 6u, 8u, 7u, 2u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 22u },
        // random-08
        { "random-08", { 1u, 6u, 4u, 5u, 3u, 2u, 8u, 0u, 7u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 21u },
        // random-09
        { "random-09", { 1u, 7u, 3u, 4u, 5u, 6u, 0u, 8u, 2u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 0, 16u },
        // other-goal
        { "other-goal", { 6u, 3u, 0u, 5u, 7u, 1u, 4u, 2u, 8u }, { 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u }, 0, 22u },
        // unsolvable
        { "unsolvable", { 1u, 2u, 3u, 4u, 5u, 6u, 8u, 7u, 0u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 2, 0u },
        // invalid-duplicate
        { "invalid-duplicate", { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 7u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 1, 0u },
        // invalid-range
        { "invalid-range", { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 9u }, { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u }, 1, 0u },
    };

    inline constexpr Round188BinCase Round188BinCases[] = {
        // empty
        { "empty", 0u, { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 10u, 0u, 0u, 0u, 0u },
        // zeros
        { "zeros", 3u, { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 10u, 0u, 0u, 0u, 0u },
        // exact-fit
        { "exact-fit", 3u, { 10u, 10u, 10u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 10u, 3u, 3u, 3u, 3u },
        // classic
        { "classic", 6u, { 4u, 8u, 1u, 4u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 10u, 2u, 2u, 2u, 2u },
        // ffd-bad
        { "ffd-bad", 8u, { 6u, 6u, 6u, 6u, 4u, 4u, 4u, 4u, 0u, 0u, 0u, 0u, 0u }, 10u, 4u, 4u, 4u, 4u },
        // mixed-zero
        { "mixed-zero", 6u, { 0u, 7u, 3u, 0u, 6u, 4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 10u, 2u, 2u, 2u, 2u },
        // all-half
        { "all-half", 5u, { 5u, 5u, 5u, 5u, 5u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 10u, 3u, 3u, 3u, 3u },
        // random-00
        { "random-00", 9u, { 2u, 7u, 1u, 7u, 7u, 1u, 7u, 4u, 2u, 0u, 0u, 0u, 0u }, 8u, 5u, 5u, 5u, 5u },
        // random-01
        { "random-01", 2u, { 2u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 8u, 1u, 1u, 1u, 1u },
        // random-02
        { "random-02", 2u, { 14u, 8u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 18u, 2u, 2u, 2u, 2u },
        // random-03
        { "random-03", 7u, { 5u, 5u, 2u, 2u, 5u, 2u, 5u, 0u, 0u, 0u, 0u, 0u, 0u }, 5u, 6u, 6u, 6u, 6u },
        // random-04
        { "random-04", 6u, { 6u, 8u, 8u, 7u, 1u, 8u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 15u, 3u, 3u, 3u, 3u },
        // random-05
        { "random-05", 4u, { 4u, 2u, 7u, 10u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 14u, 2u, 2u, 2u, 2u },
        // random-06
        { "random-06", 3u, { 3u, 4u, 13u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 13u, 2u, 2u, 2u, 2u },
        // random-07
        { "random-07", 4u, { 4u, 7u, 3u, 3u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 8u, 3u, 3u, 3u, 3u },
        // random-08
        { "random-08", 5u, { 7u, 8u, 1u, 4u, 9u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 14u, 3u, 3u, 3u, 3u },
        // random-09
        { "random-09", 3u, { 4u, 4u, 3u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 5u, 3u, 3u, 3u, 3u },
        // random-10
        { "random-10", 7u, { 15u, 12u, 15u, 9u, 15u, 10u, 5u, 0u, 0u, 0u, 0u, 0u, 0u }, 15u, 6u, 6u, 6u, 6u },
        // random-11
        { "random-11", 6u, { 4u, 14u, 11u, 9u, 5u, 15u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 15u, 4u, 4u, 4u, 4u },
        // random-12
        { "random-12", 9u, { 6u, 2u, 9u, 3u, 4u, 3u, 1u, 10u, 4u, 0u, 0u, 0u, 0u }, 11u, 4u, 4u, 4u, 4u },
        // random-13
        { "random-13", 9u, { 6u, 7u, 9u, 7u, 6u, 5u, 8u, 4u, 2u, 0u, 0u, 0u, 0u }, 9u, 7u, 7u, 7u, 7u },
        // random-14
        { "random-14", 5u, { 4u, 8u, 4u, 6u, 3u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 16u, 2u, 2u, 2u, 2u },
        // random-15
        { "random-15", 6u, { 9u, 10u, 1u, 5u, 6u, 4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 17u, 3u, 3u, 3u, 3u },
        // random-16
        { "random-16", 3u, { 10u, 3u, 10u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 13u, 2u, 2u, 2u, 2u },
        // random-17
        { "random-17", 5u, { 9u, 5u, 7u, 18u, 3u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 18u, 3u, 3u, 3u, 3u },
        // random-18
        { "random-18", 4u, { 3u, 2u, 4u, 4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 7u, 2u, 2u, 2u, 2u },
        // random-19
        { "random-19", 5u, { 12u, 12u, 11u, 5u, 5u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 12u, 4u, 4u, 4u, 4u },
        // item-too-big
        { "item-too-big", 3u, { 4u, 11u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 10u, 4294967295u, 4294967295u, 4294967295u, 4294967295u },
        // too-many-for-exact
        { "too-many-for-exact", 13u, { 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u }, 5u, 3u, 3u, 3u, 4294967295u },
    };

    inline constexpr Round188RankCase Round188RankCases[] = {
        { "rank-1-0", 1u, { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 0ull },
        { "rank-1-0", 1u, { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 0ull },
        { "rank-1-0", 1u, { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 0ull },
        { "rank-2-0", 2u, { 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 0ull },
        { "rank-2-1", 2u, { 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 1ull },
        { "rank-2-1", 2u, { 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 1ull },
        { "rank-3-0", 3u, { 0u, 1u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 0ull },
        { "rank-3-3", 3u, { 1u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 3ull },
        { "rank-3-5", 3u, { 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 5ull },
        { "rank-4-0", 4u, { 0u, 1u, 2u, 3u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 0ull },
        { "rank-4-12", 4u, { 2u, 0u, 1u, 3u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 12ull },
        { "rank-4-23", 4u, { 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 23ull },
        { "rank-5-0", 5u, { 0u, 1u, 2u, 3u, 4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 0ull },
        { "rank-5-60", 5u, { 2u, 3u, 0u, 1u, 4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 60ull },
        { "rank-5-119", 5u, { 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 119ull },
        { "rank-6-0", 6u, { 0u, 1u, 2u, 3u, 4u, 5u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 0ull },
        { "rank-6-360", 6u, { 3u, 0u, 1u, 2u, 4u, 5u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 360ull },
        { "rank-6-719", 6u, { 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 719ull },
        { "rank-7-0", 7u, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 0ull },
        { "rank-7-2520", 7u, { 3u, 4u, 0u, 1u, 2u, 5u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 2520ull },
        { "rank-7-5039", 7u, { 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 5039ull },
        { "rank-8-0", 8u, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 0ull },
        { "rank-8-20160", 8u, { 4u, 0u, 1u, 2u, 3u, 5u, 6u, 7u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 20160ull },
        { "rank-8-40319", 8u, { 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 40319ull },
    };

    inline constexpr Round188UnrankCase Round188UnrankCases[] = {
        { "unrank-0-0", 0u, 0ull, { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-1-0", 1u, 0ull, { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-2-0", 2u, 0ull, { 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-2-1", 2u, 1ull, { 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-3-0", 3u, 0ull, { 0u, 1u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-3-4", 3u, 4ull, { 2u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-3-5", 3u, 5ull, { 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-4-0", 4u, 0ull, { 0u, 1u, 2u, 3u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-4-11", 4u, 11ull, { 1u, 3u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-4-23", 4u, 23ull, { 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-5-0", 5u, 0ull, { 0u, 1u, 2u, 3u, 4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-5-114", 5u, 114ull, { 4u, 3u, 0u, 1u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-5-119", 5u, 119ull, { 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-6-0", 6u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-6-172", 6u, 172ull, { 1u, 3u, 0u, 5u, 2u, 4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-6-719", 6u, 719ull, { 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-7-0", 7u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-7-1485", 7u, 1485ull, { 2u, 0u, 3u, 6u, 4u, 5u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-7-5039", 7u, 5039ull, { 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-8-0", 8u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-8-31127", 8u, 31127ull, { 6u, 1u, 2u, 3u, 7u, 5u, 4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-8-40319", 8u, 40319ull, { 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-9-0", 9u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-9-287911", 9u, 287911ull, { 7u, 1u, 0u, 8u, 3u, 4u, 2u, 6u, 5u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-9-362879", 9u, 362879ull, { 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-10-0", 10u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-10-2210868", 10u, 2210868ull, { 6u, 0u, 8u, 5u, 4u, 9u, 3u, 1u, 2u, 7u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-10-3628799", 10u, 3628799ull, { 9u, 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-11-0", 11u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-11-32031462", 11u, 32031462ull, { 8u, 9u, 2u, 4u, 5u, 0u, 10u, 3u, 1u, 6u, 7u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-11-39916799", 11u, 39916799ull, { 10u, 9u, 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-12-0", 12u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-12-183583029", 12u, 183583029ull, { 4u, 7u, 6u, 11u, 1u, 2u, 5u, 8u, 10u, 3u, 9u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-12-479001599", 12u, 479001599ull, { 11u, 10u, 9u, 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-13-0", 13u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-13-1229260148", 13u, 1229260148ull, { 2u, 7u, 10u, 9u, 5u, 6u, 11u, 8u, 3u, 12u, 1u, 0u, 4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-13-6227020799", 13u, 6227020799ull, { 12u, 11u, 10u, 9u, 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-14-0", 14u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 13u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-14-83169537550", 14u, 83169537550ull, { 13u, 4u, 8u, 7u, 2u, 12u, 6u, 3u, 9u, 5u, 11u, 10u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-14-87178291199", 14u, 87178291199ull, { 13u, 12u, 11u, 10u, 9u, 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-15-0", 15u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 13u, 14u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-15-354838710057", 15u, 354838710057ull, { 4u, 0u, 14u, 11u, 7u, 1u, 6u, 3u, 13u, 10u, 8u, 5u, 9u, 12u, 2u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-15-1307674367999", 15u, 1307674367999ull, { 14u, 13u, 12u, 11u, 10u, 9u, 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-16-0", 16u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 13u, 14u, 15u, 0u, 0u, 0u, 0u } },
        { "unrank-16-9777620546707", 16u, 9777620546707ull, { 7u, 8u, 2u, 3u, 10u, 0u, 4u, 1u, 12u, 14u, 5u, 11u, 15u, 6u, 13u, 9u, 0u, 0u, 0u, 0u } },
        { "unrank-16-20922789887999", 16u, 20922789887999ull, { 15u, 14u, 13u, 12u, 11u, 10u, 9u, 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u, 0u } },
        { "unrank-17-0", 17u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 13u, 14u, 15u, 16u, 0u, 0u, 0u } },
        { "unrank-17-210244888979999", 17u, 210244888979999ull, { 10u, 0u, 13u, 11u, 5u, 2u, 14u, 4u, 1u, 12u, 16u, 15u, 9u, 8u, 7u, 6u, 3u, 0u, 0u, 0u } },
        { "unrank-17-355687428095999", 17u, 355687428095999ull, { 16u, 15u, 14u, 13u, 12u, 11u, 10u, 9u, 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u, 0u } },
        { "unrank-18-0", 18u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 13u, 14u, 15u, 16u, 17u, 0u, 0u } },
        { "unrank-18-3646425299168964", 18u, 3646425299168964ull, { 10u, 4u, 5u, 9u, 3u, 0u, 11u, 15u, 17u, 12u, 1u, 8u, 2u, 14u, 13u, 6u, 7u, 16u, 0u, 0u } },
        { "unrank-18-6402373705727999", 18u, 6402373705727999ull, { 17u, 16u, 15u, 14u, 13u, 12u, 11u, 10u, 9u, 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u, 0u } },
        { "unrank-19-0", 19u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 13u, 14u, 15u, 16u, 17u, 18u, 0u } },
        { "unrank-19-75800711518375292", 19u, 75800711518375292ull, { 11u, 16u, 1u, 17u, 0u, 12u, 8u, 6u, 13u, 3u, 14u, 7u, 5u, 9u, 15u, 18u, 4u, 2u, 10u, 0u } },
        { "unrank-19-121645100408831999", 19u, 121645100408831999ull, { 18u, 17u, 16u, 15u, 14u, 13u, 12u, 11u, 10u, 9u, 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u, 0u } },
        { "unrank-20-0", 20u, 0ull, { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 13u, 14u, 15u, 16u, 17u, 18u, 19u } },
        { "unrank-20-1712353321987937547", 20u, 1712353321987937547ull, { 14u, 1u, 9u, 4u, 11u, 13u, 6u, 15u, 0u, 12u, 17u, 7u, 18u, 19u, 5u, 3u, 2u, 10u, 16u, 8u } },
        { "unrank-20-2432902008176639999", 20u, 2432902008176639999ull, { 19u, 18u, 17u, 16u, 15u, 14u, 13u, 12u, 11u, 10u, 9u, 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u } },
    };
}  // namespace ASL::Test
