// ============================================================================
//  第 202 批：字符串进阶五件套（1 文件 / 5 能力）
//  oracle：tools/round202_oracle.py
//  注意：最少回文切分的空前缀切分次数是 -1，必须用有符号 Int32 存 DP。
// ============================================================================
#include "../Extension/Algorithms/StringDpClassics.h"

void TestRound202()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("算法202 / 字母异位词分组");
    for (const auto& c : AnagramNCases)
    {
        CHECK(static_cast<int>(Algorithms::StringDpClassics::CountAnagramGroups(
            c.words, static_cast<SizeType>(c.count))) == c.expected);
    }

    CHECK_SECTION("算法202 / 单词拆分");
    for (const auto& c : WbrkCases)
    {
        CHECK((Algorithms::StringDpClassics::CanBreakWords(
            StringView(c.text), c.words, static_cast<SizeType>(c.dictCount)) ? 1 : 0) == c.expected);
    }

    CHECK_SECTION("算法202 / 回文分割方案数");
    for (const auto& c : PalPartNCases)
    {
        CHECK(Algorithms::StringDpClassics::CountPalindromePartitions(
            StringView(c.text)) == c.expected);
    }

    CHECK_SECTION("算法202 / 最长重复子串");
    for (const auto& c : RepSubNCases)
    {
        CHECK(static_cast<int>(Algorithms::StringDpClassics::LongestRepeatedSubstring(
            StringView(c.text))) == c.expected);
    }

    CHECK_SECTION("算法202 / 最少回文切分");
    for (const auto& c : PalCutNCases)
    {
        CHECK(static_cast<int>(Algorithms::StringDpClassics::MinPalindromeCuts(
            StringView(c.text))) == c.expected);
    }
}
