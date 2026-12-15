// ============================================================================
//  第 526 批：字符串库补强（trim/子串/字符/码点/全部替换）
//  oracle：trimStart/trimEnd 只裁一侧、substring 的两端钳制与交换、
//  charAt/charCodeAt 的越界语义、fromCharCode/fromCodePoint 的 UTF-8 编码、
//  codePointAt 的解码与 undefined、replaceAll 的非重叠全替换。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound526()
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
    auto text = [&evaluate](const char* source, String& value) {
        ScriptResult result;
        if (!evaluate(source, result))
        {
            return false;
        }
        value = result.Value.AsString();
        return true;
    };
    auto number = [&evaluate](const char* source, Float64& value) {
        ScriptResult result;
        if (!evaluate(source, result))
        {
            return false;
        }
        value = result.Value.AsNumber();
        return true;
    };
    auto boolean = [&evaluate](const char* source, bool& value) {
        ScriptResult result;
        if (!evaluate(source, result))
        {
            return false;
        }
        value = result.Value.AsBoolean();
        return true;
    };

    CHECK_SECTION("本体526 / 单侧裁剪");
    {
        String value;
        CHECK(text("trimStart('  hi  ')", value));
        CHECK(value == String("hi  "));
        CHECK(text("trimEnd('  hi  ')", value));
        CHECK(value == String("  hi"));
        CHECK(text("trimStart('')", value));
        CHECK(value.IsEmpty());
        CHECK(text("trimEnd('   ')", value));
        CHECK(value.IsEmpty());
    }

    CHECK_SECTION("本体526 / substring");
    {
        String value;
        CHECK(text("substring('abcdef', 1, 4)", value));
        CHECK(value == String("bcd"));
        CHECK(text("substring('abcdef', 4, 1)", value));
        CHECK(value == String("bcd"));
        CHECK(text("substring('abcdef', -3, 2)", value));
        CHECK(value == String("ab"));
        CHECK(text("substring('abcdef', 2, 99)", value));
        CHECK(value == String("cdef"));
        CHECK(text("substring('abcdef', 2)", value));
        CHECK(value == String("cdef"));
        CHECK(text("substring('abc', 9, 12)", value));
        CHECK(value.IsEmpty());
    }

    CHECK_SECTION("本体526 / charAt 与 charCodeAt");
    {
        String value;
        CHECK(text("charAt('abc', 1)", value));
        CHECK(value == String("b"));
        CHECK(text("charAt('abc', 5)", value));
        CHECK(value.IsEmpty());
        CHECK(text("charAt('abc', -1)", value));
        CHECK(value.IsEmpty());
        CHECK(text("charAt('abc', 1.9)", value));
        CHECK(value == String("b"));

        Float64 code = 0.0;
        CHECK(number("charCodeAt('ABC', 0)", code));
        CHECK(code == 65.0);
        CHECK(number("charCodeAt('ABC', 2)", code));
        CHECK(code == 67.0);
        bool nan = false;
        CHECK(boolean("isNaN(charCodeAt('ABC', 3))", nan));
        CHECK(nan);
        CHECK(boolean("isNaN(charCodeAt('ABC', -1))", nan));
        CHECK(nan);
    }

    CHECK_SECTION("本体526 / fromCharCode");
    {
        String value;
        CHECK(text("fromCharCode(65, 66, 67)", value));
        CHECK(value == String("ABC"));
        CHECK(text("fromCharCode()", value));
        CHECK(value.IsEmpty());
        // U+4E2D 按 3 字节 UTF-8 编码
        CHECK(text("fromCharCode(20013)", value));
        CHECK(value == String("\xE4\xB8\xAD"));
        CHECK(value == String("中"));
        // 越界按 16 位取模：65536 + 65 -> 'A'
        CHECK(text("fromCharCode(65536 + 65)", value));
        CHECK(value == String("A"));
    }

    CHECK_SECTION("本体526 / 码点");
    {
        Float64 code = 0.0;
        CHECK(number("codePointAt('中', 0)", code));
        CHECK(code == 20013.0);
        CHECK(number("codePointAt('A', 0)", code));
        CHECK(code == 65.0);
        bool undefinedValue = false;
        CHECK(boolean("typeof codePointAt('A', 5) === 'undefined'", undefinedValue));
        CHECK(undefinedValue);

        String value;
        CHECK(text("fromCodePoint(20013)", value));
        CHECK(value == String("中"));
        CHECK(text("fromCodePoint(0x1F600)", value));
        CHECK(value == String("\xF0\x9F\x98\x80"));
        CHECK(text("fromCodePoint(65, 20013)", value));
        CHECK(value == String("A中"));
        // 非法码点被忽略
        CHECK(text("fromCodePoint(0x110000, 66)", value));
        CHECK(value == String("B"));
    }

    CHECK_SECTION("本体526 / replaceAll");
    {
        String value;
        CHECK(text("replaceAll('a-b-c', '-', '+')", value));
        CHECK(value == String("a+b+c"));
        CHECK(text("replaceAll('abc', 'x', 'y')", value));
        CHECK(value == String("abc"));
        CHECK(text("replaceAll('abc', '', 'y')", value));
        CHECK(value == String("abc"));
        // 非重叠替换：aaa 中替换 aa -> b，结果为 ba
        CHECK(text("replaceAll('aaa', 'aa', 'b')", value));
        CHECK(value == String("ba"));
        CHECK(text("replaceAll('aaaa', 'aa', 'b')", value));
        CHECK(value == String("bb"));
    }
}
