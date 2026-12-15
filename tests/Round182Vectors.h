// 由 tools/round182_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // CSV 解析
    struct CsvNCase { const char* line; int fieldCount; int firstFieldLength; int checksum; };
    inline constexpr CsvNCase CsvNCases[] = {
        {
            "a,b,c", 3, 1, 3
        },
        {
            "\"x,y\",z", 2, 3, 4
        },
        {
            "\"he said \"\"hi\"\"\",ok", 2, 12, 14
        },
        {
            "single", 1, 6, 6
        },
        {
            "a,,c", 3, 1, 2
        },
    };

    // 定宽解析
    struct FwxNCase { const char* line; int widths[4]; int fieldCount; int secondLength; };
    inline constexpr FwxNCase FwxNCases[] = {
        {
            "John  25NY", { 4, 4, 2, 0 }, 3, 2
        },
        {
            "AB 1234 XYZ", { 2, 5, 3, 0 }, 3, 4
        },
        {
            "hello", { 5, 0, 0, 0 }, 1, 0
        },
    };

    // INI 解析
    struct IniNCase { int lineCount; const char* lines[6]; const char* lookupSection; const char* lookupKey; const char* expectedValue; };
    inline constexpr IniNCase IniNCases[] = {
        {
            3, { "[db]", "host=localhost", "port=5432", "", "", "" }, "db", "host", "localhost"
        },
        {
            4, { "[db]", "host=localhost", "[net]", "host=example.com", "", "" }, "net", "host", "example.com"
        },
        {
            3, { "; comment", "[a]", "k=v", "", "", "" }, "a", "k", "v"
        },
    };

    // JSON Pointer
    struct JpNCase { const char* json; const char* pointer; int expectedInt; };
    inline constexpr JpNCase JpNCases[] = {
        {
            "{\"a\":{\"b\":[10,20]}}", "/a/b/1", 20
        },
        {
            "{\"x\":5}", "/x", 5
        },
        {
            "{\"a\":[{\"v\":3}]}", "/a/0/v", 3
        },
        {
            "{\"a/b\":7}", "/a~1b", 7
        },
    };

    // S 表达式求值
    struct SxNCase { const char* expr; int expected; };
    inline constexpr SxNCase SxNCases[] = {
        {
            "( + 1 2 )", 3
        },
        {
            "( * 3 ( + 4 5 ) )", 27
        },
        {
            "( - 10 3 2 )", 5
        },
        {
            "42", 42
        },
    };

    // 表格报告
    struct TabNCase { int rowCount; int colCount; int widths[4]; int totalWidth; int expectedLineCount; };
    inline constexpr TabNCase TabNCases[] = {
        {
            3, 2, { 10, 8, 0 }, 21, 5
        },
        {
            2, 3, { 5, 5, 5, 0 }, 21, 4
        },
        {
            4, 1, { 20, 0 }, 20, 6
        },
    };

}  // namespace ASL::Test
