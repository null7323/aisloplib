// ============================================================================
//  第 529 批：互操作文本数组与字段改名/删除
//  oracle：FromTexts/ToTexts 往返与非字符串元素、FieldCount 的对象/数组/标量
//  分支、RenameField 保持插入序且拒绝缺失/空名、RemoveField 的幂等与失败路径。
// ============================================================================
#include "../ASL/Scripting/NativeInterop.h"

static void TestRound529()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    CHECK_SECTION("本体529 / 文本数组");
    {
        ScriptRuntime runtime;
        std::vector<String> texts;
        texts.push_back(String("alpha"));
        texts.push_back(String(""));
        texts.push_back(String("gamma"));
        ScriptValue array = Interop::FromTexts(runtime, texts);
        CHECK(array.Type() == ScriptType::Array);

        const std::vector<String> roundTrip = Interop::ToTexts(runtime, array);
        CHECK(roundTrip.size() == 3);
        CHECK(roundTrip[0] == String("alpha"));
        CHECK(roundTrip[1].IsEmpty());
        CHECK(roundTrip[2] == String("gamma"));

        // 非字符串元素转空串
        std::vector<ScriptValue> mixed;
        mixed.push_back(ScriptValue::Number(1.0));
        mixed.push_back(ScriptValue::Text(String("ok")));
        const ScriptValue mixedArray = runtime.CreateArray(mixed.data(), mixed.size());
        const std::vector<String> converted = Interop::ToTexts(runtime, mixedArray);
        CHECK(converted.size() == 2);
        CHECK(converted[0].IsEmpty());
        CHECK(converted[1] == String("ok"));

        // 非数组返回空
        CHECK(Interop::ToTexts(runtime, ScriptValue::Number(3.0)).empty());
        CHECK(Interop::FromTexts(runtime, {}).Type() == ScriptType::Array);
    }

    CHECK_SECTION("本体529 / FieldCount");
    {
        ScriptRuntime runtime;
        ScriptValue object = runtime.CreateObject();
        runtime.SetField(object, "a", ScriptValue::Number(1.0));
        runtime.SetField(object, "b", ScriptValue::Number(2.0));
        CHECK(Interop::FieldCount(runtime, object) == 2);

        std::vector<ScriptValue> items{ScriptValue::Number(1.0)};
        CHECK(Interop::FieldCount(runtime, runtime.CreateArray(items.data(), items.size())) == 0);
        CHECK(Interop::FieldCount(runtime, ScriptValue::Number(0.0)) == 0);
        CHECK(Interop::FieldCount(runtime, ScriptValue::Null()) == 0);
    }

    CHECK_SECTION("本体529 / RenameField");
    {
        ScriptRuntime runtime;
        ScriptValue object = runtime.CreateObject();
        runtime.SetField(object, "a", ScriptValue::Number(1.0));
        runtime.SetField(object, "b", ScriptValue::Number(2.0));

        CHECK(Interop::RenameField(runtime, object, String("a"), String("x")));
        const std::vector<String> keys = Interop::KeysOf(runtime, object);
        CHECK(keys.size() == 2);
        CHECK(keys[0] == String("x"));
        CHECK(keys[1] == String("b"));
        CHECK(Interop::FieldCount(runtime, object) == 2);

        // 改名保持值
        ScriptValue value;
        CHECK(Interop::TryGetField(runtime, object, "x", value));
        CHECK(value.AsNumber() == 1.0);

        CHECK(!Interop::RenameField(runtime, object, String("missing"), String("y")));
        CHECK(!Interop::RenameField(runtime, object, String("x"), String()));
        CHECK(!Interop::RenameField(runtime, object, String(), String("z")));
        CHECK(!Interop::RenameField(runtime, ScriptValue::Number(1.0),
                                    String("x"), String("y")));
    }

    CHECK_SECTION("本体529 / RemoveField");
    {
        ScriptRuntime runtime;
        ScriptValue object = runtime.CreateObject();
        runtime.SetField(object, "a", ScriptValue::Number(1.0));
        runtime.SetField(object, "b", ScriptValue::Number(2.0));

        CHECK(Interop::RemoveField(runtime, object, String("a")));
        CHECK(Interop::FieldCount(runtime, object) == 1);
        CHECK(!Interop::RemoveField(runtime, object, String("a")));
        CHECK(!Interop::RemoveField(runtime, object, String()));
        CHECK(!Interop::RemoveField(runtime, ScriptValue::Number(0.0), String("b")));

        const std::vector<String> keys = Interop::KeysOf(runtime, object);
        CHECK(keys.size() == 1);
        CHECK(keys[0] == String("b"));
    }
}
