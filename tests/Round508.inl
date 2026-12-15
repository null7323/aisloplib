// ============================================================================
//  第 508 批：互操作深拷贝与字段合并
//  oracle：对象/数组逐层拷贝且与原值互不影响、标量原样、深度上限截断、
//  合并的覆盖/保留策略、非对象合并返回 0、自合并安全、KeysOf 插入序。
// ============================================================================
#include "../ASL/Scripting/NativeInterop.h"

static void TestRound508()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    ScriptRuntime runtime;

    auto fieldOf = [&runtime](const ScriptValue& object, const char* name) {
        for (const auto& field : Interop::ToFields(runtime, object))
        {
            if (field.first == String(name)) { return field.second; }
        }
        return ScriptValue::Undefined();
    };

    ScriptValue source = runtime.CreateObject();
    runtime.SetField(source, "a", ScriptValue::Number(1));
    ScriptValue inner = runtime.CreateObject();
    runtime.SetField(inner, "x", ScriptValue::Number(2));
    runtime.SetField(source, "inner", inner);
    std::vector<ScriptValue> elements;
    elements.push_back(ScriptValue::Number(10));
    elements.push_back(ScriptValue::Number(20));
    const ScriptValue array = runtime.CreateArray(elements.data(), elements.size());
    runtime.SetField(source, "arr", array);

    CHECK_SECTION("本体508 / 对象深拷贝");
    {
        const ScriptValue clone = Interop::CloneValue(runtime, source);
        CHECK(clone.Type() == ScriptType::Object);
        CHECK(clone.HandleValue() != source.HandleValue());
        CHECK(fieldOf(clone, "a").AsNumber() == 1.0);
        CHECK(fieldOf(clone, "inner").HandleValue() != inner.HandleValue());
        CHECK(fieldOf(fieldOf(clone, "inner"), "x").AsNumber() == 2.0);

        runtime.SetField(clone, "a", ScriptValue::Number(9));
        runtime.SetField(fieldOf(clone, "inner"), "x", ScriptValue::Number(5));
        CHECK(fieldOf(source, "a").AsNumber() == 1.0);
        CHECK(fieldOf(inner, "x").AsNumber() == 2.0);
    }

    CHECK_SECTION("本体508 / 数组与标量");
    {
        const ScriptValue clone = Interop::CloneValue(runtime, source);
        const ScriptValue clonedArray = fieldOf(clone, "arr");
        CHECK(clonedArray.HandleValue() != array.HandleValue());
        runtime.SetIndex(clonedArray, ScriptValue::Number(0), ScriptValue::Number(99));
        CHECK(runtime.GetIndex(array, ScriptValue::Number(0)).AsNumber() == 10.0);
        CHECK(runtime.GetIndex(clonedArray, ScriptValue::Number(0)).AsNumber() == 99.0);

        const ScriptValue scalar = ScriptValue::Number(3.5);
        CHECK(Interop::CloneValue(runtime, scalar).AsNumber() == 3.5);
        const ScriptValue limited = Interop::CloneValue(runtime, source, 0);
        CHECK(limited.HandleValue() == source.HandleValue());
    }

    CHECK_SECTION("本体508 / 循环引用与合并");
    {
        runtime.SetField(source, "self", source);
        const ScriptValue clone = Interop::CloneValue(runtime, source, 6);
        CHECK(clone.Type() == ScriptType::Object);
        CHECK(fieldOf(clone, "a").AsNumber() == 1.0);

        ScriptValue target = runtime.CreateObject();
        runtime.SetField(target, "a", ScriptValue::Number(1));
        ScriptValue patch = runtime.CreateObject();
        runtime.SetField(patch, "a", ScriptValue::Number(9));
        runtime.SetField(patch, "b", ScriptValue::Number(2));
        CHECK(Interop::MergeFields(runtime, target, patch, true) == 2);
        CHECK(fieldOf(target, "a").AsNumber() == 9.0);
        CHECK(fieldOf(target, "b").AsNumber() == 2.0);

        ScriptValue keep = runtime.CreateObject();
        runtime.SetField(keep, "a", ScriptValue::Number(1));
        CHECK(Interop::MergeFields(runtime, keep, patch, false) == 1);
        CHECK(fieldOf(keep, "a").AsNumber() == 1.0);
        CHECK(fieldOf(keep, "b").AsNumber() == 2.0);

        CHECK(Interop::MergeFields(runtime, ScriptValue::Number(1), patch) == 0);
        CHECK(Interop::MergeFields(runtime, target, target, true) ==
              static_cast<SizeType>(Interop::KeysOf(runtime, target).size()));
    }

    CHECK_SECTION("本体508 / 键名顺序");
    {
        const std::vector<String> keys = Interop::KeysOf(runtime, source);
        CHECK(keys.size() == 4);   // a / inner / arr / self
        CHECK(keys.size() >= 3 && keys[0] == String("a"));
        CHECK(keys.size() >= 3 && keys[1] == String("inner"));
        CHECK(keys.size() >= 3 && keys[2] == String("arr"));
        CHECK(Interop::KeysOf(runtime, ScriptValue::Number(1)).empty());
    }
}
