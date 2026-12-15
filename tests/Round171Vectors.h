// 由 tools/round171_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // sprintf 子集格式化
    struct SpfCase { const char* format; int i1; const char* s1; const char* expected; };
    inline constexpr SpfCase SpfCases[] = {
        {
            "%d", 42, "", "42"
        },
        {
            "0x%x", 255, "", "0xff"
        },
        {
            "[%s]", 0, "abc", "[abc]"
        },
        {
            "%d%%", 7, "", "7%"
        },
        {
            "%s=%d", 9, "n", "n=9"
        },
        {
            "%%%d%%", 5, "", "%5%"
        },
    };

    // 时长格式化
    struct DurCase { long long millis; const char* expected; };
    inline constexpr DurCase DurCases[] = {
        {
            0LL, "0.000s"
        },
        {
            456LL, "0.456s"
        },
        {
            1234LL, "1.234s"
        },
        {
            61000LL, "1m01.000s"
        },
        {
            3684456LL, "1h01m24.456s"
        },
        {
            -2500LL, "-2.500s"
        },
    };

    // 复数规则
    struct PlrCase { long long count; const char* expected; };
    inline constexpr PlrCase PlrCases[] = {
        {
            0LL, "many"
        },
        {
            1LL, "one"
        },
        {
            2LL, "many"
        },
        {
            5LL, "many"
        },
        {
            11LL, "many"
        },
        {
            21LL, "many"
        },
        {
            100LL, "many"
        },
    };

    // Mustache 模板替换
    struct MstacheCase { const char* tmpl; const char* key; const char* value; const char* expected; };
    inline constexpr MstacheCase MstacheCases[] = {
        {
            "Hello, {{name}}!", "name", "World", "Hello, World!"
        },
        {
            "{{a}}{{a}}", "a", "x", "xx"
        },
        {
            "no vars", "a", "x", "no vars"
        },
        {
            "[{{k}}]", "k", "", "[]"
        },
    };

}  // namespace ASL::Test
