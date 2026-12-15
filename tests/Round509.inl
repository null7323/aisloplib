// ============================================================================
//  第 509 批：脚本 in 运算符
//  oracle：对象字段名判定、数组下标与 length、字符串下标、缺失键为 false、
//  非容器恒 false、与相等运算的组合优先级。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound509()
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

    CHECK_SECTION("本体509 / 对象");
    {
        ScriptResult result;
        CHECK(evaluate("'a' in {a: 1}", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("'b' in {a: 1}", result));
        CHECK(!result.Value.AsBoolean());
        CHECK(evaluate("var o = {}; 'x' in o", result));
        CHECK(!result.Value.AsBoolean());
        CHECK(evaluate("'length' in {length: 2}", result));
        CHECK(result.Value.AsBoolean());
    }

    CHECK_SECTION("本体509 / 数组与字符串");
    {
        ScriptResult result;
        CHECK(evaluate("0 in [10, 20]", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("1 in [10, 20]", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("2 in [10, 20]", result));
        CHECK(!result.Value.AsBoolean());
        CHECK(evaluate("'1' in [10, 20]", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("'length' in [10]", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("'1' in 'abc'", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("'3' in 'abc'", result));
        CHECK(!result.Value.AsBoolean());
    }

    CHECK_SECTION("本体509 / 非容器与组合");
    {
        ScriptResult result;
        CHECK(evaluate("'a' in 42", result));
        CHECK(!result.Value.AsBoolean());
        CHECK(evaluate("'a' in null", result));
        CHECK(!result.Value.AsBoolean());
        CHECK(evaluate("('a' in {a: 1}) === true", result));
        CHECK(result.Value.AsBoolean());
        CHECK(evaluate("var o = {k: 1}; var hit = 'k' in o; hit ? 7 : 8", result));
        CHECK(result.Value.AsNumber() == 7.0);
    }
}
