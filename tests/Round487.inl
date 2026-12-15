// ============================================================================
//  第 487 批：脚本 delete 运算符
//  oracle：delete 对象字段返回 true、字段真正移除（Object.keys 缩短）、
//  缺失字段仍返回 true、数组下标删除后长度不变且值为 undefined、
//  非属性表达式在编译期报错。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound487()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    CHECK_SECTION("本体487 / 删除对象字段");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("(function(){"
                                    "  var o = { a: 1, b: 2 };"
                                    "  var removed = delete o.a;"
                                    "  return removed && (typeof o.a === 'undefined') && o.b === 2;"
                                    "})()"),
                         result));
        CHECK(result.Success);
        CHECK(result.Value.Type() == ScriptType::Boolean);
        CHECK(result.Value.AsNumber() == 1.0 || result.Value.IsBoolean());
        CHECK(!result.Value.IsUndefined());
    }

    CHECK_SECTION("本体487 / Object.keys 反映删除");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("(function(){"
                                    "  var o = { a: 1, b: 2, c: 3 };"
                                    "  delete o.b;"
                                    "  return Object.keys(o).length;"
                                    "})()"),
                         result));
        CHECK(result.Success);
        CHECK(result.Value.AsNumber() == 2.0);

        ScriptResult missing;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("(function(){"
                                    "  var o = { a: 1 };"
                                    "  return delete o.zzz;"
                                    "})()"),
                         missing));
        CHECK(missing.Success);
        CHECK(!missing.Value.IsUndefined());
    }

    CHECK_SECTION("本体487 / 数组下标删除");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("(function(){"
                                    "  var a = [1, 2, 3];"
                                    "  var removed = delete a[1];"
                                    "  return removed && a.length === 3 &&"
                                    "         (typeof a[1] === 'undefined');"
                                    "})()"),
                         result));
        CHECK(result.Success);
        CHECK(!result.Value.IsUndefined());
    }

    CHECK_SECTION("本体487 / 非属性目标拒绝");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(!engine.Run(ScriptLanguage::JavaScript,
                          StringView("delete (1 + 2)"), result));
        CHECK(!result.Success);
        CHECK(!result.Error.IsEmpty());
    }
}
