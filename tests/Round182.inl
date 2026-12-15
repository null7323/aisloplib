// ============================================================================
//  第 182 批：结构化文本（1 文件 6 能力）
//  oracle：tools/round182_oracle.py
// ============================================================================
#include "../ASL/Text/StructuredFormats.h"

#include <vector>

void TestRound182()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("文本182 / CSV 解析");
    for (const auto& c : CsvNCases)
    {
        const auto fields = Text::StructuredFormats::ParseCsvLine(StringView(c.line));
        CHECK(static_cast<int>(fields.size()) == c.fieldCount);
        if (!fields.empty())
        {
            CHECK(static_cast<int>(fields[0].Length()) == c.firstFieldLength);
        }
        SizeType checksum = 0;
        for (const auto& field : fields) { checksum += field.Length(); }
        CHECK(static_cast<int>(checksum) == c.checksum);
    }
    const auto quoted = Text::StructuredFormats::ParseCsvLine(StringView("\"a,b\",c"));
    CHECK(quoted.size() == 2 && quoted[0] == StringView("a,b"));

    CHECK_SECTION("文本182 / 定宽解析");
    for (const auto& c : FwxNCases)
    {
        SizeType widths[4];
        for (int i = 0; i < 4; ++i) { widths[i] = static_cast<SizeType>(c.widths[i]); }
        const auto fields = Text::StructuredFormats::ParseFixedWidth(StringView(c.line), widths, 4);
        CHECK(static_cast<int>(fields.size()) == c.fieldCount);
        if (fields.size() > 1)
        {
            CHECK(static_cast<int>(fields[1].Length()) == c.secondLength);
        }
    }

    CHECK_SECTION("文本182 / INI 增强");
    for (const auto& c : IniNCases)
    {
        String value;
        CHECK(Text::StructuredFormats::IniLookup(c.lines, static_cast<SizeType>(c.lineCount),
                                                 StringView(c.lookupSection),
                                                 StringView(c.lookupKey), value));
        CHECK(value == StringView(c.expectedValue));
    }

    CHECK_SECTION("文本182 / JSON Pointer");
    for (const auto& c : JpNCases)
    {
        Int64 got = -1;
        (void)Text::StructuredFormats::JsonPointerResolve(
            StringView(c.json), StringView(c.pointer), got);
        CHECK(got == c.expectedInt);
    }

    CHECK_SECTION("文本182 / S 表达式");
    for (const auto& c : SxNCases)
    {
        Int64 got = 0;
        CHECK(Text::StructuredFormats::EvalSExpression(StringView(c.expr), got));
        CHECK(got == c.expected);
    }

    CHECK_SECTION("文本182 / 表格报告");
    for (const auto& c : TabNCases)
    {
        std::vector<std::vector<String>> rows;
        for (int r = 0; r < c.rowCount; ++r)
        {
            std::vector<String> row;
            for (int col = 0; col < c.colCount; ++col) { row.push_back(String("x")); }
            rows.push_back(row);
        }
        SizeType widths[3];
        for (int i = 0; i < 3; ++i) { widths[i] = static_cast<SizeType>(c.widths[i]); }
        const String text = Text::StructuredFormats::RenderTable(
            rows, widths, static_cast<SizeType>(c.colCount));
        int lines = 0;
        for (SizeType i = 0; i < text.Length(); ++i)
        {
            if (text[i] == '\n') { ++lines; }
        }
        CHECK(lines == c.expectedLineCount);
    }
}
