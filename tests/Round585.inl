// ============================================================================
//  第 585 批：LevenshteinAutomaton 编辑距离自动机
//  oracle：整串匹配与距离、阈值边界、近似子串包含、邻域枚举与上限、
//          空模式与 k=0 退化情形。
// ============================================================================
#include "../ASL/Algorithms/LevenshteinAutomaton.h"

static void TestRound585()
{
    using namespace ASL;
    using namespace ASL::Algorithms;

    CHECK_SECTION("自动机585 / 整串匹配与距离");
    {
        LevenshteinAutomaton automaton(StringView("kitten"), 1);
        CHECK(automaton.Pattern() == String("kitten"));
        CHECK(automaton.MaxDistance() == 1);
        CHECK(automaton.MatchDistance(StringView("kitten")) == 0);
        CHECK(automaton.MatchDistance(StringView("sitten")) == 1);
        CHECK(automaton.MatchDistance(StringView("kittens")) == 1);
        CHECK(automaton.MatchDistance(StringView("kitte")) == 1);
        CHECK(automaton.MatchDistance(StringView("kittn")) == 1);
        CHECK(automaton.MatchDistance(StringView("kittenx")) == 1);
        CHECK(automaton.MatchDistance(StringView("sittin")) == -1);
        CHECK(automaton.MatchDistance(StringView("kit")) == -1);
        CHECK(automaton.MatchDistance(StringView("")) == -1);
        CHECK(automaton.Matches(StringView("kitten")));
        CHECK(automaton.Matches(StringView("sitten")));
        CHECK(!automaton.Matches(StringView("sittin")));

        LevenshteinAutomaton exact(StringView("abc"), 0);
        CHECK(exact.Matches(StringView("abc")));
        CHECK(!exact.Matches(StringView("abcd")));
        CHECK(!exact.Matches(StringView("ab")));
        CHECK(exact.MatchDistance(StringView("abc")) == 0);

        LevenshteinAutomaton three(StringView("abc"), 3);
        CHECK(three.MatchDistance(StringView("")) == 3);
        CHECK(three.MatchDistance(StringView("xyz")) == 3);
        CHECK(three.MatchDistance(StringView("abcdef")) == 3);
        CHECK(!three.Matches(StringView("abcdefg")));
    }

    CHECK_SECTION("自动机585 / 近似子串包含");
    {
        LevenshteinAutomaton automaton(StringView("abc"), 1);
        CHECK(automaton.ContainsApprox(StringView("xxabcxx")));
        CHECK(automaton.ContainsApprox(StringView("zab")));
        CHECK(automaton.ContainsApprox(StringView("ac")));
        CHECK(automaton.ContainsApprox(StringView("axc")));
        CHECK(automaton.ContainsApprox(StringView("abc")));
        CHECK(!automaton.ContainsApprox(StringView("xyz")));
        CHECK(automaton.ContainsApprox(StringView("ab")));   // "ab" 与 "abc" 距离 1
        LevenshteinAutomaton exact(StringView("abc"), 0);
        CHECK(exact.ContainsApprox(StringView("zzabczz")));
        CHECK(!exact.ContainsApprox(StringView("zzabzz")));
        // 空模式总能在任意文本中匹配（距离 0 的空子串）
        LevenshteinAutomaton empty(StringView(""), 1);
        CHECK(empty.ContainsApprox(StringView("anything")));
    }

    CHECK_SECTION("自动机585 / 邻域枚举");
    {
        LevenshteinAutomaton automaton(StringView("ab"), 1);
        Collections::List<String> all = automaton.Enumerate(100);
        CHECK(all.Count() == 9);
        bool hasAb = false;
        bool hasA = false;
        bool hasB = false;
        bool hasAa = false;
        bool hasBb = false;
        bool hasBab = false;
        bool hasAba = false;
        bool hasAab = false;
        bool hasAbb = false;
        bool hasEmpty = false;
        for (SizeType index = 0; index < all.Count(); ++index)
        {
            const String& value = all[index];
            if (value == String("ab")) { hasAb = true; }
            else if (value == String("a")) { hasA = true; }
            else if (value == String("b")) { hasB = true; }
            else if (value == String("aa")) { hasAa = true; }
            else if (value == String("bb")) { hasBb = true; }
            else if (value == String("bab")) { hasBab = true; }
            else if (value == String("aba")) { hasAba = true; }
            else if (value == String("aab")) { hasAab = true; }
            else if (value == String("abb")) { hasAbb = true; }
            else if (value.IsEmpty()) { hasEmpty = true; }
        }
        CHECK(hasAb && hasA && hasB && hasAa && hasBb);
        CHECK(hasBab && hasAba && hasAab && hasAbb);
        CHECK(!hasEmpty);
        Collections::List<String> limited = automaton.Enumerate(4);
        CHECK(limited.Count() == 4);
        CHECK(automaton.Enumerate(0).Count() == 0);

        LevenshteinAutomaton exact(StringView("ab"), 0);
        Collections::List<String> only = exact.Enumerate(10);
        CHECK(only.Count() == 1);
        CHECK(only[0] == String("ab"));

        LevenshteinAutomaton emptyPattern(StringView(""), 1);
        Collections::List<String> emptyResults = emptyPattern.Enumerate(10);
        CHECK(emptyResults.Count() == 1);
        CHECK(emptyResults[0].IsEmpty());
    }

    CHECK_SECTION("自动机585 / 参数与退化情形");
    {
        LevenshteinAutomaton clamped(StringView("x"), -5);
        CHECK(clamped.MaxDistance() == 0);
        CHECK(clamped.Matches(StringView("x")));
        CHECK(!clamped.Matches(StringView("")));
        LevenshteinAutomaton emptyPattern(StringView(""), 0);
        CHECK(emptyPattern.Matches(StringView("")));
        CHECK(!emptyPattern.Matches(StringView("a")));
        CHECK(emptyPattern.MatchDistance(StringView("")) == 0);
        LevenshteinAutomaton unicodeLike(StringView("caf\xC3\xA9"), 1);
        CHECK(unicodeLike.Matches(StringView("caf\xC3\xA9")));
        CHECK(unicodeLike.Matches(StringView("cafe")) == false);   // 字节级：最后两字节 vs 'e'
    }
}
