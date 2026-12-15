// ============================================================================
//  第 173 批：字符串索引 + 图算法（8 模块）
//  oracle：tools/round173_oracle.py
//  编写期抓出两个真 bug：
//  * RadixTree::LongestPrefix 用"单段长度"而非"累计长度"，已插入键返回 4 而非 7；
//  * GomoryHuTree 的 Gusfield 修正漏了父子交换（parents[t]=i），树结构错误。
//  另修 oracle：Gomory-Hu 的 cuts[i] 并不等于 mincut(0,i)，改为验证
//  "树上路径最小边权 == 原图两点最小割"这一核心性质。
// ============================================================================
#include "../ASL/Algorithms/TernarySearchTree.h"
#include "../ASL/Algorithms/RadixTree.h"
#include "../ASL/Algorithms/StronglyConnectedComponents.h"
#include "../ASL/Algorithms/MaximalClique.h"
#include "../ASL/Algorithms/BipartiteMatching.h"
#include "../ASL/Algorithms/GlobalMinCut.h"
#include "../ASL/Algorithms/GomoryHuTree.h"

#include <algorithm>
#include <vector>

void TestRound173()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 三叉搜索树
    {
        CHECK_SECTION("算法173 / 三叉搜索树");
        for (const auto& c : TstNCases)
        {
            Algorithms::TernarySearchTree tree;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { tree.Insert(StringView(op.key)); }
                else if (op.kind == 1) { got = tree.Contains(StringView(op.key)) ? 1 : 0; }
                else { got = static_cast<Int32>(tree.PrefixCount(StringView(op.key))); }
                CHECK(got == op.expected);
            }
        }
    }

    // 2) 基数树
    {
        CHECK_SECTION("算法173 / 基数树");
        for (const auto& c : RdxNCases)
        {
            Algorithms::RadixTree tree;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { tree.Insert(StringView(op.key)); }
                else if (op.kind == 1) { got = tree.Contains(StringView(op.key)) ? 1 : 0; }
                else { got = static_cast<Int32>(tree.LongestPrefix(StringView(op.key))); }
                CHECK(got == op.expected);
            }
        }
    }

    // 3) Tarjan SCC
    {
        CHECK_SECTION("算法173 / Tarjan 强连通分量");
        for (const auto& c : SccTCases)
        {
            std::vector<SizeType> from(c.from, c.from + c.edgeCount);
            std::vector<SizeType> to(c.to, c.to + c.edgeCount);
            const auto component = Algorithms::StronglyConnectedComponents::Tarjan(
                static_cast<SizeType>(c.n), from.data(), to.data(), from.size());
            CHECK(static_cast<int>(Algorithms::StronglyConnectedComponents::CountComponents(component))
                  == c.componentCount);
            for (int i = 0; i < c.n; ++i) { CHECK(component[i] == c.componentOf[i]); }
        }
    }

    // 4) Kosaraju SCC（与 Tarjan 同划分）
    {
        CHECK_SECTION("算法173 / Kosaraju 强连通分量");
        for (const auto& c : KosNCases)
        {
            std::vector<SizeType> from(c.from, c.from + c.edgeCount);
            std::vector<SizeType> to(c.to, c.to + c.edgeCount);
            const auto component = Algorithms::StronglyConnectedComponents::Kosaraju(
                static_cast<SizeType>(c.n), from.data(), to.data(), from.size());
            CHECK(static_cast<int>(Algorithms::StronglyConnectedComponents::CountComponents(component))
                  == c.componentCount);
        }
    }

    // 5) 极大团
    {
        CHECK_SECTION("算法173 / Bron-Kerbosch 最大团");
        for (const auto& c : BkClCases)
        {
            std::vector<SizeType> from(c.from, c.from + c.edgeCount);
            std::vector<SizeType> to(c.to, c.to + c.edgeCount);
            SizeType maximum = 0;
            SizeType count = 0;
            Algorithms::MaximalClique::Run(static_cast<SizeType>(c.n), from.data(), to.data(),
                                           from.size(), maximum, count);
            CHECK(static_cast<int>(maximum) == c.maxCliqueCount);
        }
        std::vector<SizeType> triangleFrom = {0, 1, 2};
        std::vector<SizeType> triangleTo = {1, 2, 0};
        SizeType maximum = 0;
        SizeType count = 0;
        Algorithms::MaximalClique::Run(3, triangleFrom.data(), triangleTo.data(), 3, maximum, count);
        CHECK(maximum == 3);
    }

    // 6) 二分图最大匹配
    {
        CHECK_SECTION("算法173 / 二分图最大匹配");
        for (const auto& c : BmMCases)
        {
            std::vector<SizeType> from(c.from, c.from + c.edgeCount);
            std::vector<SizeType> to(c.to, c.to + c.edgeCount);
            const SizeType matching = Algorithms::BipartiteMatching::MaximumMatching(
                static_cast<SizeType>(c.leftCount), static_cast<SizeType>(c.rightCount),
                from.data(), to.data(), from.size());
            CHECK(static_cast<int>(matching) == c.maxMatching);
        }
    }

    // 7) 全局最小割
    {
        CHECK_SECTION("算法173 / Stoer-Wagner 全局最小割");
        for (const auto& c : SwCutCases)
        {
            std::vector<SizeType> from(c.u, c.u + c.edgeCount);
            std::vector<SizeType> to(c.v, c.v + c.edgeCount);
            std::vector<Int64> weight(c.w, c.w + c.edgeCount);
            const Int64 cut = Algorithms::GlobalMinCut::MinimumCut(
                static_cast<SizeType>(c.n), from.data(), to.data(), weight.data(), from.size());
            CHECK(static_cast<int>(cut) == c.minCut);
        }
    }

    // 8) Gomory-Hu 树：验证"树上路径最小边权 == 原图两点最小割"
    {
        CHECK_SECTION("算法173 / Gomory-Hu 树性质");
        for (const auto& c : GhTCases)
        {
            std::vector<SizeType> from(c.u, c.u + c.edgeCount);
            std::vector<SizeType> to(c.v, c.v + c.edgeCount);
            std::vector<Int64> weight(c.w, c.w + c.edgeCount);
            std::vector<SizeType> parents;
            std::vector<Int64> cuts;
            Algorithms::GomoryHuTree::Build(static_cast<SizeType>(c.n), from.data(), to.data(),
                                            weight.data(), from.size(), parents, cuts);
            for (int k = 0; k < c.pairCount; ++k)
            {
                const int a = c.pairA[k];
                const int b = c.pairB[k];
                std::vector<int> pathA;
                for (int x = a; ; x = static_cast<int>(parents[x]))
                {
                    pathA.push_back(x);
                    if (parents[x] == static_cast<SizeType>(-1)) { break; }
                }
                std::vector<int> pathB;
                for (int y = b; ; y = static_cast<int>(parents[y]))
                {
                    pathB.push_back(y);
                    if (parents[y] == static_cast<SizeType>(-1)) { break; }
                }
                int lca = -1;
                for (const int p : pathA)
                {
                    bool found = false;
                    for (const int q : pathB) { if (p == q) { found = true; break; } }
                    if (found) { lca = p; break; }
                }
                Int64 best = static_cast<Int64>(1) << 60;
                for (int x = a; x != lca; x = static_cast<int>(parents[x]))
                {
                    best = (std::min)(best, cuts[x]);
                }
                for (int y = b; y != lca; y = static_cast<int>(parents[y]))
                {
                    best = (std::min)(best, cuts[y]);
                }
                CHECK(best == c.pairCut[k]);
            }
        }
    }
}
