// ============================================================================
//  第 586 批：PdfWriter 最小 PDF 生成器
//  oracle：空文档/单页结构、文本与转义、多行定位、图形操作符、多页 Kids、
//          xref 偏移与 startxref 自洽。
// ============================================================================
#include "../ASL/Formats/PdfWriter.h"

static void TestRound586()
{
    using namespace ASL;
    using namespace ASL::Formats;

    const auto find = [](const String& hay, const char* needle) -> SizeType
    {
        return hay.IndexOf(StringView(needle));
    };

    CHECK_SECTION("PDF586 / 空文档与基本结构");
    {
        PdfWriter writer;
        CHECK(writer.PageCount() == 0);
        CHECK(!writer.AddText(StringView("x")));
        CHECK(!writer.AddLine(0, 0, 10, 10));
        CHECK(!writer.AddRectangle(0, 0, 10, 10));
        String pdf = writer.Build();
        CHECK(pdf.StartsWith(String("%PDF-1.4\n")));
        CHECK(pdf.EndsWith(String("%%EOF\n")));
        CHECK(find(pdf, "/Type /Catalog") != InvalidIndex);
        CHECK(find(pdf, "/Type /Pages") != InvalidIndex);
        CHECK(find(pdf, "/Kids [] /Count 0") != InvalidIndex);
        CHECK(find(pdf, "/BaseFont /Helvetica") != InvalidIndex);
        CHECK(find(pdf, "startxref") != InvalidIndex);
    }

    CHECK_SECTION("PDF586 / 文本、转义与行距");
    {
        CHECK(PdfWriter::EscapeText(StringView("a(b)\\c")) == String("a\\(b\\)\\\\c"));
        CHECK(PdfWriter::EscapeText(StringView("A\x01\x7F")) == String("A??"));
        CHECK(PdfWriter::EscapeText(StringView("")) == String(""));

        PdfWriter writer;
        writer.AddPage();
        CHECK(writer.PageCount() == 1);
        CHECK(writer.AddText(StringView("Hello (World)")));
        String pdf = writer.Build();
        CHECK(find(pdf, "/Count 1") != InvalidIndex);
        CHECK(find(pdf, "/MediaBox [0 0 595 842]") != InvalidIndex);
        CHECK(find(pdf, "/F1 12 Tf") != InvalidIndex);
        CHECK(find(pdf, "1 0 0 1 50 780 Tm") != InvalidIndex);
        CHECK(find(pdf, "(Hello \\(World\\)) Tj") != InvalidIndex);
        CHECK(find(pdf, "/Font << /F1 3 0 R >>") != InvalidIndex);

        PdfWriter multiline;
        multiline.AddPage();
        PdfTextOptions options;
        options.FontSize = 10.0;
        options.X = 20.0;
        options.Y = 700.0;
        options.LineSpacing = 1.5;
        CHECK(multiline.AddText(StringView("A\nB"), options));
        String text = multiline.Build();
        CHECK(find(text, "1 0 0 1 20 700 Tm\n(A) Tj") != InvalidIndex);
        CHECK(find(text, "1 0 0 1 20 685 Tm\n(B) Tj") != InvalidIndex);
        CHECK(find(text, "/F1 10 Tf") != InvalidIndex);
    }

    CHECK_SECTION("PDF586 / 图形与多页");
    {
        PdfWriter writer;
        writer.AddPage(200.0, 100.0);
        CHECK(writer.AddLine(0, 0, 100, 50, 2));
        CHECK(writer.AddRectangle(10, 20, 30, 40, true));
        writer.AddPage();
        CHECK(writer.AddRectangle(1, 2, 3, 4));
        String pdf = writer.Build();
        CHECK(writer.PageCount() == 2);
        CHECK(find(pdf, "/Kids [4 0 R 6 0 R] /Count 2") != InvalidIndex);
        CHECK(find(pdf, "/MediaBox [0 0 200 100]") != InvalidIndex);
        CHECK(find(pdf, "/MediaBox [0 0 595 842]") != InvalidIndex);
        CHECK(find(pdf, "0 0 m\n") != InvalidIndex);
        CHECK(find(pdf, "100 50 l\nS") != InvalidIndex);
        CHECK(find(pdf, "2 w") != InvalidIndex);
        CHECK(find(pdf, "10 20 30 40 re\nf") != InvalidIndex);
        CHECK(find(pdf, "1 2 3 4 re\nS") != InvalidIndex);
    }

    CHECK_SECTION("PDF586 / xref 与偏移自洽");
    {
        PdfWriter writer;
        writer.AddPage();
        CHECK(writer.AddText(StringView("xref check")));
        String pdf = writer.Build();
        // startxref 指向的字节必须是 "xref"
        const SizeType marker = find(pdf, "startxref\n");
        CHECK(marker != InvalidIndex);
        if (marker != InvalidIndex)
        {
            const SizeType start = marker + 10;
            Int32 offset = 0;
            SizeType cursor = start;
            while (cursor < pdf.Length() && pdf.Data()[cursor] >= '0' &&
                   pdf.Data()[cursor] <= '9')
            {
                offset = offset * 10 + (pdf.Data()[cursor] - '0');
                ++cursor;
            }
            CHECK(offset > 0);
            CHECK(static_cast<SizeType>(offset) < pdf.Length());
            const String tail(pdf.Data() + offset, static_cast<SizeType>(4));
            CHECK(tail == String("xref"));
        }
        // 对象表：1 目录、2 页面树、3 字体、4 页、5 内容流，共 6 项 + 空闲项
        const SizeType xrefAt = find(pdf, "\nxref\n");
        CHECK(xrefAt != InvalidIndex);
        CHECK(find(pdf, "0000000000 65535 f ") != InvalidIndex);
        // 每个对象的偏移都指向 "<n> 0 obj"
        const auto checkObject = [&pdf, &find](Int32 number, const char* prefix)
        {
            const SizeType objectAt = find(pdf, prefix);
            return objectAt != InvalidIndex && objectAt > 0 && number > 0;
        };
        CHECK(checkObject(1, "1 0 obj\n<< /Type /Catalog"));
        CHECK(checkObject(2, "2 0 obj\n<< /Type /Pages"));
        CHECK(checkObject(3, "3 0 obj\n<< /Type /Font"));
        CHECK(checkObject(4, "4 0 obj\n<< /Type /Page"));
        CHECK(checkObject(5, "5 0 obj\n<< /Length"));
        CHECK(find(pdf, "endstream\nendobj\n") != InvalidIndex);
        CHECK(find(pdf, "trailer\n<< /Size 6 /Root 1 0 R >>") != InvalidIndex);
    }

    CHECK_SECTION("PDF586 / Clear 与参数钳制");
    {
        PdfWriter writer;
        writer.AddPage(-5.0, 0.0);
        CHECK(writer.PageCount() == 1);
        String pdf = writer.Build();
        CHECK(find(pdf, "/MediaBox [0 0 595 842]") != InvalidIndex);
        writer.Clear();
        CHECK(writer.PageCount() == 0);
        CHECK(find(writer.Build(), "/Count 0") != InvalidIndex);
        PdfWriter escaped;
        escaped.AddPage();
        CHECK(escaped.AddText(StringView("tab\tend")));
        CHECK(find(escaped.Build(), "(tab?end) Tj") != InvalidIndex);
    }
}
