// 由 tools/round205_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 两数之和
    struct TwNCase { int count; int values[10]; int target; int expected; };
    inline constexpr TwNCase TwNCases[] = {
        {
            4, { 2, 7, 11, 15, 0, 0, 0, 0, 0, 0 }, 9, 1
        },
        {
            3, { 3, 2, 4, 0, 0, 0, 0, 0, 0, 0 }, 6, 102
        },
        {
            2, { 3, 3, 0, 0, 0, 0, 0, 0, 0, 0 }, 6, 1
        },
        {
            2, { 1, 2, 0, 0, 0, 0, 0, 0, 0, 0 }, 10, -1
        },
    };

    // 和为 K 的子数组
    struct SkNCase { int count; int values[12]; int k; int expected; };
    inline constexpr SkNCase SkNCases[] = {
        {
            3, { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2, 2
        },
        {
            3, { 1, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 3, 2
        },
        {
            3, { 1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0, 3
        },
        {
            8, { 3, 4, 7, 2, -3, 1, 4, 2, 0, 0, 0, 0 }, 7, 4
        },
    };

    // 最长均衡子串
    struct LbNCase { const char* text; int expected; };
    inline constexpr LbNCase LbNCases[] = {
        {
            "01000111", 8
        },
        {
            "0011", 4
        },
        {
            "1111", 0
        },
        {
            "0", 0
        },
        {
            "010101", 6
        },
    };

    // 四数相加计数
    struct FsNCase { int n; int a[6]; int b[6]; int c[6]; int d[6]; int expected; };
    inline constexpr FsNCase FsNCases[] = {
        {
            2, { 1, 2, 0, 0, 0, 0 }, { -2, -1, 0, 0, 0, 0 }, { -1, 2, 0, 0, 0, 0 }, { 0, 2, 0, 0, 0, 0 }, 2
        },
        {
            1, { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }, 1
        },
        {
            2, { 1, 2, 0, 0, 0, 0 }, { 3, 4, 0, 0, 0, 0 }, { -3, -4, 0, 0, 0, 0 }, { -1, -2, 0, 0, 0, 0 }, 6
        },
    };

}  // namespace ASL::Test
