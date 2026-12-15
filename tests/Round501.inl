// ============================================================================
//  第 501 批：for...in 键枚举
//  oracle：对象按字段插入序产出键名、数组产出下标文本且均为字符串、
//  空对象/非容器不进入循环、break/continue 正常、键数组为快照
//  （循环体内追加数组元素不影响本轮迭代）。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound501()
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

    CHECK_SECTION("本体501 / 对象键枚举");
    {
        ScriptResult result;
        CHECK(evaluate("var o = {a: 1, b: 2, c: 3};"
                       "var s = 0;"
                       "for (var k in o) { s += o[k]; }"
                       "s", result));
        CHECK(result.Value.AsNumber() == 6.0);

        CHECK(evaluate("var o = {x: 1, y: 2};"
                       "var r = '';"
                       "for (var k in o) { r += k; }"
                       "r", result));
        CHECK(result.Value.AsString() == String("xy"));
    }

    CHECK_SECTION("本体501 / 数组下标与类型");
    {
        ScriptResult result;
        CHECK(evaluate("var a = [10, 20, 30];"
                       "var s = 0;"
                       "for (var k in a) { s += a[k]; }"
                       "s", result));
        CHECK(result.Value.AsNumber() == 60.0);

        CHECK(evaluate("var a = [7];"
                       "var allText = true;"
                       "for (var k in a) { allText = allText && typeof k === 'string'; }"
                       "allText", result));
        CHECK(result.Value.AsBoolean());
    }

    CHECK_SECTION("本体501 / 边界");
    {
        ScriptResult result;
        CHECK(evaluate("var n = 0; for (var k in {}) { n++; } n", result));
        CHECK(result.Value.AsNumber() == 0.0);

        CHECK(evaluate("var n = 0; for (var k in null) { n++; } n", result));
        CHECK(result.Value.AsNumber() == 0.0);

        CHECK(evaluate("var n = 0; for (var k in 42) { n++; } n", result));
        CHECK(result.Value.AsNumber() == 0.0);
    }

    CHECK_SECTION("本体501 / 控制流与快照");
    {
        ScriptResult result;
        CHECK(evaluate("var o = {a: 1, b: 2, c: 3};"
                       "var s = 0;"
                       "for (var k in o) { if (k === 'b') { continue; } s += o[k]; }"
                       "s", result));
        CHECK(result.Value.AsNumber() == 4.0);

        CHECK(evaluate("var o = {a: 1, b: 2};"
                       "var r = '';"
                       "for (var k in o) { r += k; if (k === 'a') { break; } }"
                       "r", result));
        CHECK(result.Value.AsString() == String("a"));

        // 键数组是进入循环时的快照：循环体追加元素不会延长迭代
        CHECK(evaluate("var a = [1, 2];"
                       "var n = 0;"
                       "for (var k in a) { n++; push(a, 3); }"
                       "n", result));
        CHECK(result.Value.AsNumber() == 2.0);
    }
}
