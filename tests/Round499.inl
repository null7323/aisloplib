// ============================================================================
//  第 499 批：Object/Array/Number 命名空间补强
//  oracle：Object.entries 对象/数组、Object.assign 覆盖与多源、Array.isArray、
//  Number.isFinite/isNaN 只认 Number、Number.parseInt/parseFloat 复用全局实现。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound499()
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

    CHECK_SECTION("本体499 / Object.entries");
    {
        ScriptResult result;
        CHECK(evaluate("Object.entries({a:1,b:2}).length", result));
        CHECK(result.Value.AsNumber() == 2.0);

        CHECK(evaluate("Object.entries({a:1})[0][0]", result));
        CHECK(result.Value.AsString() == String("a"));
        CHECK(evaluate("Object.entries({a:1})[0][1]", result));
        CHECK(result.Value.AsNumber() == 1.0);

        CHECK(evaluate("Object.entries(['x','y'])[1][1]", result));
        CHECK(result.Value.AsString() == String("y"));
        CHECK(evaluate("Object.entries(['x','y'])[1][0]", result));
        CHECK(result.Value.AsString() == String("1"));
    }

    CHECK_SECTION("本体499 / Object.assign");
    {
        ScriptResult result;
        CHECK(evaluate("Object.assign({a:1},{b:2},{c:3}).c", result));
        CHECK(result.Value.AsNumber() == 3.0);
        CHECK(evaluate("Object.assign({a:1},{a:9}).a", result));
        CHECK(result.Value.AsNumber() == 9.0);
        CHECK(evaluate("Object.keys(Object.assign({},{m:1},{n:2})).length", result));
        CHECK(result.Value.AsNumber() == 2.0);
    }

    CHECK_SECTION("本体499 / Array 与 Number 命名空间");
    {
        ScriptResult result;
        CHECK(evaluate("Array.isArray([1,2])", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("Array.isArray('x')", result));
        CHECK(!result.Value.AsBoolean());
        CHECK(evaluate("Array.isArray({length:0})", result));
        CHECK(!result.Value.AsBoolean());

        CHECK(evaluate("Number.isFinite(1)", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("Number.isFinite(Infinity)", result));
        CHECK(!result.Value.AsBoolean());
        CHECK(evaluate("Number.isFinite('1')", result));
        CHECK(!result.Value.AsBoolean());
        CHECK(evaluate("Number.isNaN(0/0)", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("Number.isNaN('x')", result));
        CHECK(!result.Value.AsBoolean());

        CHECK(evaluate("Number.parseInt('42px')", result));
        CHECK(result.Value.AsNumber() == 42.0);
        CHECK(evaluate("Number.parseFloat('3.5x')", result));
        CHECK(result.Value.AsNumber() == 3.5);
    }
}
