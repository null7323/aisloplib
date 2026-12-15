// ============================================================================
//  第 530 批：脚本全局表内省
//  oracle：GlobalNames 含内建与脚本/宿主全局、HasGlobal 判定、
//  RemoveGlobal 后读取为 undefined 且相邻全局不受影响、缺失/空名安全失败。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound530()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    auto contains = [](const std::vector<String>& names, const char* target)
    {
        for (const String& name : names)
        {
            if (name == String(target)) { return true; }
        }
        return false;
    };

    CHECK_SECTION("本体530 / 内建全局");
    {
        ScriptEngine engine;
        CHECK(engine.HasGlobal(StringView("Math")));
        CHECK(engine.HasGlobal(StringView("JSON")));
        CHECK(engine.HasGlobal(StringView("print")));
        const std::vector<String> names = engine.GlobalNames();
        CHECK(!names.empty());
        CHECK(contains(names, "Math"));
        CHECK(contains(names, "JSON"));
        CHECK(contains(names, "fromCharCode"));
        CHECK(engine.HasGlobal(StringView("fromCharCode")));
    }

    CHECK_SECTION("本体530 / 脚本全局可见");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("var alpha = 1; function beta() { return 2; } 0"),
                         result));
        CHECK(result.Success);
        CHECK(engine.HasGlobal(StringView("alpha")));
        CHECK(engine.HasGlobal(StringView("beta")));
        CHECK(engine.GetGlobal(StringView("alpha")).AsNumber() == 1.0);
        CHECK(contains(engine.GlobalNames(), "alpha"));
        CHECK(contains(engine.GlobalNames(), "beta"));
    }

    CHECK_SECTION("本体530 / 删除全局");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("var alpha = 1; function beta() { return 2; } 0"),
                         result));
        CHECK(engine.RemoveGlobal(StringView("alpha")));
        CHECK(!engine.HasGlobal(StringView("alpha")));
        CHECK(engine.GetGlobal(StringView("alpha")).Type() == ScriptType::Undefined);
        CHECK(engine.HasGlobal(StringView("beta")));   // 相邻全局保留

        ScriptResult check;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("typeof alpha"), check));
        CHECK(check.Value.AsString() == String("undefined"));
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("typeof beta"), check));
        CHECK(check.Value.AsString() == String("function"));

        CHECK(!engine.RemoveGlobal(StringView("__xcl_missing_global__")));
        CHECK(!engine.RemoveGlobal(StringView("")));
    }

    CHECK_SECTION("本体530 / 宿主全局与索引修正");
    {
        ScriptEngine engine;
        engine.SetGlobal(StringView("hostA"), ScriptValue::Number(10.0));
        engine.SetGlobal(StringView("hostB"), ScriptValue::Number(20.0));
        engine.SetGlobal(StringView("hostC"), ScriptValue::Number(30.0));
        CHECK(engine.HasGlobal(StringView("hostB")));
        CHECK(engine.RemoveGlobal(StringView("hostB")));
        CHECK(!engine.HasGlobal(StringView("hostB")));
        CHECK(engine.GetGlobal(StringView("hostA")).AsNumber() == 10.0);
        CHECK(engine.GetGlobal(StringView("hostC")).AsNumber() == 30.0);

        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript, StringView("hostA + hostC"), result));
        CHECK(result.Success);
        CHECK(result.Value.AsNumber() == 40.0);

        // 重新设置已删除的名字会追加到末尾
        engine.SetGlobal(StringView("hostB"), ScriptValue::Number(5.0));
        CHECK(engine.HasGlobal(StringView("hostB")));
        CHECK(engine.GetGlobal(StringView("hostB")).AsNumber() == 5.0);
    }
}
