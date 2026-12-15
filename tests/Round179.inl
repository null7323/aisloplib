// ============================================================================
//  第 179 批：文本处理（1 文件 6 能力，按 6 个 section 计）
//  oracle：tools/round179_oracle.py
// ============================================================================
#include "../ASL/Text/TextProcessing.h"

void TestRound179()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("文本179 / 分句");
    for (const auto& c : SenNCases)
    {
        const auto sentences = Text::TextProcessing::SplitSentences(StringView(c.text));
        CHECK(static_cast<int>(sentences.size()) == c.sentenceCount);
        if (!sentences.empty())
        {
            CHECK(static_cast<int>(sentences[0].Length()) == c.firstLength);
        }
    }

    CHECK_SECTION("文本179 / 标题大小写");
    for (const auto& c : TitNCases)
    {
        CHECK(Text::TextProcessing::ToTitleCase(StringView(c.input)) == StringView(c.expected));
    }

    CHECK_SECTION("文本179 / 姓名解析");
    for (const auto& c : NamNCases)
    {
        String first;
        String last;
        Text::TextProcessing::ParseName(StringView(c.full), first, last);
        CHECK(first == StringView(c.first));
        CHECK(last == StringView(c.last));
    }

    CHECK_SECTION("文本179 / URL 规范化");
    for (const auto& c : UrlNCases)
    {
        CHECK(Text::TextProcessing::NormalizeUrl(StringView(c.input)) == StringView(c.expected));
    }

    CHECK_SECTION("文本179 / 编辑距离");
    for (const auto& c : SimNCases)
    {
        CHECK(static_cast<int>(Text::TextProcessing::LevenshteinDistance(
            StringView(c.a), StringView(c.b))) == c.distance);
    }

    CHECK_SECTION("文本179 / 自动换行");
    for (const auto& c : WrapNCases)
    {
        const auto lines = Text::TextProcessing::WrapText(StringView(c.text), static_cast<SizeType>(c.width));
        CHECK(static_cast<int>(lines.size()) == c.lineCount);
        SizeType maxLength = 0;
        for (const auto& line : lines)
        {
            if (line.Length() > maxLength) { maxLength = line.Length(); }
        }
        CHECK(static_cast<int>(maxLength) == c.maxLineLength);
    }
}
