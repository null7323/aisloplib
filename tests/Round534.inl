// ============================================================================
//  第 534 批：Object/Array/Number 标准库补强
//  oracle：fromEntries 的键值对筛选与插入序、hasOwn 的对象/数组分支、
//  Array.of/Array.from 的复制与字符串拆分、Number.isInteger/isSafeInteger
//  的类型与边界。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound534()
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
    auto boolean = [&evaluate](const char* source, bool& value) {
        ScriptResult result;
        if (!evaluate(source, result))
        {
            return false;
        }
        value = result.Value.AsBoolean();
        return true;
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

    CHECK_SECTION("本体534 / Object.fromEntries");
    {
        Float64 value = 0.0;
        CHECK(number("Object.fromEntries([['a', 1], ['b', 2]]).a", value));
        CHECK(value == 1.0);
        CHECK(number("Object.fromEntries([['a', 1], ['b', 2]]).b", value));
        CHECK(value == 2.0);
        String keys;
        CHECK(text("join(keys(Object.fromEntries([['a',1],['b',2]])), ',')", keys));
        CHECK(keys == String("a,b"));
        // 畸形条目被忽略
        CHECK(number("keys(Object.fromEntries([['x', 1], ['y'], 5])).length", value));
        CHECK(value == 1.0);
        CHECK(number("keys(Object.fromEntries(5)).length", value));
        CHECK(value == 0.0);
    }

    CHECK_SECTION("本体534 / Object.hasOwn");
    {
        bool flag = false;
        CHECK(boolean("Object.hasOwn({a: 1}, 'a')", flag));
        CHECK(flag);
        CHECK(boolean("Object.hasOwn({a: 1}, 'b')", flag));
        CHECK(!flag);
        CHECK(boolean("Object.hasOwn([10, 20], 0)", flag));
        CHECK(flag);
        CHECK(boolean("Object.hasOwn([10, 20], 5)", flag));
        CHECK(!flag);
        CHECK(boolean("Object.hasOwn('abc', 1)", flag));
        CHECK(flag);
    }

    CHECK_SECTION("本体534 / Array.of 与 Array.from");
    {
        Float64 value = 0.0;
        CHECK(number("Array.of(1, 2, 3).length", value));
        CHECK(value == 3.0);
        CHECK(number("Array.of(1, 2, 3)[2]", value));
        CHECK(value == 3.0);
        CHECK(number("Array.of().length", value));
        CHECK(value == 0.0);

        CHECK(number("Array.from([4, 5]).length", value));
        CHECK(value == 2.0);
        CHECK(number("Array.from([4, 5])[1]", value));
        CHECK(value == 5.0);
        CHECK(number("Array.from('abc').length", value));
        CHECK(value == 3.0);
        String joined;
        CHECK(text("join(Array.from('abc'), '-')", joined));
        CHECK(joined == String("a-b-c"));
        CHECK(number("Array.from(42).length", value));
        CHECK(value == 0.0);
        // 复制而非别名：修改副本不影响源
        CHECK(number("var src = [1]; var copy = Array.from(src); copy[0] = 9; src[0]", value));
        CHECK(value == 1.0);
    }

    CHECK_SECTION("本体534 / Number 整数判定");
    {
        bool flag = false;
        CHECK(boolean("Number.isInteger(3)", flag));
        CHECK(flag);
        CHECK(boolean("Number.isInteger(-3)", flag));
        CHECK(flag);
        CHECK(boolean("Number.isInteger(3.5)", flag));
        CHECK(!flag);
        CHECK(boolean("Number.isInteger('3')", flag));
        CHECK(!flag);
        CHECK(boolean("Number.isInteger(1 / 0)", flag));
        CHECK(!flag);
        CHECK(boolean("Number.isInteger(0 / 0)", flag));
        CHECK(!flag);

        CHECK(boolean("Number.isSafeInteger(9007199254740991)", flag));
        CHECK(flag);
        CHECK(boolean("Number.isSafeInteger(9007199254740992)", flag));
        CHECK(!flag);
        CHECK(boolean("Number.isSafeInteger(-9007199254740991)", flag));
        CHECK(flag);
        CHECK(boolean("Number.isSafeInteger(1.5)", flag));
        CHECK(!flag);
    }
}
