// 由 tools/round206_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 旋转数组搜索
    struct RsNCase { int count; int values[10]; int target; int expected; };
    inline constexpr RsNCase RsNCases[] = {
        {
            7, { 4, 5, 6, 7, 0, 1, 2, 0, 0, 0 }, 0, 4
        },
        {
            7, { 4, 5, 6, 7, 0, 1, 2, 0, 0, 0 }, 3, -1
        },
        {
            1, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0, -1
        },
        {
            2, { 1, 3, 0, 0, 0, 0, 0, 0, 0, 0 }, 3, 1
        },
        {
            3, { 5, 1, 3, 0, 0, 0, 0, 0, 0, 0 }, 5, 0
        },
    };

    // 二分边界
    struct BdBoundCase { int count; int values[10]; int target; int lower; int upper; };
    inline constexpr BdBoundCase BdBoundCases[] = {
        {
            5, { 1, 2, 2, 2, 3, 0, 0, 0, 0, 0 }, 2, 1, 3
        },
        {
            2, { 1, 3, 0, 0, 0, 0, 0, 0, 0, 0 }, 2, 1, 0
        },
        {
            1, { 5, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 5, 0, 0
        },
        {
            3, { 1, 2, 3, 0, 0, 0, 0, 0, 0, 0 }, 4, 3, 2
        },
    };

    // 快速选择第 K 大
    struct QsNCase { int count; int values[12]; int k; int expected; };
    inline constexpr QsNCase QsNCases[] = {
        {
            6, { 3, 2, 1, 5, 6, 4, 0, 0, 0, 0, 0, 0 }, 2, 5
        },
        {
            9, { 3, 2, 3, 1, 2, 4, 5, 5, 6, 0, 0, 0 }, 4, 4
        },
        {
            1, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1, 1
        },
        {
            2, { 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2, 1
        },
    };

    // 螺旋矩阵
    struct SpMNCase { int rows; int cols; int cells[20]; int result[20]; };
    inline constexpr SpMNCase SpMNCases[] = {
        {
            3, 3, { 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 2, 3, 6, 9, 8, 7, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
        },
        {
            2, 2, { 1, 2, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 2, 4, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
        },
        {
            1, 3, { 1, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
        },
        {
            4, 3, { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 2, 3, 6, 9, 12, 11, 10, 7, 4, 5, 8, 0, 0, 0, 0, 0, 0, 0, 0 }
        },
    };

    // 旋转矩阵 90 度
    struct RtMNCase { int n; int cells[9]; int expected[9]; };
    inline constexpr RtMNCase RtMNCases[] = {
        {
            2, { 1, 2, 3, 4, 0, 0, 0, 0, 0 }, { 3, 1, 4, 2, 0, 0, 0, 0, 0 }
        },
        {
            3, { 1, 2, 3, 4, 5, 6, 7, 8, 9 }, { 7, 4, 1, 8, 5, 2, 9, 6, 3 }
        },
    };

}  // namespace ASL::Test
