// 由 tools/round224_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct LexTok { int kind; const char* text; int line; int column; };
    struct LexCase { const char* source; int count; LexTok tokens[16]; };
    inline constexpr LexCase LexCases[] = {
        {
            "int foo = 42;", 6, {
                { 1, "int", 1, 1 },
                { 1, "foo", 1, 5 },
                { 4, "=", 1, 9 },
                { 2, "42", 1, 11 },
                { 4, ";", 1, 13 },
                { 7, "", 1, 14 },
            }
        },
        {
            "  // hi\nif (x) { return 1.5; }", 11, {
                { 5, "// hi", 1, 3 },
                { 1, "if", 2, 1 },
                { 4, "(", 2, 4 },
                { 1, "x", 2, 5 },
                { 4, ")", 2, 6 },
                { 4, "{", 2, 8 },
                { 1, "return", 2, 10 },
                { 2, "1.5", 2, 17 },
                { 4, ";", 2, 20 },
                { 4, "}", 2, 22 },
                { 7, "", 2, 23 },
            }
        },
        {
            "\"hello \\\"world\\\"\"; /* block\ncomment */ Color::Red;", 9, {
                { 3, "\"hello \\\"world\\\"\"", 1, 1 },
                { 4, ";", 1, 18 },
                { 5, "/* block\ncomment */", 1, 20 },
                { 1, "Color", 2, 12 },
                { 4, ":", 2, 17 },
                { 4, ":", 2, 18 },
                { 1, "Red", 2, 19 },
                { 4, ";", 2, 22 },
                { 7, "", 2, 23 },
            }
        },
        {
            "@", 2, {
                { 6, "@", 1, 1 },
                { 7, "", 1, 2 },
            }
        },
        {
            "", 1, {
                { 7, "", 1, 1 },
            }
        },
    };

}  // namespace ASL::Test
