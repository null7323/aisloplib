// 由 tools/round208_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // Trie
    struct TrieNOp { int kind; const char* key; int expected; };
    struct TrieVCase { int opCount; TrieNOp ops[18]; };
    inline constexpr TrieVCase TrieVCases[] = {
        {
            14, { { 0, "bat", 0 }, { 0, "banana", 0 }, { 0, "car", 0 }, { 2, "banana", 1 }, { 0, "banana", 0 }, { 0, "app", 0 }, { 2, "bat", 1 }, { 0, "cat", 0 }, { 1, "banana", 1 }, { 0, "app", 0 }, { 2, "banana", 1 }, { 2, "app", 1 }, { 2, "car", 1 }, { 1, "car", 1 } }
        },
        {
            14, { { 2, "car", 0 }, { 2, "banana", 0 }, { 1, "bat", 0 }, { 1, "cat", 0 }, { 0, "apple", 0 }, { 1, "app", 0 }, { 0, "apple", 0 }, { 0, "banana", 0 }, { 0, "app", 0 }, { 1, "banana", 1 }, { 0, "apple", 0 }, { 0, "app", 0 }, { 2, "car", 0 }, { 1, "apple", 1 } }
        },
    };

    // 并查集
    struct DsuNOp { int kind; int a; int b; int expected; };
    struct DsuVCase { int count; int opCount; DsuNOp ops[16]; };
    inline constexpr DsuVCase DsuVCases[] = {
        {
            6, 14, { { 2, 0, 0, 6 }, { 0, 4, 4, 0 }, { 0, 2, 0, 0 }, { 0, 3, 3, 0 }, { 0, 5, 2, 0 }, { 1, 4, 2, 0 }, { 1, 4, 3, 0 }, { 1, 2, 2, 1 }, { 0, 5, 5, 0 }, { 2, 0, 0, 4 }, { 0, 4, 4, 0 }, { 0, 4, 2, 0 }, { 2, 0, 0, 3 }, { 1, 0, 3, 0 } }
        },
        {
            6, 14, { { 2, 0, 0, 6 }, { 0, 5, 1, 0 }, { 1, 5, 4, 0 }, { 2, 0, 0, 5 }, { 0, 0, 0, 0 }, { 2, 0, 0, 5 }, { 0, 4, 1, 0 }, { 1, 4, 0, 0 }, { 0, 2, 4, 0 }, { 0, 1, 5, 0 }, { 0, 3, 2, 0 }, { 0, 0, 4, 0 }, { 0, 3, 4, 0 }, { 0, 3, 3, 0 } }
        },
    };

    // 时间戳 KV
    struct TkNOp { int kind; int key; int value; int time; int expected; };
    struct TkVCase { int opCount; TkNOp ops[16]; };
    inline constexpr TkVCase TkVCases[] = {
        {
            12, { { 0, 1, 17, 3, 0 }, { 0, 4, 15, 5, 0 }, { 0, 1, 11, 6, 0 }, { 0, 1, 3, 4, 0 }, { 0, 2, 4, 6, 0 }, { 0, 3, 5, 1, 0 }, { 0, 4, 15, 1, 0 }, { 1, 1, 0, 0, -1 }, { 0, 1, 22, 5, 0 }, { 0, 1, 6, 0, 0 }, { 0, 1, 34, 0, 0 }, { 0, 1, 42, 8, 0 } }
        },
        {
            12, { { 1, 1, 0, 10, -1 }, { 0, 1, 5, 1, 0 }, { 0, 2, 15, 8, 0 }, { 1, 3, 0, 5, -1 }, { 0, 3, 13, 9, 0 }, { 0, 2, 16, 6, 0 }, { 0, 1, 50, 10, 0 }, { 1, 3, 0, 10, 13 }, { 1, 3, 0, 7, -1 }, { 1, 4, 0, 3, -1 }, { 0, 2, 19, 0, 0 }, { 1, 2, 0, 0, 19 } }
        },
    };

    // 随机集合
    struct RsNOp { int kind; int value; int expected; };
    struct RandSetVCase { long long seed; int opCount; RsNOp ops[14]; };
    inline constexpr RandSetVCase RandSetVCases[] = {
        {
            2082026LL, 12, { { 2, 0, -1 }, { 0, 7, 0 }, { 0, 4, 0 }, { 1, 3, 0 }, { 1, 6, 0 }, { 2, 0, 4 }, { 2, 0, 4 }, { 0, 13, 0 }, { 2, 0, 7 }, { 0, 5, 0 }, { 0, 19, 0 }, { 0, 4, 0 } }
        },
        {
            2082027LL, 12, { { 0, 8, 0 }, { 1, 2, 0 }, { 1, 1, 0 }, { 0, 1, 0 }, { 0, 7, 0 }, { 1, 20, 0 }, { 0, 8, 0 }, { 2, 0, 8 }, { 2, 0, 7 }, { 1, 3, 0 }, { 2, 0, 8 }, { 0, 10, 0 } }
        },
    };

    // 有序集合
    struct SsNOp { int kind; int value; int expected; };
    struct SortedVCase { int opCount; SsNOp ops[16]; };
    inline constexpr SortedVCase SortedVCases[] = {
        {
            14, { { 0, 27, 0 }, { 1, 15, 0 }, { 0, 13, 0 }, { 1, 4, 0 }, { 0, 27, 0 }, { 1, 20, 0 }, { 0, 1, 0 }, { 0, 28, 0 }, { 1, 14, 0 }, { 0, 27, 0 }, { 1, 15, 0 }, { 0, 30, 0 }, { 1, 16, 0 }, { 1, 17, 0 } }
        },
        {
            14, { { 0, 2, 0 }, { 0, 6, 0 }, { 1, 27, 0 }, { 0, 15, 0 }, { 2, 18, -1 }, { 0, 3, 0 }, { 1, 16, 0 }, { 1, 1, 0 }, { 0, 6, 0 }, { 0, 3, 0 }, { 0, 3, 0 }, { 0, 16, 0 }, { 0, 23, 0 }, { 0, 17, 0 } }
        },
    };

}  // namespace ASL::Test
