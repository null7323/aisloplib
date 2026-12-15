// ============================================================================
//  第 525 批：复合赋值运算符扩充
//  oracle：**= 与位运算/移位复合赋值的数值结果、字段与下标的写回、
//  ||= / &&= / ??= 的短路语义（短路时右值不求值）、赋值表达式返回新值。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound525()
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
    auto number = [&evaluate](const char* source, Float64& value) {
        ScriptResult result;
        if (!evaluate(source, result))
        {
            return false;
        }
        value = result.Value.AsNumber();
        return true;
    };

    CHECK_SECTION("本体525 / 算术与位运算");
    {
        Float64 value = 0.0;
        CHECK(number("var a = 2; a **= 3; a", value));
        CHECK(value == 8.0);
        CHECK(number("var a = 5; a &= 3; a", value));
        CHECK(value == 1.0);
        CHECK(number("var a = 5; a |= 8; a", value));
        CHECK(value == 13.0);
        CHECK(number("var a = 5; a ^= 3; a", value));
        CHECK(value == 6.0);
        CHECK(number("var a = 5; a %= 3; a", value));
        CHECK(value == 2.0);
    }

    CHECK_SECTION("本体525 / 移位复合");
    {
        Float64 value = 0.0;
        CHECK(number("var a = 1; a <<= 4; a", value));
        CHECK(value == 16.0);
        CHECK(number("var a = 16; a >>= 2; a", value));
        CHECK(value == 4.0);
        CHECK(number("var a = -1; a >>>= 0; a", value));
        CHECK(value == 4294967295.0);
        CHECK(number("var a = -8; a >>= 1; a", value));
        CHECK(value == -4.0);
    }

    CHECK_SECTION("本体525 / 字段与下标");
    {
        Float64 value = 0.0;
        CHECK(number("var o = {x: 5}; o.x &= 3; o.x", value));
        CHECK(value == 1.0);
        CHECK(number("var o = {x: 2}; o.x **= 3; o.x", value));
        CHECK(value == 8.0);
        CHECK(number("var a = [5]; a[0] |= 2; a[0]", value));
        CHECK(value == 7.0);
        CHECK(number("var a = [1]; a[0] <<= 3; a[0]", value));
        CHECK(value == 8.0);
        CHECK(number("var o = {x: 3}; o.x ^= 1; o.x", value));
        CHECK(value == 2.0);
    }

    CHECK_SECTION("本体525 / 逻辑短路复合");
    {
        Float64 value = 0.0;
        CHECK(number("var s = 0; s ||= 7; s", value));
        CHECK(value == 7.0);
        CHECK(number("var s = 3; s ||= 9; s", value));
        CHECK(value == 3.0);
        CHECK(number("var t = 3; t &&= 4; t", value));
        CHECK(value == 4.0);
        CHECK(number("var t = 0; t &&= 5; t", value));
        CHECK(value == 0.0);
        CHECK(number("var n = null; n ?" "?= 5; n", value));
        CHECK(value == 5.0);
        CHECK(number("var n = 0; n ?" "?= 9; n", value));
        CHECK(value == 0.0);

        // 短路时右值不求值：c 保持 0
        CHECK(number("var c = 0; var a = 1; a ||= (c = 5); c", value));
        CHECK(value == 0.0);
        CHECK(number("var c = 0; var a = 0; a &&= (c = 5); c", value));
        CHECK(value == 0.0);
        CHECK(number("var c = 0; var a = 2; a ?" "?= (c = 5); c", value));
        CHECK(value == 0.0);
    }

    CHECK_SECTION("本体525 / 字段短路与返回值");
    {
        Float64 value = 0.0;
        CHECK(number("var o = {x: 0}; o.x ||= 4; o.x", value));
        CHECK(value == 4.0);
        CHECK(number("var o = {x: 0}; o.x &&= 4; o.x", value));
        CHECK(value == 0.0);
        CHECK(number("var o = {x: null}; o.x ?" "?= 6; o.x", value));
        CHECK(value == 6.0);
        // 复合赋值表达式本身返回新值
        CHECK(number("var b = 2; var c = (b **= 3); c", value));
        CHECK(value == 8.0);
        CHECK(number("var b = 5; var c = (b &= 1); c", value));
        CHECK(value == 1.0);
    }
}
