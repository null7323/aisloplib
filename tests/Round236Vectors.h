// 由 tools/round236_oracle.py 生成，请勿手改。
// 真值：splitmix64 / 父指针爬升 / 矩阵模拟 / 排序合并 / 列表栈模拟。
// 重新生成：python tools/round236_oracle.py
#pragma once

namespace ASL::Test
{
    struct Round236KeyCase final
    {
        unsigned long long Seed;
        unsigned int Kind;
        unsigned int Cell;
        unsigned long long Expected;
    };

    struct Round236ToggleCase final
    {
        const char* Name;
        unsigned long long Seed;
        unsigned int Count;
        unsigned int Kind[16];
        unsigned int Cell[16];
        unsigned long long Expected;
    };

    struct Round236LiftCase final
    {
        const char* Name;
        unsigned int Count;
        unsigned int Parent[16];
        int BuildOk;
        unsigned int QueryCount;
        int QueryType[12];
        unsigned int QueryA[12];
        unsigned int QueryB[12];
        unsigned long long QueryExpected[12];
    };

    struct Round236MatrixCase final
    {
        const char* Name;
        unsigned int Rows;
        unsigned int Cols;
        long long Input[16];
        long long Expected[16];
    };

    struct Round236PascalCase final
    {
        unsigned int Row;
        unsigned long long Expected[9];
    };

    struct Round236IntervalCase final
    {
        const char* Name;
        unsigned int Count;
        long long Intervals[16];
        unsigned int ExpectedCount;
        long long Expected[16];
    };

    struct Round236InsertCase final
    {
        const char* Name;
        unsigned int Count;
        long long Intervals[16];
        long long Start;
        long long End;
        unsigned int ExpectedCount;
        long long Expected[16];
    };

    struct Round236AsteroidCase final
    {
        const char* Name;
        unsigned int Count;
        int Values[16];
        unsigned int ExpectedCount;
        int Expected[16];
    };

    struct Round236DigitsCase final
    {
        const char* Name;
        const char* Number;
        unsigned int K;
        const char* Expected;
    };

    inline constexpr Round236KeyCase Round236KeyCases[] = {
        { 0ull, 0u, 0u, 0ull },
        { 11400714819323198485ull, 3u, 7u, 10175633641409726379ull },
        { 123456789ull, 12u, 34u, 7112050758572806487ull },
        { 0ull, 63u, 0u, 4467750364978384669ull },
        { 18446744073709551615ull, 7u, 9u, 3706578195787532330ull },
    };

