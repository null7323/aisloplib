// 由 tools/round190_oracle.py 生成，请勿手改。
// 真值：水壶用 Python BFS；约瑟夫环用递推与 list 模拟；鸡蛋掉落用
//       二维 DP 递推；矩阵链用自顶向下递归枚举。
// 重新生成：python tools/round190_oracle.py
#pragma once

namespace ASL::Test
{
    struct Round190JugCase final
    {
        const char* Name;
        unsigned int CapacityA;
        unsigned int CapacityB;
        unsigned int Target;
        unsigned int Steps;
        int Reachable;
    };

    struct Round190JosephusCase final
    {
        unsigned long long N;
        unsigned long long K;
        unsigned long long Survivor;
    };

    struct Round190EliminationCase final
    {
        const char* Name;
        unsigned int N;
        unsigned int K;
        unsigned int Count;
        unsigned int Order[32];
    };

    struct Round190EggMinCase final
    {
        unsigned int Floors;
        unsigned int Eggs;
        unsigned int Trials;
    };

    struct Round190EggMaxCase final
    {
        unsigned int Eggs;
        unsigned int Trials;
        unsigned long long Floors;
    };

    struct Round190MatrixCase final
    {
        const char* Name;
        unsigned int Count;
        unsigned long long Dims[9];
        unsigned long long Cost;
    };

    inline constexpr Round190JugCase Round190JugCases[] = {
        { "classic", 3u, 5u, 4u, 6u, 1 },
        { "big-first", 5u, 3u, 4u, 6u, 1 },
        { "equal", 4u, 4u, 2u, 4294967295u, 0 },
        { "one-empty", 0u, 5u, 3u, 4294967295u, 0 },
        { "zero-target", 5u, 3u, 0u, 0u, 1 },
        { "unreachable", 2u, 4u, 3u, 4294967295u, 0 },
        { "exact", 5u, 3u, 3u, 1u, 1 },
        { "seven-four", 7u, 4u, 6u, 6u, 1 },
        { "small", 2u, 2u, 1u, 4294967295u, 0 },
        { "full-a", 5u, 3u, 5u, 1u, 1 },
        { "full-b", 3u, 5u, 5u, 1u, 1 },
        { "target-gt-max", 3u, 5u, 7u, 4294967295u, 0 },
        { "no-capacity", 0u, 0u, 0u, 0u, 1 },
        { "unit", 1u, 1u, 1u, 1u, 1 },
        { "ten-seven", 10u, 7u, 9u, 10u, 1 },
    };

    inline constexpr Round190JosephusCase Round190JosephusCases[] = {
        { 0ull, 3ull, 0ull },
        { 1ull, 1ull, 1ull },
        { 2ull, 2ull, 1ull },
        { 5ull, 2ull, 3ull },
        { 7ull, 3ull, 4ull },
        { 10ull, 4ull, 5ull },
        { 41ull, 3ull, 31ull },
        { 100ull, 7ull, 50ull },
        { 1000ull, 2ull, 977ull },
        { 12345ull, 11ull, 10864ull },
        { 7ull, 1ull, 7ull },
        { 9ull, 5ull, 8ull },
        { 1ull, 5ull, 1ull },
        { 2ull, 1ull, 2ull },
        { 3ull, 2ull, 3ull },
        { 50ull, 13ull, 5ull },
        { 1000ull, 1000ull, 609ull },
        { 999ull, 7ull, 397ull },
        { 30ull, 3ull, 29ull },
        { 64ull, 4ull, 51ull },
    };

