// ============================================================================
//  第 220 轮：字符串解析与变换（1 文件 / 5 能力，放 Extension）
//  oracle：tools/round220_oracle.py
//  最短回文复用本体 StringMatching::PrefixFunction（本轮顺带把前缀函数从
//  KmpSearch 内部抽成公共接口，避免各处重写递推）。
// ============================================================================
#include "../Extension/Algorithms/StringParseClassics.h"

void TestRound220()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using S = Algorithms::StringParseClassics;

    CHECK_SECTION("扩展220 / 字符串转整数");
    for (const auto& c : AtoiCases)
    {
        bool ok = false;
        const Int32 value = S::ParseInteger(StringView(c.text), &ok);
        CHECK((ok ? 1 : 0) == c.ok);
        CHECK(value == c.expected);
    }
    {
        // 超长数字必须在累加过程中饱和，不能把 Int64 撑溢出
        bool ok = false;
        CHECK(S::ParseInteger(StringView("-99999999999999999999999999"), &ok) == -2147483647 - 1);
        CHECK(ok);
        CHECK(S::ParseInteger(StringView("99999999999999999999999999")) == 2147483647);
        CHECK(S::ParseInteger(StringView("+-1"), &ok) == 0);
        CHECK(!ok);
    }

    CHECK_SECTION("扩展220 / 外观数列");
    for (const auto& c : SayCases)
    {
        const String term = S::CountAndSay(static_cast<SizeType>(c.n));
        CHECK(static_cast<int>(term.Length()) == c.length);
        Int32 checksum = 0;
        for (SizeType i = 0; i < term.Length(); ++i)
        {
            checksum += static_cast<unsigned char>(term[i]);
        }
        CHECK(checksum == c.checksum);
    }
    CHECK(S::CountAndSay(0) == StringView("1"));   // n<=1 统一返回 "1"

    CHECK_SECTION("扩展220 / 字符串相乘");
    for (const auto& c : MulCases)
    {
        CHECK(S::MultiplyStrings(StringView(c.a), StringView(c.b)) == StringView(c.product));
    }
    CHECK(S::MultiplyStrings(StringView("0"), StringView("0")) == StringView("0"));
    CHECK(S::MultiplyStrings(StringView(""), StringView("5")) == StringView("0"));

    CHECK_SECTION("扩展220 / 最短回文");
    for (const auto& c : ShpCases)
    {
        CHECK(static_cast<int>(S::ShortestPalindromeLength(StringView(c.text))) == c.expected);
    }

    CHECK_SECTION("扩展220 / 游程压缩长度");
    for (const auto& c : CmpCases)
    {
        CHECK(static_cast<int>(S::CompressLength(StringView(c.text))) == c.expected);
    }
    CHECK(S::CompressLength(StringView("")) == 0);
}
