// 由 tools/round199_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 只出现一次的两个数
    struct SnNCase { int count; int nums[12]; int first; int second; };
    inline constexpr SnNCase SnNCases[] = {
        {
            6, { 1, 2, 1, 3, 2, 5, 0, 0, 0, 0, 0, 0 }, 3, 5
        },
        {
            6, { 6, 1, 3, 3, 6, 5, 0, 0, 0, 0, 0, 0 }, 1, 5
        },
        {
            2, { 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0, 1
        },
        {
            6, { 2, 2, 3, 3, 4, 5, 0, 0, 0, 0, 0, 0 }, 4, 5
        },
    };

    // 3 的幂
    struct P3NCase { int value; int expected; };
    inline constexpr P3NCase P3NCases[] = {
        {
            1, 1
        },
        {
            3, 1
        },
        {
            9, 1
        },
        {
            27, 1
        },
        {
            0, 0
        },
        {
            45, 0
        },
        {
            -3, 0
        },
        {
            81, 1
        },
    };

    // 数字范围按位与
    struct BaNCase { int left; int right; int expected; };
    inline constexpr BaNCase BaNCases[] = {
        {
            5, 7, 4
        },
        {
            0, 0, 0
        },
        {
            8, 13, 8
        },
        {
            10, 11, 10
        },
        {
            1, 2147483647, 0
        },
    };

    // 缺失数字
    struct MnNCase { int count; int nums[12]; int expected; };
    inline constexpr MnNCase MnNCases[] = {
        {
            3, { 3, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2
        },
        {
            9, { 9, 6, 4, 2, 3, 5, 7, 0, 1, 0, 0, 0 }, 8
        },
        {
            2, { 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2
        },
        {
            1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
    };

}  // namespace ASL::Test
