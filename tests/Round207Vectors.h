// 由 tools/round207_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 整数反转
    struct RiNCase { int value; int expected; };
    inline constexpr RiNCase RiNCases[] = {
        {
            123, 321
        },
        {
            -123, -321
        },
        {
            120, 21
        },
        {
            0, 0
        },
        {
            1534236469, 0
        },
        {
            -2147483648, 0
        },
    };

    // Excel 列名
    struct ExNCase { int number; const char* name; };
    inline constexpr ExNCase ExNCases[] = {
        {
            1, "A"
        },
        {
            26, "Z"
        },
        {
            27, "AA"
        },
        {
            28, "AB"
        },
        {
            701, "ZY"
        },
        {
            702, "ZZ"
        },
    };

    // 阶乘尾零
    struct FzNCase { int n; int expected; };
    inline constexpr FzNCase FzNCases[] = {
        {
            3, 0
        },
        {
            5, 1
        },
        {
            25, 6
        },
        {
            100, 24
        },
        {
            0, 0
        },
    };

    // 快乐数
    struct HpNCase { int n; int expected; };
    inline constexpr HpNCase HpNCases[] = {
        {
            19, 1
        },
        {
            2, 0
        },
        {
            1, 1
        },
        {
            7, 1
        },
        {
            100, 1
        },
    };

    // 整数平方根
    struct SqNCase { int n; int expected; };
    inline constexpr SqNCase SqNCases[] = {
        {
            4, 2
        },
        {
            8, 2
        },
        {
            0, 0
        },
        {
            1, 1
        },
        {
            2147395599, 46339
        },
    };

    // 质数计数
    struct PcNCase { int n; int expected; };
    inline constexpr PcNCase PcNCases[] = {
        {
            10, 4
        },
        {
            0, 0
        },
        {
            1, 0
        },
        {
            2, 0
        },
        {
            100, 25
        },
    };

}  // namespace ASL::Test
