// ============================================================================
//  第 209 轮：单模式字符串匹配（放本体）
//  oracle：tools/round209_oracle.py
//  编写期抓出两个真 bug：Rabin-Karp 的 power 多乘一次 Base（算成 Base^m，
//  应为 Base^(m-1)）；Z[0] 约定与 oracle 不一致。
//  本轮按约定收敛：KMP / Rabin-Karp / BMH 留在核心 StringMatching；
//  Z 函数与回文直接复用核心已有的 ZAlgorithm / Manacher，不再重复实现。
// ============================================================================
#include "../ASL/Algorithms/StringMatching.h"
#include "../ASL/Algorithms/ZAlgorithm.h"
#include "../ASL/Algorithms/Manacher.h"

void TestRound209()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using S = Algorithms::StringMatching;

    CHECK_SECTION("本体209 / KMP");
    for (const auto& c : KmpVCases)
    {
        CHECK(S::KmpSearch(StringView(c.text), StringView(c.pattern)) == c.expected);
    }

    CHECK_SECTION("本体209 / Rabin-Karp");
    for (const auto& c : RkVCases)
    {
        CHECK(S::RabinKarpSearch(StringView(c.text), StringView(c.pattern)) == c.expected);
    }

    CHECK_SECTION("本体209 / Boyer-Moore-Horspool");
    for (const auto& c : KmpVCases)
    {
        CHECK(S::BoyerMooreHorspoolSearch(StringView(c.text), StringView(c.pattern)) == c.expected);
    }
    // 坏字符表跨步：模式首字符重复时也不能跳过合法起点
    CHECK(S::BoyerMooreHorspoolSearch(StringView("aaaaab"), StringView("aab")) == 3);
    CHECK(S::BoyerMooreHorspoolSearch(StringView("abc"), StringView("abcd")) == -1);

    CHECK_SECTION("本体209 / 前缀函数（公共接口）");
    {
        // "ababaca" 的 pi = {0,0,1,2,3,0,1}
        SizeType prefix[8] = {0};
        S::PrefixFunction(StringView("ababaca"), prefix);
        const SizeType expected[7] = {0, 0, 1, 2, 3, 0, 1};
        for (int i = 0; i < 7; ++i) { CHECK(prefix[i] == expected[i]); }
        prefix[0] = 9;
        S::PrefixFunction(StringView(""), prefix);   // 空串不写输出
        CHECK(prefix[0] == 9);
    }

    CHECK_SECTION("本体209 / Z 函数（复用 ZAlgorithm）");
    for (const auto& c : ZfVCases)
    {
        Collections::List<SizeType> z;
        Algorithms::ZAlgorithm::Compute(String(c.text), z);
        for (int i = 0; i < 10 && i < static_cast<int>(z.Count()); ++i)
        {
            CHECK(static_cast<int>(z[static_cast<SizeType>(i)]) == c.z[i]);
        }
    }

    CHECK_SECTION("本体209 / 最长回文（复用 Manacher）");
    for (const auto& c : ManchVCases)
    {
        const auto result = Algorithms::Manacher::Longest(String(c.text));
        CHECK(static_cast<int>(result.Length) == c.expected);
    }

    CHECK_SECTION("本体209 / KMP 长模式（堆前缀表路径）");
    {
        char text[360];
        char pattern[200];
        for (int i = 0; i < 160; ++i) { text[i] = 'y'; }
        for (int i = 0; i < 200; ++i) { pattern[i] = 'x'; }
        for (int i = 0; i < 200; ++i) { text[160 + i] = 'x'; }
        const StringView textView(text, 360);
        const StringView patternView(pattern, 200);
        // 模式长度 200 > 128，走堆前缀表分支。
        CHECK(S::KmpSearch(textView, patternView) == 160);
        pattern[199] = 'z';
        CHECK(S::KmpSearch(textView, patternView) == -1);
        CHECK(S::KmpSearch(patternView, StringView(pattern, 0)) == 0);
    }
}
