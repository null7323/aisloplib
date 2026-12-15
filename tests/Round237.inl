// ============================================================================
//  第 237 轮：树链剖分 / 滑动窗口进阶 / 博弈（3 文件 / 10 能力）
//  oracle：tools/round237_oracle.py（逐节点路径爬升 / 暴力窗口 / 区间递归）
//  树链剖分为本体设施；滑动窗口与博弈是 Extension 题面求解。
// ============================================================================
#include "../ASL/Algorithms/HeavyLightDecomposition.h"
#include "../Extension/Algorithms/SlidingWindowClassicsII.h"
#include "../Extension/Algorithms/GameTheoryClassics.h"

void TestRound237()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Algorithms::HeavyLightDecomposition;
    using Algorithms::SlidingWindowClassicsII;
    using Algorithms::GameTheoryClassics;

    CHECK_SECTION("核心237 / 树链剖分");
    for (const auto& c : Round237HldCases)
    {
        UInt32 parent[16] = {};
        Int64 weights[16] = {};
        for (UInt32 i = 0; i < c.Count && i < 16; ++i)
        {
            parent[i] = c.Parent[i];
            weights[i] = c.Weights[i];
        }
        const Int64* weightPointer = (c.Count == 0) ? nullptr : weights;
        HeavyLightDecomposition hld;
        const bool built = hld.Build((c.Count == 0) ? nullptr : parent,
                                     weightPointer, c.Count);
        CHECK(built == (c.BuildOk != 0));
        if (!built)
        {
            CHECK(hld.Count() == 0);
            continue;
        }
        CHECK(hld.Count() == c.Count);
        for (UInt32 i = 0; i < c.OpCount && i < 16; ++i)
        {
            const UInt32 a = c.OpA[i];
            const Int64 b = c.OpB[i];
            if (c.OpType[i] == 0)
            {
                CHECK(hld.Update(a, b));
            }
            else
            {
                Int64 sum = 0;
                bool ok = false;
                if (c.OpType[i] == 1)
                {
                    ok = hld.SubtreeSum(a, sum);
                }
                else
                {
                    ok = hld.PathSum(a, b >= 0 ? static_cast<UInt32>(b) : 0u, sum);
                }
                CHECK(ok == (c.ExpectedOk[i] != 0));
                if (ok)
                {
                    CHECK(sum == c.Expected[i]);
                }
            }
        }
    }
    {
        HeavyLightDecomposition hld;
        CHECK(!hld.Build(nullptr, nullptr, 3));
        CHECK(!hld.Build(nullptr, nullptr, 0));
        Int64 sum = 0;
        CHECK(!hld.Update(0, 1));
        CHECK(!hld.SubtreeSum(0, sum));
        CHECK(!hld.PathSum(0, 0, sum));

        const UInt32 pair[2] = {0, 0};
        const Int64 values[2] = {3, 4};
        CHECK(hld.Build(pair, values, 2));
        CHECK(hld.Depth(0) == 0 && hld.Depth(1) == 1);
        CHECK(hld.Depth(2) == ~static_cast<SizeType>(0));
        CHECK(hld.PathSum(0, 1, sum) && sum == 7);
        CHECK(hld.SubtreeSum(0, sum) && sum == 7);
        CHECK(hld.Update(1, 6));
        CHECK(hld.PathSum(0, 1, sum) && sum == 13);
        CHECK(!hld.Update(2, 1));
    }

    CHECK_SECTION("扩展237 / 最长无重复子串");
    for (const auto& c : Round237UniqueCases)
    {
        CHECK(SlidingWindowClassicsII::LongestUniqueSubstring(StringView(c.Text))
              == c.Expected);
    }

    CHECK_SECTION("扩展237 / 字符串排列包含");
    for (const auto& c : Round237PermCases)
    {
        CHECK(SlidingWindowClassicsII::ContainsPermutation(
                  StringView(c.Text), StringView(c.Pattern)) == (c.Expected != 0));
    }

    CHECK_SECTION("扩展237 / 最多翻 k 个零");
    for (const auto& c : Round237OnesCases)
    {
        Int32 bits[16] = {};
        for (UInt32 i = 0; i < c.Count && i < 16; ++i)
        {
            bits[i] = c.Bits[i];
        }
        CHECK(SlidingWindowClassicsII::LongestOnesWithKFlips(
                  bits, c.Count, c.K) == c.Expected);
    }
    {
        CHECK(SlidingWindowClassicsII::LongestOnesWithKFlips(nullptr, 3, 1) == 0);
        CHECK(SlidingWindowClassicsII::LongestUniqueSubstring(StringView("")) == 0);
        CHECK(SlidingWindowClassicsII::ContainsPermutation(StringView(""), StringView("")));
    }

    CHECK_SECTION("扩展237 / Nim 与石子游戏");
    for (const auto& c : Round237NimCases)
    {
        UInt64 piles[16] = {};
        for (UInt32 i = 0; i < c.Count && i < 16; ++i)
        {
            piles[i] = c.Piles[i];
        }
        CHECK(GameTheoryClassics::NimWins(c.Count == 0 ? nullptr : piles, c.Count)
              == (c.Expected != 0));
    }
    for (const auto& c : Round237StoneCases)
    {
        Int64 piles[16] = {};
        for (UInt32 i = 0; i < c.Count && i < 16; ++i)
        {
            piles[i] = c.Piles[i];
        }
        CHECK(GameTheoryClassics::StoneGameFirstWins(c.Count == 0 ? nullptr : piles,
                                                     c.Count) == (c.Expected != 0));
    }
    {
        CHECK(!GameTheoryClassics::NimWins(nullptr, 3));
        CHECK(!GameTheoryClassics::NimWins(nullptr, 0));
        CHECK(!GameTheoryClassics::StoneGameFirstWins(nullptr, 4));
        const Int64 odd[3] = {1, 2, 3};
        CHECK(!GameTheoryClassics::StoneGameFirstWins(odd, 3));
        const Int64 one[1] = {9};
        CHECK(!GameTheoryClassics::StoneGameFirstWins(one, 1));
    }
}
