// 由 tools/round215_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 数据流第 K 大
    struct KthStreamOp { int value; int expected; };
    struct KthStreamCase { int k; int initialCount; int initial[8]; int addCount; KthStreamOp adds[8]; };
    inline constexpr KthStreamCase KthStreamCases[] = {
        {
            3, 4, { 4, 5, 8, 2, 0, 0, 0, 0 }, 5, { { 3, 4 }, { 5, 5 }, { 10, 5 }, { 9, 8 }, { 4, 8 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }
        },
        {
            1, 0, { 0, 0, 0, 0, 0, 0, 0, 0 }, 2, { { 1, 1 }, { 2, 2 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }
        },
        {
            2, 1, { 0, 0, 0, 0, 0, 0, 0, 0 }, 2, { { -1, -1 }, { 3, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }
        },
    };

    // 最近 K 个点
    struct KClosestCase { int count; int points[10][2]; int k; int expectedCount; int expected[6]; };
    inline constexpr KClosestCase KClosestCases[] = {
        {
            3, { { 1, 3 }, { -2, 2 }, { 2, -2 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, 2, 2, { 8, 8, 0, 0, 0, 0 }
        },
        {
            3, { { 3, 3 }, { 5, -1 }, { -2, 4 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, 2, 2, { 18, 20, 0, 0, 0, 0 }
        },
        {
            2, { { 0, 1 }, { 1, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, 1, 1, { 1, 0, 0, 0, 0, 0 }
        },
    };

    // 数据流中位数（2 倍整数化）
    struct MedianOp { int kind; int value; int expected; };
    struct MedianCase { int opCount; MedianOp ops[14]; };
    inline constexpr MedianCase MedianCases[] = {
        {
            12, { { 1, 0, 0 }, { 0, -6, 0 }, { 0, -4, 0 }, { 0, 4, 0 }, { 1, 0, -8 }, { 0, -7, 0 }, { 0, 0, 0 }, { 1, 0, -8 }, { 1, 0, -8 }, { 0, -1, 0 }, { 0, -3, 0 }, { 0, -10, 0 } }
        },
        {
            12, { { 0, 5, 0 }, { 0, 5, 0 }, { 1, 0, 10 }, { 0, 9, 0 }, { 1, 0, 10 }, { 0, 10, 0 }, { 0, 1, 0 }, { 0, -8, 0 }, { 1, 0, 10 }, { 1, 0, 10 }, { 1, 0, 10 }, { 0, -8, 0 } }
        },
    };

    // 任务调度（冷却 n）
    struct TaskCoolCase { int count; char tasks[14]; int cooldown; int expected; };
    inline constexpr TaskCoolCase TaskCoolCases[] = {
        {
            6, { 'A', 'A', 'A', 'B', 'B', 'B', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z' }, 2, 8
        },
        {
            6, { 'A', 'A', 'A', 'B', 'B', 'B', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z' }, 0, 6
        },
        {
            1, { 'A', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z' }, 2, 1
        },
        {
            8, { 'A', 'A', 'A', 'B', 'B', 'B', 'C', 'C', 'Z', 'Z', 'Z', 'Z', 'Z', 'Z' }, 2, 8
        },
    };

    // 重构字符串（相邻不同）
    struct ReorgCase { const char* text; int expected; };
    inline constexpr ReorgCase ReorgCases[] = {
        {
            "aab", 1
        },
        {
            "aaab", 0
        },
        {
            "vvlohh", 1
        },
        {
            "aaabc", 1
        },
    };

    // 最少会议室
    struct MeetingCase { int count; int intervals[10][2]; int expected; };
    inline constexpr MeetingCase MeetingCases[] = {
        {
            3, { { 0, 30 }, { 5, 10 }, { 15, 20 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, 2
        },
        {
            2, { { 7, 10 }, { 2, 4 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, 1
        },
        {
            3, { { 1, 5 }, { 5, 10 }, { 10, 15 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, 1
        },
        {
            3, { { 1, 10 }, { 2, 3 }, { 3, 4 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, 2
        },
    };

}  // namespace ASL::Test
