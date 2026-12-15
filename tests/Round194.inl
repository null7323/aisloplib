// ============================================================================
//  第 194 批：经典字符串与矩形算法（3 文件 / 7 能力）
//  oracle：tools/round194_oracle.py
//  编写期抓出三个真 bug（都是无符号下溢）：
//  1) 最长回文：偶数中心扩展时 left-- 在 0 处下溢 → 改用 Int64 边界；
//  2) 无重复子串：last-seen 用 SizeType(-1)=SIZE_MAX 作哨兵，+1 回绕成 0，
//     把左边界错误重置 → 改用 Int64 的 -1；
//  3) 最小覆盖子串：need 用 SizeType，超出需求时 --need 下溢成 SIZE_MAX，
//     窗口收缩条件 need<0 永远为假 → 改用 Int32。
// ============================================================================
#include "../Extension/Algorithms/StringClassics.h"
#include "../Extension/Algorithms/RectangleClassics.h"
#include "../Extension/Algorithms/ConsecutiveSequence.h"

void TestRound194()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("算法194 / 有效括号");
    for (const auto& c : VpNCases)
    {
        CHECK((Algorithms::StringClassics::IsValidParentheses(StringView(c.text)) ? 1 : 0) == c.valid);
    }

    CHECK_SECTION("算法194 / 最长回文子串");
    for (const auto& c : LpNCases)
    {
        CHECK(static_cast<int>(Algorithms::StringClassics::LongestPalindromeLength(
            StringView(c.text))) == c.length);
    }
    // 回归：偶数中心在字符串起点时曾下溢
    CHECK(Algorithms::StringClassics::LongestPalindromeLength(StringView("aa")) == 2);
    CHECK(Algorithms::StringClassics::LongestPalindromeLength(StringView("abba")) == 4);

    CHECK_SECTION("算法194 / 无重复最长子串");
    for (const auto& c : LsNCases)
    {
        CHECK(static_cast<int>(Algorithms::StringClassics::LongestUniqueSubstringLength(
            StringView(c.text))) == c.length);
    }
    // 回归：未出现字符的哨兵曾把 left 重置为 0
    CHECK(Algorithms::StringClassics::LongestUniqueSubstringLength(StringView("pwwkew")) == 3);

    CHECK_SECTION("算法194 / 最小覆盖子串");
    for (const auto& c : MwNCases)
    {
        CHECK(Algorithms::StringClassics::MinimumWindowSubstringLength(
            StringView(c.text), StringView(c.pattern)) == c.length);
    }
    CHECK(Algorithms::StringClassics::MinimumWindowSubstringLength(StringView("abc"), StringView("b")) == 1);

    CHECK_SECTION("算法194 / 柱状图最大矩形");
    for (const auto& c : HrNCases)
    {
        CHECK(Algorithms::RectangleClassics::LargestRectangleInHistogram(
            c.heights, static_cast<SizeType>(c.count)) == c.expected);
    }

    CHECK_SECTION("算法194 / 二进制矩阵最大矩形");
    for (const auto& c : MrNCases)
    {
        CHECK(Algorithms::RectangleClassics::MaximalRectangleInBinaryMatrix(
            c.matrix, static_cast<SizeType>(c.rows), static_cast<SizeType>(c.cols)) == c.expected);
    }

    CHECK_SECTION("算法194 / 最长连续序列");
    for (const auto& c : LcNCases)
    {
        CHECK(static_cast<int>(Algorithms::ConsecutiveSequence::Longest(
            c.values, static_cast<SizeType>(c.count))) == c.expected);
    }
}
