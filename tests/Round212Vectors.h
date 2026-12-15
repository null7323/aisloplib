// 由 tools/round212_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 最长递增子序列长度
    struct LisVCase { int count; int values[12]; int expected; };
    inline constexpr LisVCase LisVCases[] = {
        {
            8, { 10, 9, 2, 5, 3, 7, 101, 18, 0, 0, 0, 0 }, 4
        },
        {
            6, { 0, 1, 0, 3, 2, 3, 0, 0, 0, 0, 0, 0 }, 4
        },
        {
            3, { 7, 7, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
        {
            4, { 1, 2, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0 }, 4
        },
        {
            3, { 5, 4, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
    };

    // 最长递增子序列个数
    struct LisCntVCase { int count; int values[10]; int expected; };
    inline constexpr LisCntVCase LisCntVCases[] = {
        {
            3, { 1, 2, 3, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
        {
            3, { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 }, 3
        },
        {
            4, { 1, 3, 2, 4, 0, 0, 0, 0, 0, 0 }, 2
        },
        {
            4, { 3, 1, 2, 4, 0, 0, 0, 0, 0, 0 }, 1
        },
    };

    // 最长公共子序列长度
    struct LcsVCase { const char* a; const char* b; int expected; };
    inline constexpr LcsVCase LcsVCases[] = {
        {
            "abcde", "ace", 3
        },
        {
            "abc", "abc", 3
        },
        {
            "abc", "def", 0
        },
        {
            "", "", 0
        },
    };

    // 编辑距离
    struct EdVCase { const char* a; const char* b; int expected; };
    inline constexpr EdVCase EdVCases[] = {
        {
            "horse", "ros", 3
        },
        {
            "intention", "execution", 5
        },
        {
            "", "abc", 3
        },
    };

    // 矩阵链最小代价
    struct McVCase { int count; int dims[8]; int expected; };
    inline constexpr McVCase McVCases[] = {
        {
            6, { 30, 35, 15, 5, 10, 20, 25, 0 }, 15125
        },
        {
            2, { 10, 20, 30, 0, 0, 0, 0, 0 }, 6000
        },
        {
            2, { 5, 5, 5, 0, 0, 0, 0, 0 }, 125
        },
    };

    // 石子合并最小代价
    struct SmVCase { int count; int stones[10]; int expected; };
    inline constexpr SmVCase SmVCases[] = {
        {
            4, { 4, 3, 3, 4, 0, 0, 0, 0, 0, 0 }, 28
        },
        {
            3, { 1, 2, 3, 0, 0, 0, 0, 0, 0, 0 }, 9
        },
        {
            4, { 2, 2, 2, 2, 0, 0, 0, 0, 0, 0 }, 16
        },
    };

}  // namespace ASL::Test
