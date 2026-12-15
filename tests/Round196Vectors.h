// 由 tools/round196_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 0/1 背包计数
    struct OzNCase { int strCount; const char* strs[6]; int maxZeros; int maxOnes; int expected; };
    inline constexpr OzNCase OzNCases[] = {
        {
            5, { "10", "0001", "111001", "1", "0", "" }, 5, 3, 1
        },
        {
            2, { "0", "1", "", "", "", "" }, 1, 1, 1
        },
        {
            2, { "00", "11", "", "", "", "" }, 2, 2, 1
        },
        {
            3, { "1", "1", "1", "", "", "" }, 1, 3, 0
        },
    };

    // 目标和方案数
    struct TsNCase { int count; int values[12]; int target; int expected; };
    inline constexpr TsNCase TsNCases[] = {
        {
            5, { 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 }, 3, 5
        },
        {
            1, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1, 1
        },
        {
            3, { 1, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0, 2
        },
        {
            4, { 1, 2, 7, 9, 0, 0, 0, 0, 0, 0, 0, 0 }, 2, 0
        },
    };

    // 最后一块石头重量 II
    struct LwNCase { int count; int stones[14]; int expected; };
    inline constexpr LwNCase LwNCases[] = {
        {
            6, { 2, 7, 4, 1, 8, 1, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
        {
            2, { 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
        {
            5, { 31, 26, 33, 21, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 5
        },
        {
            4, { 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
    };

    // 戳气球最大得分
    struct BbNCase { int count; int values[10]; int expected; };
    inline constexpr BbNCase BbNCases[] = {
        {
            4, { 3, 1, 5, 8, 0, 0, 0, 0, 0, 0 }, 167
        },
        {
            2, { 1, 5, 0, 0, 0, 0, 0, 0, 0, 0 }, 10
        },
        {
            2, { 2, 3, 0, 0, 0, 0, 0, 0, 0, 0 }, 9
        },
        {
            5, { 1, 2, 3, 4, 5, 0, 0, 0, 0, 0 }, 110
        },
    };

}  // namespace ASL::Test