    inline constexpr Round190EliminationCase Round190EliminationCases[] = {
        { "five-two", 5u, 2u, 5u, { 1u, 3u, 0u, 4u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "seven-three", 7u, 3u, 7u, { 2u, 5u, 1u, 6u, 4u, 0u, 3u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "ten-four", 10u, 4u, 10u, { 3u, 7u, 1u, 6u, 2u, 9u, 8u, 0u, 5u, 4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "six-one", 6u, 1u, 6u, { 0u, 1u, 2u, 3u, 4u, 5u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "one-five", 1u, 5u, 1u, { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "thirteen-five", 13u, 5u, 13u, { 4u, 9u, 1u, 7u, 0u, 8u, 3u, 12u, 11u, 2u, 6u, 10u, 5u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "twenty-seven", 20u, 7u, 20u, { 6u, 13u, 0u, 8u, 16u, 4u, 14u, 3u, 15u, 7u, 19u, 12u, 10u, 9u, 11u, 18u, 5u, 17u, 1u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
        { "sixteen-two", 16u, 2u, 16u, { 1u, 3u, 5u, 7u, 9u, 11u, 13u, 15u, 2u, 6u, 10u, 14u, 4u, 12u, 8u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u } },
    };

    inline constexpr Round190EggMinCase Round190EggMinCases[] = {
        { 1u, 1u, 1u },
        { 1u, 0u, 4294967295u },
        { 0u, 0u, 0u },
        { 0u, 5u, 0u },
        { 100u, 2u, 14u },
        { 100u, 1u, 100u },
        { 36u, 2u, 8u },
        { 10u, 2u, 4u },
        { 14u, 3u, 4u },
        { 50u, 3u, 7u },
        { 255u, 8u, 8u },
        { 1000u, 2u, 45u },
        { 2000u, 3u, 23u },
        { 7u, 4u, 3u },
        { 500u, 5u, 10u },
        { 10000u, 1u, 10000u },
    };

    inline constexpr Round190EggMaxCase Round190EggMaxCases[] = {
        { 1u, 5u, 5ull },
        { 2u, 2u, 3ull },
        { 2u, 3u, 6ull },
        { 3u, 3u, 7ull },
        { 2u, 10u, 55ull },
        { 1u, 10u, 10ull },
        { 0u, 5u, 0ull },
        { 5u, 0u, 0ull },
        { 4u, 6u, 56ull },
        { 10u, 3u, 7ull },
        { 3u, 1u, 1ull },
        { 2u, 1u, 1ull },
        { 6u, 6u, 63ull },
        { 5u, 10u, 637ull },
        { 8u, 7u, 127ull },
        { 20u, 5u, 31ull },
    };

    inline constexpr Round190MatrixCase Round190MatrixCases[] = {
        { "known", 4u, { 10ull, 30ull, 5ull, 60ull, 0ull, 0ull, 0ull, 0ull, 0ull }, 4500ull },
        { "four", 5u, { 40ull, 20ull, 30ull, 10ull, 30ull, 0ull, 0ull, 0ull, 0ull }, 26000ull },
        { "unit-chain", 4u, { 1ull, 2ull, 3ull, 4ull, 0ull, 0ull, 0ull, 0ull, 0ull }, 18ull },
        { "six", 7u, { 5ull, 10ull, 3ull, 12ull, 5ull, 50ull, 6ull, 0ull, 0ull }, 2010ull },
        { "square", 4u, { 2ull, 2ull, 2ull, 2ull, 0ull, 0ull, 0ull, 0ull, 0ull }, 16ull },
        { "single", 1u, { 1ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull }, 0ull },
        { "pair", 2u, { 10ull, 20ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull }, 0ull },
        { "extreme", 4u, { 1000ull, 1ull, 1000ull, 1ull, 0ull, 0ull, 0ull, 0ull, 0ull }, 2000ull },
        { "odd", 5u, { 3ull, 5ull, 7ull, 11ull, 13ull, 0ull, 0ull, 0ull, 0ull }, 765ull },
        { "even", 6u, { 2ull, 4ull, 6ull, 8ull, 10ull, 12ull, 0ull, 0ull, 0ull }, 544ull },
        { "alternating", 5u, { 1ull, 100ull, 1ull, 100ull, 1ull, 0ull, 0ull, 0ull, 0ull }, 201ull },
        { "uniform", 5u, { 10ull, 10ull, 10ull, 10ull, 10ull, 0ull, 0ull, 0ull, 0ull }, 3000ull },
        { "descending", 6u, { 7ull, 6ull, 5ull, 4ull, 3ull, 2ull, 0ull, 0ull, 0ull }, 208ull },
        { "eights", 8u, { 1ull, 1ull, 1ull, 1ull, 1ull, 1ull, 1ull, 1ull, 0ull }, 6ull },
    };
}  // namespace ASL::Test
