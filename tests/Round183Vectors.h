// 由 tools/round183_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 工作窃取池（单线程模拟）
    struct WspNOp { int kind; int worker; int task; int expected; };
    struct WspNCase { int workerCount; int opCount; WspNOp ops[20]; };
    inline constexpr WspNCase WspNCases[] = {
        {
            3, 16, { { 2, 1, 0, -1 }, { 0, 2, 22, 0 }, { 0, 0, 1, 0 }, { 1, 1, 0, -1 }, { 2, 2, 0, 1 }, { 2, 1, 0, 22 }, { 0, 0, 38, 0 }, { 1, 0, 0, 38 }, { 0, 1, 23, 0 }, { 0, 1, 26, 0 }, { 1, 1, 0, 26 }, { 0, 0, 12, 0 }, { 2, 2, 0, 12 }, { 1, 1, 0, 23 }, { 0, 0, 46, 0 }, { 2, 2, 0, 46 } }
        },
        {
            3, 16, { { 2, 2, 0, -1 }, { 0, 0, 5, 0 }, { 0, 1, 14, 0 }, { 2, 1, 0, 5 }, { 2, 1, 0, -1 }, { 2, 2, 0, 14 }, { 0, 0, 42, 0 }, { 2, 0, 0, -1 }, { 0, 0, 13, 0 }, { 0, 0, 32, 0 }, { 0, 2, 11, 0 }, { 0, 2, 2, 0 }, { 1, 0, 0, 32 }, { 0, 0, 47, 0 }, { 0, 2, 2, 0 }, { 2, 1, 0, 42 } }
        },
    };

    // Future/Promise
    struct FtpNOp { int kind; int value; int expected; };
    struct FtpNCase { int opCount; FtpNOp ops[12]; };
    inline constexpr FtpNCase FtpNCases[] = {
        {
            10, { { 0, 53, 0 }, { 1, 0, 53 }, { 1, 0, 53 }, { 1, 0, 53 }, { 1, 0, 53 }, { 2, 0, 1 }, { 1, 0, 53 }, { 1, 0, 53 }, { 1, 0, 53 }, { 1, 0, 53 } }
        },
        {
            10, { { 0, 22, 0 }, { 1, 0, 22 }, { 1, 0, 22 }, { 1, 0, 22 }, { 1, 0, 22 }, { 1, 0, 22 }, { 1, 0, 22 }, { 1, 0, 22 }, { 1, 0, 22 }, { 1, 0, 22 } }
        },
    };

    // MPMC 环形队列
    struct ChqNOp { int kind; int value; int expected; };
    struct ChqNCase { int capacity; int opCount; ChqNOp ops[20]; };
    inline constexpr ChqNCase ChqNCases[] = {
        {
            3, 16, { { 0, 95, 0 }, { 0, 50, 0 }, { 0, 29, 0 }, { 1, 0, 95 }, { 0, 89, 0 }, { 0, 34, -1 }, { 1, 0, 50 }, { 1, 0, 29 }, { 1, 0, 89 }, { 1, 0, -1 }, { 0, 10, 0 }, { 0, 76, 0 }, { 1, 0, 10 }, { 1, 0, 76 }, { 1, 0, -1 }, { 0, 62, 0 } }
        },
        {
            3, 16, { { 1, 0, -1 }, { 0, 39, 0 }, { 0, 31, 0 }, { 0, 35, 0 }, { 1, 0, 39 }, { 0, 76, 0 }, { 0, 37, -1 }, { 1, 0, 31 }, { 0, 86, 0 }, { 1, 0, 35 }, { 0, 48, 0 }, { 0, 75, -1 }, { 0, 49, -1 }, { 1, 0, 76 }, { 0, 8, 0 }, { 0, 70, -1 } }
        },
    };

    // 令牌桶
    struct TkbNOp { int kind; int time; int cost; int expected; };
    struct TkbNCase { int capacity; int ratePerSec; int opCount; TkbNOp ops[16]; };
    inline constexpr TkbNCase TkbNCases[] = {
        {
            5, 2, 12, { { 0, 1600, 1, 1 }, { 0, 2524, 1, 1 }, { 0, 5123, 1, 1 }, { 0, 7867, 1, 1 }, { 0, 10516, 1, 1 }, { 0, 12507, 1, 1 }, { 0, 14769, 1, 1 }, { 0, 16528, 1, 1 }, { 0, 18714, 1, 1 }, { 0, 21689, 1, 1 }, { 0, 21935, 1, 1 }, { 0, 23227, 1, 1 } }
        },
        {
            5, 2, 12, { { 0, 2718, 1, 1 }, { 0, 3221, 1, 1 }, { 0, 5517, 1, 1 }, { 0, 6508, 1, 1 }, { 0, 7928, 1, 1 }, { 0, 9135, 1, 1 }, { 0, 9648, 1, 1 }, { 0, 10144, 1, 1 }, { 0, 13088, 1, 1 }, { 0, 13773, 1, 1 }, { 0, 15874, 1, 1 }, { 0, 16172, 1, 1 } }
        },
    };

    // 滑动窗口限流
    struct SwlNOp { int time; int expected; };
    struct SwlNCase { int windowMs; int limit; int opCount; SwlNOp ops[14]; };
    inline constexpr SwlNCase SwlNCases[] = {
        {
            1000, 3, 12, { { 2927, 1 }, { 2937, 1 }, { 77, 1 }, { 920, 0 }, { 42, 0 }, { 2243, 1 }, { 1142, 0 }, { 355, 0 }, { 1596, 0 }, { 40, 0 }, { 437, 0 }, { 997, 0 } }
        },
        {
            1000, 3, 12, { { 1279, 1 }, { 24, 1 }, { 2918, 1 }, { 1558, 1 }, { 1408, 1 }, { 567, 0 }, { 1113, 0 }, { 1295, 0 }, { 1426, 0 }, { 1186, 0 }, { 352, 0 }, { 2695, 1 } }
        },
    };

    // 指数退避
    struct BofNOp { int attempt; int expected; };
    struct BofNCase { int baseMs; int capMs; int opCount; BofNOp ops[8]; };
    inline constexpr BofNCase BofNCases[] = {
        {
            100, 5000, 5, { { 0, 100 }, { 1, 200 }, { 2, 400 }, { 3, 800 }, { 4, 1600 } }
        },
        {
            100, 5000, 5, { { 0, 100 }, { 1, 200 }, { 2, 400 }, { 3, 800 }, { 4, 1600 } }
        },
    };

    // 熔断器
    struct CbrNOp { int kind; int expected; };
    struct CbrNCase { int threshold; int opCount; CbrNOp ops[16]; };
    inline constexpr CbrNCase CbrNCases[] = {
        {
            3, 12, { { 1, 0 }, { 0, 0 }, { 1, 0 }, { 0, 0 }, { 2, 0 }, { 2, 0 }, { 1, 0 }, { 0, 0 }, { 1, 0 }, { 0, 0 }, { 0, 0 }, { 1, 0 } }
        },
        {
            3, 12, { { 0, 0 }, { 1, 0 }, { 1, 0 }, { 1, 1 }, { 1, 1 }, { 1, 1 }, { 0, 1 }, { 2, 2 }, { 2, 2 }, { 1, 1 }, { 2, 2 }, { 1, 1 } }
        },
    };

    // 防抖与节流
    struct DbnNOp { int kind; int time; int expected; };
    struct DbnNCase { int delay; int opCount; DbnNOp ops[14]; };
    inline constexpr DbnNCase DbnNCases[] = {
        {
            200, 10, { { 0, 1407, 0 }, { 0, 275, 0 }, { 0, 1491, 1 }, { 0, 520, 0 }, { 0, 1066, 1 }, { 0, 1543, 1 }, { 0, 1871, 1 }, { 1, 0, 1 }, { 0, 932, 0 }, { 0, 154, 0 } }
        },
        {
            200, 10, { { 0, 776, 0 }, { 0, 456, 0 }, { 0, 849, 1 }, { 0, 254, 0 }, { 0, 1296, 1 }, { 0, 1006, 0 }, { 0, 1502, 1 }, { 1, 936, 1 }, { 0, 1453, 0 }, { 0, 1435, 0 } }
        },
    };

}  // namespace ASL::Test
