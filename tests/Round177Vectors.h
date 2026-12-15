// 由 tools/round177_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 蓄水池抽样
    struct RsvNOp { int kind; int value; int expected; };
    struct RsvNCase { int reservoirSize; long long seed; int opCount; RsvNOp ops[24]; };
    inline constexpr RsvNCase RsvNCases[] = {
        {
            3, 1772026LL, 21, { { 0, 94, 0 }, { 0, 88, 0 }, { 0, 63, 0 }, { 0, 30, 0 }, { 0, 44, 0 }, { 0, 83, 0 }, { 0, 55, 0 }, { 0, 4, 0 }, { 0, 42, 0 }, { 0, 17, 0 }, { 0, 87, 0 }, { 0, 27, 0 }, { 0, 16, 0 }, { 0, 54, 0 }, { 0, 15, 0 }, { 0, 59, 0 }, { 0, 37, 0 }, { 0, 77, 0 }, { 0, 11, 0 }, { 0, 35, 0 }, { 1, 0, 148 } }
        },
        {
            3, 1772027LL, 21, { { 0, 6, 0 }, { 0, 1, 0 }, { 0, 85, 0 }, { 0, 63, 0 }, { 0, 72, 0 }, { 0, 78, 0 }, { 0, 30, 0 }, { 0, 36, 0 }, { 0, 39, 0 }, { 0, 74, 0 }, { 0, 87, 0 }, { 0, 25, 0 }, { 0, 43, 0 }, { 0, 72, 0 }, { 0, 34, 0 }, { 0, 82, 0 }, { 0, 90, 0 }, { 0, 33, 0 }, { 0, 47, 0 }, { 0, 73, 0 }, { 1, 0, 197 } }
        },
    };

    // 一致性哈希
    struct ChRVCase { int nodeCount; int vnodeCount; int keyCount; int keys[8]; int expected[8]; };
    inline constexpr ChRVCase ChRVCases[] = {
        {
            3, 50, 5, { 10, 20, 30, 40, 50, 0,0,0 }, { 1, 1, 2, 1, 1, 0,0,0 }
        },
        {
            3, 50, 5, { 10, 20, 30, 40, 50, 0,0,0 }, { 1, 1, 2, 1, 1, 0,0,0 }
        },
    };

    // Rendezvous 哈希
    struct RvHVCase { int nodeCount; int keyCount; int keys[8]; int expected[8]; };
    inline constexpr RvHVCase RvHVCases[] = {
        {
            3, 4, { 7, 14, 21, 28, 0,0,0,0 }, { 2, 3, 2, 3, 0,0,0,0 }
        },
        {
            3, 4, { 7, 14, 21, 28, 0,0,0,0 }, { 2, 3, 2, 3, 0,0,0,0 }
        },
    };

    // TTL LRU 缓存
    struct TcNOp { int kind; int key; int value; int time; int expected; };
    struct TcNCase { int capacity; int ttl; int opCount; TcNOp ops[20]; };
    inline constexpr TcNCase TcNCases[] = {
        {
            2, 5, 16, { { 0, 3, 95, 14, 0 }, { 1, 4, 0, 17, -1 }, { 1, 2, 0, 0, -1 }, { 0, 2, 91, 8, 0 }, { 1, 4, 0, 11, -1 }, { 1, 1, 0, 2, -1 }, { 1, 2, 0, 17, -1 }, { 1, 3, 0, 5, 95 }, { 1, 4, 0, 6, -1 }, { 0, 4, 84, 16, 0 }, { 1, 2, 0, 19, -1 }, { 0, 2, 16, 20, 0 }, { 0, 1, 33, 3, 0 }, { 1, 3, 0, 2, -1 }, { 0, 4, 24, 6, 0 }, { 1, 4, 0, 12, -1 } }
        },
        {
            2, 5, 16, { { 0, 3, 33, 11, 0 }, { 0, 1, 12, 6, 0 }, { 1, 4, 0, 20, -1 }, { 0, 3, 17, 2, 0 }, { 1, 5, 0, 8, -1 }, { 0, 4, 84, 0, 0 }, { 1, 2, 0, 18, -1 }, { 1, 4, 0, 6, -1 }, { 1, 5, 0, 14, -1 }, { 1, 4, 0, 13, -1 }, { 1, 4, 0, 12, -1 }, { 1, 2, 0, 11, -1 }, { 1, 1, 0, 13, -1 }, { 1, 2, 0, 16, -1 }, { 0, 3, 6, 14, 0 }, { 1, 2, 0, 19, -1 } }
        },
    };

    // MinHash Jaccard
    struct MhVCase { int setASize; int setBSize; int setA[8]; int setB[8]; int exactIntersection; };
    inline constexpr MhVCase MhVCases[] = {
        {
            5, 5, { 2, 3, 4, 13, 17, 0, 0, 0 }, { 4, 6, 9, 12, 18, 0, 0, 0 }, 1
        },
        {
            5, 5, { 1, 4, 13, 17, 19, 0, 0, 0 }, { 3, 6, 11, 16, 19, 0, 0, 0 }, 1
        },
    };

    // HyperLogLog 估计
    struct HllVCase { int count; int values[16]; int registerBits; int expectedEstimate; };
    inline constexpr HllVCase HllVCases[] = {
        {
            12, { 880, 270, 889, 681, 987, 852, 418, 117, 319, 554, 997, 961, 0,0,0,0 }, 4, 20
        },
        {
            12, { 663, 674, 969, 610, 473, 94, 281, 714, 777, 634, 111, 101, 0,0,0,0 }, 4, 17
        },
    };

}  // namespace ASL::Test
