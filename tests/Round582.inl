// ============================================================================
//  第 582 批：Barcode 一维条码编码（EAN-13 / EAN-8 / UPC-A / Code 128）
//  oracle：校验位、模块宽度与保护符结构、Code 128 码表完整性、游程工具、
//          制式分派与失败路径。
// ============================================================================
#include "../ASL/Formats/Barcode.h"

static void TestRound582()
{
    using namespace ASL;
    using namespace ASL::Formats;

    CHECK_SECTION("条码582 / 数字校验与校验位");
    {
        CHECK(Barcode::IsDigits(StringView("123456")));
        CHECK(!Barcode::IsDigits(StringView("12a")));
        CHECK(!Barcode::IsDigits(StringView("")));
        // 经典 EAN-13 示例：400638133393 → 校验位 1
        CHECK(Barcode::EanCheckDigit(StringView("400638133393")) == 1);
        CHECK(Barcode::EanCheckDigit(StringView("590123412345")) == 7);
        CHECK(Barcode::EanCheckDigit(StringView("9638507")) == 4);
        CHECK(Barcode::EanCheckDigit(StringView("03600029145")) == 2);
        CHECK(Barcode::EanCheckDigit(StringView("")) == -1);
        CHECK(Barcode::EanCheckDigit(StringView("12x")) == -1);
        BarcodeSymbol empty;
        CHECK(empty.IsEmpty());
        CHECK(empty.Width() == 0);
    }

    CHECK_SECTION("条码582 / EAN-13 与保护符");
    {
        BarcodeSymbol symbol;
        CHECK(Barcode::EncodeEan13(StringView("400638133393"), symbol));
        CHECK(symbol.Symbology == BarcodeSymbology::Ean13);
        CHECK(symbol.Text == String("4006381333931"));
        CHECK(symbol.Width() == 95);
        const String& modules = symbol.Modules;
        CHECK(modules.Data()[0] == '1' && modules.Data()[1] == '0' && modules.Data()[2] == '1');
        CHECK(modules.Data()[45] == '0' && modules.Data()[46] == '1' && modules.Data()[47] == '0');
        CHECK(modules.Data()[92] == '1' && modules.Data()[93] == '0' && modules.Data()[94] == '1');
        // 13 位且校验位正确时可重复编码；校验位错误应拒绝
        BarcodeSymbol again;
        CHECK(Barcode::EncodeEan13(StringView("4006381333931"), again));
        CHECK(again.Modules == modules);
        BarcodeSymbol bad;
        CHECK(!Barcode::EncodeEan13(StringView("4006381333932"), bad));
        CHECK(!Barcode::EncodeEan13(StringView("12345"), bad));
        CHECK(!Barcode::EncodeEan13(StringView("40063813339X"), bad));

        // 全 0 文本：首位 0 = 全 L 编码，可逐段核对
        BarcodeSymbol zero;
        CHECK(Barcode::EncodeEan13(StringView("000000000000"), zero));
        String expected("101");
        for (Int32 i = 0; i < 6; ++i) { expected.Append("0001101"); }
        expected.Append("01010");
        for (Int32 i = 0; i < 6; ++i) { expected.Append("1110010"); }
        expected.Append("101");
        CHECK(zero.Modules == expected);
        CHECK(zero.Text == String("0000000000000"));
    }

    CHECK_SECTION("条码582 / EAN-8 与 UPC-A");
    {
        BarcodeSymbol ean8;
        CHECK(Barcode::EncodeEan8(StringView("9638507"), ean8));
        CHECK(ean8.Symbology == BarcodeSymbology::Ean8);
        CHECK(ean8.Text == String("96385074"));
        CHECK(ean8.Width() == 67);
        CHECK(ean8.Modules.Data()[0] == '1' && ean8.Modules.Data()[2] == '1');
        CHECK(ean8.Modules.Data()[31] == '0' && ean8.Modules.Data()[32] == '1');
        CHECK(ean8.Modules.Data()[64] == '1' && ean8.Modules.Data()[66] == '1');
        BarcodeSymbol bad8;
        CHECK(!Barcode::EncodeEan8(StringView("96385075"), bad8));
        CHECK(!Barcode::EncodeEan8(StringView("123"), bad8));

        BarcodeSymbol upc;
        CHECK(Barcode::EncodeUpcA(StringView("03600029145"), upc));
        CHECK(upc.Symbology == BarcodeSymbology::UpcA);
        CHECK(upc.Text == String("036000291452"));
        CHECK(upc.Width() == 95);
        // UPC-A 与「首位 0 的 EAN-13」模块完全相同
        BarcodeSymbol asEan;
        CHECK(Barcode::EncodeEan13(StringView("0036000291452"), asEan));
        CHECK(upc.Modules == asEan.Modules);
        BarcodeSymbol badUpc;
        CHECK(!Barcode::EncodeUpcA(StringView("036000291451"), badUpc));
    }

    CHECK_SECTION("条码582 / Code 128 码表与编码");
    {
        // 码表完整性：0..105 每项 6 个元素共 11 模块，106 为 7 元素共 13 模块
        Int32 okRows = 0;
        for (Int32 value = 0; value <= 106; ++value)
        {
            const char* pattern = Barcode::Code128Pattern(value);
            CHECK(pattern != nullptr);
            if (pattern == nullptr) { continue; }
            Int32 sum = 0;
            Int32 count = 0;
            bool valid = true;
            for (const char* p = pattern; *p != '\0'; ++p)
            {
                if (*p < '1' || *p > '4') { valid = false; break; }
                sum += *p - '0';
                ++count;
            }
            if (!valid) { continue; }
            const Int32 expectedSum = (value == 106) ? 13 : 11;
            const Int32 expectedCount = (value == 106) ? 7 : 6;
            if (sum == expectedSum && count == expectedCount) { ++okRows; }
        }
        CHECK(okRows == 107);
        CHECK(Barcode::Code128Pattern(-1) == nullptr);
        CHECK(Barcode::Code128Pattern(107) == nullptr);
        // 相邻码值不应有重复图案
        Int32 duplicates = 0;
        for (Int32 a = 0; a <= 106; ++a)
        {
            for (Int32 b = a + 1; b <= 106; ++b)
            {
                if (String(Barcode::Code128Pattern(a)) ==
                    String(Barcode::Code128Pattern(b)))
                {
                    ++duplicates;
                }
            }
        }
        CHECK(duplicates == 0);

        BarcodeSymbol symbol;
        CHECK(Barcode::EncodeCode128(StringView("AB"), symbol));
        CHECK(symbol.Symbology == BarcodeSymbology::Code128);
        CHECK(symbol.Text == String("AB"));
        // Start B(104) + A(33) + B(34) + 校验(99) + 终止(106)
        CHECK(symbol.Width() == 57);
        // Start B(104) + A(33) + B(34) + 校验((104+33+68) % 103 = 102) + 终止(106)
        CHECK(Barcode::Compact(symbol.Modules) ==
              String("2112141113231311234111312331112"));
        BarcodeSymbol rejected;
        CHECK(!Barcode::EncodeCode128(StringView(""), rejected));
        CHECK(!Barcode::EncodeCode128(StringView("A\tB"), rejected));
        CHECK(!Barcode::EncodeCode128(StringView("A\x80"), rejected));
    }

    CHECK_SECTION("条码582 / 游程工具与制式分派");
    {
        CHECK(Barcode::ExpandRuns("212222") == String("11011001100"));
        CHECK(Barcode::Compact(String("11011001100")) == String("212222"));
        CHECK(Barcode::ExpandRuns(nullptr).IsEmpty());
        CHECK(Barcode::ExpandRuns("").IsEmpty());
        CHECK(Barcode::Compact(String("")).IsEmpty());
        CHECK(Barcode::Compact(String("111")).IsEmpty() == false);
        CHECK(Barcode::Compact(String("111")) == String("3"));

        BarcodeSymbol symbol;
        CHECK(Barcode::Encode(BarcodeSymbology::Ean13, StringView("400638133393"), symbol));
        CHECK(symbol.Text == String("4006381333931"));
        CHECK(Barcode::Encode(BarcodeSymbology::Ean8, StringView("9638507"), symbol));
        CHECK(symbol.Width() == 67);
        CHECK(Barcode::Encode(BarcodeSymbology::UpcA, StringView("03600029145"), symbol));
        CHECK(symbol.Text == String("036000291452"));
        CHECK(Barcode::Encode(BarcodeSymbology::Code128, StringView("A"), symbol));
        CHECK(symbol.Width() == 46);
        BarcodeSymbol bad;
        CHECK(!Barcode::Encode(BarcodeSymbology::Ean13, StringView("abc"), bad));
    }
}
