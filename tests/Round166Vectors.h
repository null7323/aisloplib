// 由 tools/round166_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // TOML 子集（key=value）
    struct TpOp { int kind; const char* key; int expected; };
    struct TpCase { int lineCount; const char* lines[8]; int opCount; TpOp ops[12]; };
    inline constexpr TpCase TpCases[] = {
        {
            3, { "port = 8080", "debug = true", "name = \"server\"" }, 3, { { 1, "port", 8080 }, { 2, "debug", 1 }, { 3, "name", 1 } }
        },
        {
            3, { "count = 42", "flag = false", "ratio = 7" }, 3, { { 1, "count", 42 }, { 2, "flag", 0 }, { 1, "missing", -1 } }
        },
        {
            3, { "x = 1", "y = 2", "z = 3" }, 3, { { 1, "x", 1 }, { 1, "y", 2 }, { 1, "z", 3 } }
        },
    };

    // JSONPath 子集
    struct JpCase { const char* json; const char* path; int expected; };
    inline constexpr JpCase JpCases[] = {
        {
            "{\"a\": {\"b\": [10, 20]}}", "$.a.b[1]", 20
        },
        {
            "{\"x\": 5, \"y\": 7}", "$.y", 7
        },
        {
            "{\"a\": [{\"v\": 3}]}", "$.a[0].v", 3
        },
        {
            "{\"a\": 1}", "$.b", -1
        },
    };

    // Brainfuck 解释器
    struct BfCase { const char* program; const char* input; int expectedChecksum; };
    inline constexpr BfCase BfCases[] = {
        {
            "+++.>++++.<<.", "", 7
        },
        {
            "++++[>++<-]>.", "", 8
        },
        {
            "++[>+++<-]>+.", "", 7
        },
        {
            ">,.<.", "AB", 65
        },
    };

    // Pratt 表达式求值
    struct PrCase { const char* expr; int expected; };
    inline constexpr PrCase PrCases[] = {
        {
            "1+2*3", 7
        },
        {
            "(1+2)*3", 9
        },
        {
            "10-3-2", 5
        },
        {
            "2*3+4*5", 26
        },
        {
            "8/2+1", 5
        },
        {
            "((7))", 7
        },
    };

}  // namespace ASL::Test
