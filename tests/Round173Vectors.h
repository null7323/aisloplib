// 由 tools/round173_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 三叉搜索树
    struct TstNOp { int kind; const char* key; int expected; };
    struct TstNCase { int opCount; TstNOp ops[16]; };
    inline constexpr TstNCase TstNCases[] = {
        {
            12, { { 0, "cat", 0 }, { 0, "dog", 0 }, { 2, "dog", 1 }, { 2, "card", 0 }, { 2, "a", 0 }, { 1, "do", 0 }, { 2, "card", 0 }, { 0, "car", 0 }, { 1, "a", 0 }, { 0, "cat", 0 }, { 1, "car", 1 }, { 0, "a", 0 } }
        },
        {
            12, { { 2, "a", 0 }, { 1, "card", 0 }, { 0, "dog", 0 }, { 1, "a", 0 }, { 0, "card", 0 }, { 0, "do", 0 }, { 0, "abc", 0 }, { 1, "abc", 1 }, { 2, "ab", 1 }, { 0, "dog", 0 }, { 0, "ab", 0 }, { 0, "card", 0 } }
        },
    };

    // 基数树
    struct RdxNOp { int kind; const char* key; int expected; };
    struct RdxNCase { int opCount; RdxNOp ops[14]; };
    inline constexpr RdxNCase RdxNCases[] = {
        {
            10, { { 0, "romane", 0 }, { 0, "romulus", 0 }, { 1, "romanus", 0 }, { 0, "rubens", 0 }, { 0, "rubicon", 0 }, { 0, "romanus", 0 }, { 0, "rubicon", 0 }, { 2, "rubicon", 7 }, { 0, "romanus", 0 }, { 0, "romane", 0 } }
        },
        {
            10, { { 1, "ruber", 0 }, { 2, "ruber", 0 }, { 0, "romane", 0 }, { 0, "rubicundus", 0 }, { 0, "romulus", 0 }, { 0, "rubicon", 0 }, { 0, "ruber", 0 }, { 0, "rubicon", 0 }, { 0, "romulus", 0 }, { 0, "romane", 0 } }
        },
    };

    // Tarjan 强连通分量
    struct SccTCase { int n; int edgeCount; int from[14]; int to[14]; int componentCount; int componentOf[6]; };
    inline constexpr SccTCase SccTCases[] = {
        {
            6, 8, { 2, 1, 1, 5, 1, 3, 1, 4, 0, 0, 0, 0, 0, 0 }, { 0, 3, 5, 2, 3, 4, 5, 1, 0, 0, 0, 0, 0, 0 }, 4, { 0, 3, 1, 3, 3, 2 }
        },
        {
            6, 7, { 2, 5, 4, 5, 2, 4, 5, 0, 0, 0, 0, 0, 0, 0 }, { 4, 2, 5, 1, 4, 0, 3, 0, 0, 0, 0, 0, 0, 0 }, 4, { 0, 1, 3, 2, 3, 3 }
        },
        {
            6, 7, { 2, 4, 3, 0, 4, 3, 2, 0, 0, 0, 0, 0, 0, 0 }, { 3, 1, 5, 3, 1, 5, 5, 0, 0, 0, 0, 0, 0, 0 }, 6, { 2, 3, 4, 1, 5, 0 }
        },
    };

    // Kosaraju 强连通分量
    struct KosNCase { int n; int edgeCount; int from[14]; int to[14]; int componentCount; };
    inline constexpr KosNCase KosNCases[] = {
        {
            6, 6, { 4, 3, 5, 3, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 0, 2, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 5
        },
        {
            6, 7, { 4, 1, 1, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 4, 4, 3, 5, 5, 2, 0, 0, 0, 0, 0, 0, 0 }, 6
        },
        {
            6, 8, { 2, 4, 1, 0, 0, 4, 5, 1, 0, 0, 0, 0, 0, 0 }, { 1, 5, 5, 2, 5, 1, 4, 5, 0, 0, 0, 0, 0, 0 }, 4
        },
    };

    // Bron-Kerbosch 极大团
    struct BkClCase { int n; int edgeCount; int from[16]; int to[16]; int maxCliqueCount; };
    inline constexpr BkClCase BkClCases[] = {
        {
            6, 7, { 0, 0, 1, 2, 2, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 2, 3, 2, 4, 5, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2
        },
        {
            6, 7, { 0, 0, 0, 1, 1, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 2, 5, 2, 3, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 3
        },
        {
            6, 4, { 0, 1, 1, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 4, 3, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2
        },
    };

    // 二分图最大匹配
    struct BmMCase { int leftCount; int rightCount; int edgeCount; int from[16]; int to[16]; int maxMatching; };
    inline constexpr BmMCase BmMCases[] = {
        {
            3, 3, 5, { 0, 1, 1, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 2, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 3
        },
        {
            3, 3, 5, { 0, 1, 1, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 1, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 3
        },
        {
            3, 3, 6, { 0, 0, 0, 1, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 1, 2, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 3
        },
    };

    // Stoer-Wagner 全局最小割
    struct SwCutCase { int n; int edgeCount; int u[12]; int v[12]; int w[12]; int minCut; };
    inline constexpr SwCutCase SwCutCases[] = {
        {
            4, 4, { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 2, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0 }, { 3, 1, 1, 3, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
        {
            4, 6, { 0, 0, 0, 1, 1, 2, 0, 0, 0, 0, 0, 0 }, { 1, 2, 3, 2, 3, 3, 0, 0, 0, 0, 0, 0 }, { 2, 4, 4, 4, 3, 5, 0, 0, 0, 0, 0, 0 }, 9
        },
    };

    // Gomory-Hu 树：点对最小割矩阵
    struct GhTCase { int n; int edgeCount; int u[12]; int v[12]; int w[12]; int pairCount; int pairA[8]; int pairB[8]; int pairCut[8]; };
    inline constexpr GhTCase GhTCases[] = {
        {
            4, 5, { 0, 0, 1, 1, 2, 0, 0, 0, 0, 0, 0, 0 }, { 1, 2, 2, 3, 3, 0, 0, 0, 0, 0, 0, 0 }, { 1, 3, 2, 1, 3, 0, 0, 0, 0, 0, 0, 0 }, 6, { 0, 0, 0, 1, 1, 2, 0, 0 }, { 1, 2, 3, 2, 3, 3, 0, 0 }, { 4, 4, 4, 4, 4, 4, 0, 0 }
        },
        {
            4, 4, { 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 2, 3, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0 }, { 6, 2, 1, 5, 0, 0, 0, 0, 0, 0, 0, 0 }, 6, { 0, 0, 0, 1, 1, 2, 0, 0 }, { 1, 2, 3, 2, 3, 3, 0, 0 }, { 3, 7, 3, 3, 6, 3, 0, 0 }
        },
    };

}  // namespace ASL::Test
