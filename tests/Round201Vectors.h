// 由 tools/round201_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 最大正方形边长
    struct SquareNCase { int rows; int cols; int cells[20]; int expected; };
    inline constexpr SquareNCase SquareNCases[] = {
        {
            4, 5, { 1, 0, 1, 0, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 0 }, 2
        },
        {
            1, 1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
        {
            1, 1, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
        {
            2, 2, { 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2
        },
    };

    // 最大加号臂长
    struct PlusNCase { int rows; int cols; int cells[20]; int expected; };
    inline constexpr PlusNCase PlusNCases[] = {
        {
            3, 3, { 1, 0, 1, 1, 1, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
        {
            3, 3, { 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
        {
            1, 1, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
    };

    // 最长有效括号长度
    struct VpairNCase { const char* text; int expected; };
    inline constexpr VpairNCase VpairNCases[] = {
        {
            "(()", 2
        },
        {
            ")()())", 4
        },
        {
            "()(())", 6
        },
        {
            "(((())))", 8
        },
        {
            "", 0
        },
    };

    // 计数二进制子串
    struct BinSubNCase { const char* text; int expected; };
    inline constexpr BinSubNCase BinSubNCases[] = {
        {
            "00110011", 6
        },
        {
            "10101", 4
        },
        {
            "000111", 3
        },
        {
            "1", 0
        },
    };

}  // namespace ASL::Test
