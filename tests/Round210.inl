// ============================================================================
//  第 210 轮：滑动窗口（1 文件 / 5 能力，放 Extension）
//  oracle：tools/round210_oracle.py
//  编写期抓出 bug：最小覆盖子串的 need 用 SizeType 时 --need 下溢成 SIZE_MAX，
//  窗口收缩条件 need<0 永远为假 → 已改 Int32（与第194轮同类坑）。
// ============================================================================
#include "../Extension/Algorithms/SlidingWindowClassics.h"

void TestRound210()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using W = Algorithms::SlidingWindowClassics;

    CHECK_SECTION("扩展210 / 最长无重复子串");
    for (const auto& c : UqVCases)
    {
        CHECK(static_cast<int>(W::LongestUniqueSubstring(StringView(c.text))) == c.expected);
    }

    CHECK_SECTION("扩展210 / 最小覆盖子串");
    for (const auto& c : WinCovVCases)
    {
        CHECK(W::MinimumWindowSubstring(StringView(c.text), StringView(c.pattern)) == c.expected);
    }

    CHECK_SECTION("扩展210 / 字母异位词索引");
    for (const auto& c : AnagVCases)
    {
        SizeType indices[16] = {0};
        const SizeType count = W::FindAnagramIndices(
            StringView(c.text), StringView(c.pattern), indices);
        CHECK(static_cast<int>(count) == c.count);
        for (int i = 0; i < c.count; ++i)
        {
            CHECK(indices[i] == static_cast<SizeType>(c.indices[i]));
        }
    }

    CHECK_SECTION("扩展210 / K 个不同字符");
    for (const auto& c : KdVCases)
    {
        CHECK(static_cast<int>(W::LongestWithKDistinct(
            StringView(c.text), static_cast<SizeType>(c.k))) == c.expected);
    }

    CHECK_SECTION("扩展210 / 水果篮");
    for (const auto& c : FruitVCases)
    {
        CHECK(static_cast<int>(W::FruitBaskets(c.fruits, static_cast<SizeType>(c.count))) == c.expected);
    }
}
