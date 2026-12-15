// ============================================================================
//  第 314 轮：基础设施优化回归
//  SplitBulk 与 Split 等价；按键自然排序与比较器排序等价；整数 to_chars 文本。
// ============================================================================
#include "../ASL/String.h"
#include "../ASL/Text/NaturalSort.h"
#include "../ASL/Text/LexicalCast.h"

void TestRound314()
{
    using namespace ::ASL;
    using Text::NaturalSort;
    using Text::NaturalSortOptions;

    CHECK_SECTION("String314 / SplitBulk 与 Split 等价");
    {
        const char* samples[] = {
            "",
            "a",
            "a,b",
            "a,",
            ",",
            ",,",
            "alpha,beta,gamma,delta,epsilon,zeta,eta,theta",
            "a,,b,",
            ",a,,b,"};
        for (const char* sample : samples)
        {
            const StringView view(sample);
            const auto normal = view.Split(',');
            const auto bulk = view.SplitBulk(',');
            CHECK(normal.Count() == bulk.Count());
            for (SizeType i = 0; i < normal.Count() && i < bulk.Count(); ++i)
            {
                CHECK(normal[i] == bulk[i]);
            }
            const auto trimmed = view.Split(',', StringSplitOptions::TrimEntries);
            const auto trimmedBulk = view.SplitBulk(',', StringSplitOptions::TrimEntries);
            CHECK(trimmed.Count() == trimmedBulk.Count());
            const auto filtered = view.Split(',', StringSplitOptions::RemoveEmptyEntries);
            const auto filteredBulk = view.SplitBulk(
                ',', StringSplitOptions::RemoveEmptyEntries);
            CHECK(filtered.Count() == filteredBulk.Count());
        }
        // 长字段路径。
        String longLine;
        for (int field = 0; field < 4; ++field)
        {
            if (field != 0) { longLine.Append(','); }
            for (int i = 0; i < 300; ++i) { longLine.Append('x'); }
        }
        const auto longNormal = StringView(longLine).Split(',');
        const auto longBulk = StringView(longLine).SplitBulk(',');
        CHECK(longNormal.Count() == 4u);
        CHECK(longBulk.Count() == 4u);
        for (SizeType i = 0; i < 4; ++i)
        {
            CHECK(longNormal[i] == longBulk[i]);
        }
    }

    CHECK_SECTION("NaturalSort314 / SortByKey 与 Sort 同序");
    {
        const char* names[] = {
            "file10", "file2", "File1", "file1", "a01", "a1", "a001",
            "img0009.png", "img9.png", "img10.png", "x", "X", "007", "7"};
        Collections::List<String> left;
        Collections::List<String> right;
        for (const char* name : names)
        {
            left.PushBack(String(name));
            right.PushBack(String(name));
        }
        NaturalSort::Sort(left);
        NaturalSort::SortByKey(right);
        CHECK(left.Count() == right.Count());
        for (SizeType i = 0; i < left.Count(); ++i)
        {
            CHECK(left[i] == right[i]);
        }
        // 忽略大小写时 File1/file1 视为等价，按键排序用原下标稳定并列。
        Collections::List<String> equalRight;
        equalRight.PushBack(String("File1"));
        equalRight.PushBack(String("file1"));
        NaturalSortOptions options;
        options.CaseInsensitive = true;
        NaturalSort::SortByKey(equalRight, options);
        CHECK(equalRight[0] == String("File1"));
        CHECK(equalRight[1] == String("file1"));
    }

    CHECK_SECTION("LexicalCast314 / 整数 to_chars 文本");
    {
        CHECK(Text::LexicalCastDetail::ToText(0) == StringView("0"));
        CHECK(Text::LexicalCastDetail::ToText(-1) == StringView("-1"));
        CHECK(Text::LexicalCastDetail::ToText(42) == StringView("42"));
        CHECK(Text::LexicalCastDetail::ToText(
                  static_cast<Int64>(9223372036854775807LL))
              == StringView("9223372036854775807"));
        CHECK(Text::LexicalCastDetail::ToText(
                  static_cast<Int64>(-9223372036854775807LL - 1))
              == StringView("-9223372036854775808"));
        CHECK(Text::LexicalCastDetail::ToText(
                  static_cast<UInt64>(18446744073709551615ull))
              == StringView("18446744073709551615"));
        CHECK(Text::LexicalCastDetail::ToText(
                  static_cast<UInt32>(4294967295u))
              == StringView("4294967295"));

        // 往返：文本 → 数值。
        Int64 signedValue = 0;
        UInt64 unsignedValue = 0;
        CHECK(Text::LexicalCastDetail::TryParseValue(
                  StringView("-9223372036854775808"), signedValue));
        CHECK(signedValue == (-9223372036854775807LL - 1));
        CHECK(Text::LexicalCastDetail::TryParseValue(
                  StringView("18446744073709551615"), unsignedValue));
        CHECK(unsignedValue == 18446744073709551615ull);
    }

    CHECK_SECTION("StringFormat314 / 十进制补零与千位分隔");
    {
        const String zeroPad = String::Format("{0:D6}", 42);
        CHECK(zeroPad == StringView("000042"));
        const String grouped = String::Format("{0:N0}", 1234567890123LL);
        CHECK(grouped == StringView("1,234,567,890,123"));
        const String hex = String::Format("{0:X8}", 255);
        CHECK(hex == StringView("000000FF"));
    }
}