    inline constexpr Round236ToggleCase Round236ToggleCases[] = {
        { "empty", 1ull, 0u, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0ull },
        { "single", 7ull, 1u, { 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 7710862146613462310ull },
        { "cancel", 9ull, 2u, { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0ull },
        { "many", 42ull, 5u, { 0, 1, 3, 5, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 2, 4, 6, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 6064021467295670041ull },
        { "duplicates", 11ull, 3u, { 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 2, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 6533307024760558179ull },
    };

    inline constexpr Round236LiftCase Round236LiftCases[] = {
        { "chain", 4u, { 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1, 9u, { 0, 0, 0, 0, 1, 1, 2, 3, 3, 0, 0, 0 }, { 0, 1, 2, 3, 3, 3, 2, 0, 1, 0, 0, 0 }, { 3, 3, 3, 3, 2, 9, 0, 3, 2, 0, 0, 0 }, { 0ull, 1ull, 2ull, 3ull, 1ull, 4294967295ull, 2ull, 3ull, 1ull, 0ull, 0ull, 0ull } },
        { "star", 4u, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1, 5u, { 0, 0, 1, 2, 3, 0, 0, 0, 0, 0, 0, 0 }, { 1, 1, 2, 3, 2, 0, 0, 0, 0, 0, 0, 0 }, { 2, 3, 1, 0, 3, 0, 0, 0, 0, 0, 0, 0 }, { 0ull, 0ull, 0ull, 1ull, 2ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull } },
        { "two-trees", 4u, { 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1, 6u, { 0, 0, 0, 1, 3, 3, 0, 0, 0, 0, 0, 0 }, { 0, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 3, 2, 1, 0, 2, 0, 0, 0, 0, 0, 0 }, { 0ull, 2ull, 4294967295ull, 4294967295ull, 0ull, 18446744073709551615ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull } },
        { "deep", 9u, { 0, 0, 1, 1, 2, 3, 3, 5, 2, 0, 0, 0, 0, 0, 0, 0 }, 1, 9u, { 0, 0, 0, 1, 1, 2, 3, 3, 0, 0, 0, 0 }, { 4, 4, 7, 8, 7, 6, 4, 8, 8, 0, 0, 0 }, { 5, 6, 8, 3, 2, 0, 7, 5, 8, 0, 0, 0 }, { 1ull, 1ull, 1ull, 0ull, 3ull, 3ull, 5ull, 4ull, 8ull, 0ull, 0ull, 0ull } },
        { "single", 1u, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1, 4u, { 0, 1, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0ull, 4294967295ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull } },
        { "cycle", 3u, { 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0, 0u, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull } },
        { "out-of-range", 2u, { 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0, 0u, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull } },
        { "root-at-one", 2u, { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1, 3u, { 0, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1ull, 1ull, 1ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull, 0ull } },
    };

    inline constexpr Round236MatrixCase Round236MatrixCases[] = {
        { "center", 3u, 3u, { 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 }, { 1, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0 } },
        { "corner", 2u, 3u, { 1, 2, 0, 4, 5, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "two-zeroes", 3u, 4u, { 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0, 12, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 6, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "no-zero", 2u, 2u, { 1, 2, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 2, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "single-zero", 1u, 1u, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    };

    inline constexpr Round236PascalCase Round236PascalCases[] = {
        { 0u, { 1, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { 1u, { 1, 1, 0, 0, 0, 0, 0, 0, 0 } },
        { 2u, { 1, 2, 1, 0, 0, 0, 0, 0, 0 } },
        { 3u, { 1, 3, 3, 1, 0, 0, 0, 0, 0 } },
        { 4u, { 1, 4, 6, 4, 1, 0, 0, 0, 0 } },
        { 5u, { 1, 5, 10, 10, 5, 1, 0, 0, 0 } },
        { 8u, { 1, 8, 28, 56, 70, 56, 28, 8, 1 } },
    };

    inline constexpr Round236IntervalCase Round236IntervalCases[] = {
        { "classic", 4u, { 1, 3, 2, 6, 8, 10, 15, 18, 0, 0, 0, 0, 0, 0, 0, 0 }, 3u, { 1, 6, 8, 10, 15, 18, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "touching", 2u, { 1, 4, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1u, { 1, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "unsorted", 2u, { 5, 6, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2u, { 1, 2, 5, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "nested", 3u, { 1, 10, 2, 3, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1u, { 1, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "single", 1u, { 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1u, { 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "disjoint", 3u, { 1, 1, 3, 3, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 3u, { 1, 1, 3, 3, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "duplicate", 2u, { 2, 4, 2, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1u, { 2, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    };

    inline constexpr Round236InsertCase Round236InsertCases[] = {
        { "middle", 2u, { 1, 3, 6, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2, 5, 2u, { 1, 5, 6, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "before", 1u, { 4, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1, 2, 2u, { 1, 2, 4, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "after", 1u, { 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 4, 6, 2u, { 1, 2, 4, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "cover", 2u, { 2, 3, 5, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1, 9, 1u, { 1, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "empty", 0u, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 5, 7, 1u, { 5, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "adjacent", 1u, { 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 3, 4, 2u, { 1, 2, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "overlap-many", 5u, { 1, 2, 3, 5, 6, 7, 8, 10, 12, 16, 0, 0, 0, 0, 0, 0 }, 4, 8, 3u, { 1, 2, 3, 10, 12, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    };

    inline constexpr Round236AsteroidCase Round236AsteroidCases[] = {
        { "classic", 3u, { 5, 10, -5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2u, { 5, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "annihilate", 2u, { 8, -8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0u, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "small", 3u, { 10, 2, -5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1u, { 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "away", 4u, { -2, -1, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 4u, { -2, -1, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "left-heavy", 4u, { 1, -1, -2, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2u, { -2, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "one-big", 3u, { 1, 2, -3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1u, { -3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "mixed", 4u, { -5, 2, -3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 3u, { -5, -3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "empty", 0u, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0u, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    };

    inline constexpr Round236DigitsCase Round236DigitsCases[] = {
        { "classic", "1432219", 3u, "1219" },
        { "zero-tail", "10200", 1u, "200" },
        { "remove-all", "10", 2u, "0" },
        { "one", "10", 1u, "0" },
        { "none", "12345", 0u, "12345" },
        { "descending", "4321", 2u, "21" },
        { "equal", "1111", 2u, "11" },
        { "single", "9", 1u, "0" },
        { "empty", "", 0u, "0" },
        { "leading-zero", "100200", 1u, "200" },
    };
}
