// ============================================================================
//  第 517 批：字符串/数组 includes、前后缀、lastIndexOf 与 pad
//  oracle：includes 字符串与数组分支、startsWith/endsWith 非字符串安全、
//  lastIndexOf 字符串/数组与未命中、padStart/padEnd 的截断/循环填充/空 pad。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound517()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    auto evaluate = [](const char* source, ScriptResult& result) {
        ScriptEngine engine;
        if (!engine.Run(ScriptLanguage::JavaScript, StringView(source), result))
        {
            return false;
        }
        return result.Success;
    };

    CHECK_SECTION("本体517 / includes");
    {
        ScriptResult result;
        CHECK(evaluate("includes('hello', 'ell')", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("includes('hello', 'z')", result));
        CHECK(!result.Value.AsBoolean());
        CHECK(evaluate("includes([1, 2, 3], 2)", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("includes([1, 2], '1')", result));
        CHECK(!result.Value.AsBoolean());
    }

    CHECK_SECTION("本体517 / startsWith 与 endsWith");
    {
        ScriptResult result;
        CHECK(evaluate("startsWith('hello', 'he')", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("endsWith('hello', 'lo')", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("startsWith('hello', 'lo')", result));
        CHECK(!result.Value.AsBoolean());
        CHECK(evaluate("startsWith(1, '1')", result));
        CHECK(!result.Value.AsBoolean());
    }

    CHECK_SECTION("本体517 / lastIndexOf");
    {
        ScriptResult result;
        CHECK(evaluate("lastIndexOf('a.b.c', '.')", result));
        CHECK(result.Value.AsNumber() == 3.0);
        CHECK(evaluate("lastIndexOf('abc', 'z')", result));
        CHECK(result.Value.AsNumber() == -1.0);
        CHECK(evaluate("lastIndexOf([1, 2, 1], 1)", result));
        CHECK(result.Value.AsNumber() == 2.0);
        CHECK(evaluate("lastIndexOf([1, 2], '1')", result));
        CHECK(result.Value.AsNumber() == -1.0);
    }

    CHECK_SECTION("本体517 / padStart 与 padEnd");
    {
        ScriptResult result;
        CHECK(evaluate("padStart('5', 3, '0')", result));
        CHECK(result.Value.AsString() == String("005"));
        CHECK(evaluate("padStart('abc', 2)", result));
        CHECK(result.Value.AsString() == String("abc"));
        CHECK(evaluate("padStart('x', 4)", result));
        CHECK(result.Value.AsString() == String("   x"));
        CHECK(evaluate("padEnd('5', 3, '0')", result));
        CHECK(result.Value.AsString() == String("500"));
        CHECK(evaluate("padEnd('ab', 5, '12')", result));
        CHECK(result.Value.AsString() == String("ab121"));
        CHECK(evaluate("padStart('5', 3, '')", result));
        CHECK(result.Value.AsString() == String("  5"));
    }
}
