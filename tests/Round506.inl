// ============================================================================
//  第 506 批：脚本函数内省与按名调用
//  oracle：IsCallable 识别脚本/宿主函数、CallableArity 返回形参个数并对
//  宿主函数返回 -1、InvokeByName 按全局名调用脚本函数、缺失/非函数名失败。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"
#include "../ASL/Scripting/NativeInterop.h"

static void TestRound506()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    ScriptEngine engine;
    engine.RegisterFunction("hostEcho", [](ScriptRuntime&, const ScriptValue* arguments,
                                           SizeType count) {
        return count > 0 ? arguments[0] : ScriptValue::Undefined();
    });

    const char* source =
        "function add(a, b) { return a + b; }"
        "function zero() { return 9; }"
        "var notFunction = 3;";
    const ScriptModule module = engine.Compile(ScriptLanguage::JavaScript,
                                                StringView(source));
    CHECK(module.Success);
    ScriptResult executed;
    CHECK(engine.Execute(module, executed));

    CHECK_SECTION("本体506 / 可调用性与形参个数");
    {
        const ScriptValue add = engine.GetGlobal(StringView("add"));
        CHECK(Interop::IsCallable(add));
        CHECK(Interop::CallableArity(engine.Runtime(), add) == 2);

        const ScriptValue zero = engine.GetGlobal(StringView("zero"));
        CHECK(Interop::IsCallable(zero));
        CHECK(Interop::CallableArity(engine.Runtime(), zero) == 0);

        const ScriptValue native = engine.GetGlobal(StringView("hostEcho"));
        CHECK(Interop::IsCallable(native));
        CHECK(Interop::CallableArity(engine.Runtime(), native) == -1);

        const ScriptValue number = engine.GetGlobal(StringView("notFunction"));
        CHECK(!Interop::IsCallable(number));
        CHECK(Interop::CallableArity(engine.Runtime(), number) == -1);
    }

    CHECK_SECTION("本体506 / InvokeByName");
    {
        ScriptResult result;
        CHECK(engine.InvokeByName(module, StringView("add"),
                                  {ScriptValue::Number(2), ScriptValue::Number(3)},
                                  result));
        CHECK(result.Success);
        CHECK(result.Value.AsNumber() == 5.0);

        CHECK(engine.InvokeByName(module, StringView("zero"), result));
        CHECK(result.Value.AsNumber() == 9.0);

        CHECK(engine.InvokeByName(module, StringView("hostEcho"),
                                  {ScriptValue::Text(String("hi"))}, result));
        CHECK(result.Value.AsString() == String("hi"));
    }

    CHECK_SECTION("本体506 / 失败路径");
    {
        ScriptResult result;
        CHECK(!engine.InvokeByName(module, StringView("missing"), result));
        CHECK(!result.Success);
        CHECK(result.Error.Contains(String("not callable")));

        CHECK(!engine.InvokeByName(module, StringView("notFunction"), result));
        CHECK(!result.Success);
        CHECK(result.Error.Contains(String("not callable")));
    }
}
