// ============================================================================
//  第 493 批：脚本值与 JSON 文本互转
//  oracle：对象/数组/布尔/null 的脚本 → JSON → 脚本往返、pretty 缩进、
//  非法 JSON 失败且错误非空、UTF-8 文本保真。
// ============================================================================
#include "../ASL/Scripting/NativeInterop.h"

static void TestRound493()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    CHECK_SECTION("本体493 / 对象往返");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("({ name: 'ann', tags: ['a','b'], n: 3 })"),
                         result));
        CHECK(result.Success);
        ScriptRuntime& runtime = engine.Runtime();

        const String json = Interop::ToJsonText(runtime, result.Value);
        CHECK(json.Length() > 0);
        CHECK(json.IndexOf(StringView("ann")) != InvalidIndex);
        CHECK(json.IndexOf(StringView("tags")) != InvalidIndex);

        ScriptValue restored;
        String error;
        CHECK(Interop::FromJsonText(runtime, json, restored, error));
        CHECK(error.IsEmpty());
        CHECK(Interop::GetPath(runtime, restored, StringView("name")).AsString() ==
              String("ann"));
        CHECK(Interop::GetPath(runtime, restored, StringView("n")).AsNumber() == 3.0);
        CHECK(Interop::GetPath(runtime, restored,
                              StringView("tags.length")).AsNumber() == 2.0);
        CHECK(Interop::GetPath(runtime, restored, StringView("tags.1")).AsString() ==
              String("b"));
    }

    CHECK_SECTION("本体493 / 数组与缩进");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript, StringView("[1, 2, 3]"), result));
        CHECK(result.Success);
        ScriptRuntime& runtime = engine.Runtime();

        const String compact = Interop::ToJsonText(runtime, result.Value);
        CHECK(compact.IndexOf(StringView("1")) != InvalidIndex);
        const String pretty = Interop::ToJsonText(runtime, result.Value, true);
        CHECK(pretty.IndexOf(StringView("\n")) != InvalidIndex);
        CHECK(pretty.Length() > compact.Length());

        ScriptValue restored;
        String error;
        CHECK(Interop::FromJsonText(runtime, String("[10, 20, 30]"), restored, error));
        CHECK(error.IsEmpty());
        CHECK(Interop::GetPath(runtime, restored, StringView("length")).AsNumber() == 3.0);
        CHECK(Interop::GetPath(runtime, restored, StringView("2")).AsNumber() == 30.0);
    }

    CHECK_SECTION("本体493 / 布尔与 null");
    {
        ScriptRuntime runtime;
        ScriptValue value;
        String error;
        CHECK(Interop::FromJsonText(runtime,
                                    String("{\"ok\":true,\"x\":null,\"text\":\"中文\"}"),
                                    value, error));
        CHECK(error.IsEmpty());
        CHECK(Interop::GetPath(runtime, value, StringView("ok")).AsBoolean());
        CHECK(Interop::GetPath(runtime, value, StringView("x")).Type() ==
              ScriptType::Null);
        CHECK(Interop::GetPath(runtime, value, StringView("text")).AsString() ==
              String("中文"));

        const String json = Interop::ToJsonText(runtime, value);
        CHECK(json.IndexOf(StringView("true")) != InvalidIndex);
        CHECK(json.IndexOf(StringView("null")) != InvalidIndex);
    }

    CHECK_SECTION("本体493 / 非法 JSON");
    {
        ScriptRuntime runtime;
        const ScriptValue original = ScriptValue::Number(7);
        ScriptValue value = original;
        String error;
        CHECK(!Interop::FromJsonText(runtime, String("{bad"), value, error));
        CHECK(!error.IsEmpty());
        CHECK(value.AsNumber() == 7.0);   // 失败不覆盖输出
    }
}
