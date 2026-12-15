// ============================================================================
//  第 516 批：互操作字段读取便捷函数
//  oracle：TryGetField 的缺失/非对象判定、数值/文本字段的类型严格回退、
//  布尔字段的真值转换、显式 false/0 字段仍视为存在。
// ============================================================================
#include "../ASL/Scripting/NativeInterop.h"

static void TestRound516()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    ScriptRuntime runtime;
    ScriptValue object = runtime.CreateObject();
    runtime.SetField(object, "n", ScriptValue::Number(3.5));
    runtime.SetField(object, "s", ScriptValue::Text(String("hi")));
    runtime.SetField(object, "b", ScriptValue::Boolean(false));
    runtime.SetField(object, "z", ScriptValue::Number(0.0));

    CHECK_SECTION("本体516 / TryGetField");
    {
        ScriptValue value;
        CHECK(Interop::TryGetField(runtime, object, String("n"), value));
        CHECK(value.AsNumber() == 3.5);
        CHECK(Interop::TryGetField(runtime, object, String("b"), value));
        CHECK(value.IsBoolean() && !value.AsBoolean());
        CHECK(!Interop::TryGetField(runtime, object, String("missing"), value));
        CHECK(!Interop::TryGetField(runtime, ScriptValue::Number(1), String("n"), value));
    }

    CHECK_SECTION("本体516 / 数值与文本");
    {
        CHECK(Interop::GetNumberField(runtime, object, String("n")) == 3.5);
        CHECK(Interop::GetNumberField(runtime, object, String("s"), -1.0) == -1.0);
        CHECK(Interop::GetNumberField(runtime, object, String("missing"), 9.0) == 9.0);
        CHECK(Interop::GetNumberField(runtime, object, String("z")) == 0.0);

        CHECK(Interop::GetTextField(runtime, object, String("s")) == String("hi"));
        CHECK(Interop::GetTextField(runtime, object, String("n"), String("x")) == String("x"));
        CHECK(Interop::GetTextField(runtime, object, String("missing"), String("d")) ==
              String("d"));
    }

    CHECK_SECTION("本体516 / 布尔");
    {
        CHECK(!Interop::GetBoolField(runtime, object, String("b"), true));
        CHECK(Interop::GetBoolField(runtime, object, String("n")));
        CHECK(Interop::GetBoolField(runtime, object, String("z")) == false);
        CHECK(Interop::GetBoolField(runtime, object, String("missing"), true));
        CHECK(!Interop::GetBoolField(runtime, ScriptValue::Null(), String("b"), false));
    }
}
