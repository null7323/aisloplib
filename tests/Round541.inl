// ============================================================================
//  第 541 批：互操作类型化字段写入与深比较
//  oracle：SetNumberField/SetTextField/SetBoolField 的类型、覆盖与失败路径；
//  DeepEquals 的标量/数组/对象嵌套、字段顺序无关、同句柄自引用、NaN、
//  循环引用截断与跨类型不等。
// ============================================================================
#include "../ASL/Scripting/NativeInterop.h"

static void TestRound541()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    CHECK_SECTION("本体541 / 类型化写入");
    {
        ScriptRuntime runtime;
        ScriptValue object = runtime.CreateObject();

        CHECK(Interop::SetNumberField(runtime, object, String("count"), 42.5));
        CHECK(Interop::SetTextField(runtime, object, String("name"), String("demo")));
        CHECK(Interop::SetBoolField(runtime, object, String("ready"), true));
        CHECK(Interop::FieldCount(runtime, object) == 3);
        CHECK(Interop::GetNumberField(runtime, object, String("count")) == 42.5);
        CHECK(Interop::GetTextField(runtime, object, String("name")) == String("demo"));
        CHECK(Interop::GetBoolField(runtime, object, String("ready")));

        ScriptValue value;
        CHECK(Interop::TryGetField(runtime, object, String("count"), value));
        CHECK(value.Type() == ScriptType::Number);
        CHECK(Interop::TryGetField(runtime, object, String("name"), value));
        CHECK(value.Type() == ScriptType::String);
        CHECK(Interop::TryGetField(runtime, object, String("ready"), value));
        CHECK(value.Type() == ScriptType::Boolean);

        // 覆盖同名不增加字段数
        CHECK(Interop::SetNumberField(runtime, object, String("count"), 7.0));
        CHECK(Interop::FieldCount(runtime, object) == 3);
        CHECK(Interop::GetNumberField(runtime, object, String("count")) == 7.0);

        // 非对象目标拒绝写入
        CHECK(!Interop::SetNumberField(runtime, ScriptValue::Number(1.0),
                                       String("x"), 1.0));
        CHECK(!Interop::SetTextField(runtime, ScriptValue::Null(), String("x"),
                                     String("y")));
        CHECK(!Interop::SetBoolField(runtime, ScriptValue::Undefined(),
                                     String("x"), true));
    }

    CHECK_SECTION("本体541 / 标量深比较");
    {
        ScriptRuntime runtime;
        CHECK(Interop::DeepEquals(runtime, ScriptValue::Number(2.0),
                                  ScriptValue::Number(2.0)));
        CHECK(!Interop::DeepEquals(runtime, ScriptValue::Number(2.0),
                                   ScriptValue::Number(3.0)));
        CHECK(!Interop::DeepEquals(runtime, ScriptValue::Number(1.0),
                                   ScriptValue::Text(String("1"))));
        CHECK(Interop::DeepEquals(runtime, ScriptValue::Text(String("ab")),
                                  ScriptValue::Text(String("ab"))));
        CHECK(!Interop::DeepEquals(runtime, ScriptValue::Text(String("ab")),
                                   ScriptValue::Text(String("ac"))));
        CHECK(Interop::DeepEquals(runtime, ScriptValue::Boolean(true),
                                  ScriptValue::Boolean(true)));
        CHECK(!Interop::DeepEquals(runtime, ScriptValue::Boolean(true),
                                   ScriptValue::Boolean(false)));
        CHECK(Interop::DeepEquals(runtime, ScriptValue::Null(),
                                  ScriptValue::Null()));
        CHECK(Interop::DeepEquals(runtime, ScriptValue::Undefined(),
                                  ScriptValue::Undefined()));
        CHECK(!Interop::DeepEquals(runtime, ScriptValue::Null(),
                                   ScriptValue::Undefined()));
        const Float64 nan = std::numeric_limits<Float64>::quiet_NaN();
        CHECK(!Interop::DeepEquals(runtime, ScriptValue::Number(nan),
                                   ScriptValue::Number(nan)));
        CHECK(Interop::DeepEquals(runtime, ScriptValue::Number(0.0),
                                  ScriptValue::Number(-0.0)));
    }

    CHECK_SECTION("本体541 / 数组与对象");
    {
        ScriptRuntime runtime;
        std::vector<ScriptValue> leftItems{
            ScriptValue::Number(1.0), ScriptValue::Number(2.0),
            ScriptValue::Number(3.0)};
        std::vector<ScriptValue> rightItems{
            ScriptValue::Number(1.0), ScriptValue::Number(2.0),
            ScriptValue::Number(3.0)};
        const ScriptValue left = runtime.CreateArray(leftItems.data(), leftItems.size());
        const ScriptValue right =
            runtime.CreateArray(rightItems.data(), rightItems.size());
        CHECK(Interop::DeepEquals(runtime, left, right));

        std::vector<ScriptValue> shorter{ScriptValue::Number(1.0),
                                         ScriptValue::Number(2.0)};
        const ScriptValue shortArray =
            runtime.CreateArray(shorter.data(), shorter.size());
        CHECK(!Interop::DeepEquals(runtime, left, shortArray));

        std::vector<ScriptValue> reordered{ScriptValue::Number(3.0),
                                           ScriptValue::Number(2.0),
                                           ScriptValue::Number(1.0)};
        const ScriptValue reversed =
            runtime.CreateArray(reordered.data(), reordered.size());
        CHECK(!Interop::DeepEquals(runtime, left, reversed));

        // 嵌套数组
        std::vector<ScriptValue> innerA{ScriptValue::Number(5.0)};
        std::vector<ScriptValue> innerB{ScriptValue::Number(5.0)};
        const ScriptValue nestedA =
            runtime.CreateArray(innerA.data(), innerA.size());
        const ScriptValue nestedB =
            runtime.CreateArray(innerB.data(), innerB.size());
        std::vector<ScriptValue> outerA{ScriptValue::Number(1.0), nestedA};
        std::vector<ScriptValue> outerB{ScriptValue::Number(1.0), nestedB};
        CHECK(Interop::DeepEquals(runtime, runtime.CreateArray(outerA.data(), 2),
                                  runtime.CreateArray(outerB.data(), 2)));

        // 对象：字段顺序无关
        ScriptValue a = runtime.CreateObject();
        runtime.SetField(a, "x", ScriptValue::Number(1.0));
        runtime.SetField(a, "y", ScriptValue::Text(String("two")));
        ScriptValue b = runtime.CreateObject();
        runtime.SetField(b, "y", ScriptValue::Text(String("two")));
        runtime.SetField(b, "x", ScriptValue::Number(1.0));
        CHECK(Interop::DeepEquals(runtime, a, b));

        // 缺字段 / 多字段 / 值不同
        ScriptValue missing = runtime.CreateObject();
        runtime.SetField(missing, "x", ScriptValue::Number(1.0));
        CHECK(!Interop::DeepEquals(runtime, a, missing));

        ScriptValue extra = runtime.CreateObject();
        runtime.SetField(extra, "x", ScriptValue::Number(1.0));
        runtime.SetField(extra, "y", ScriptValue::Text(String("two")));
        runtime.SetField(extra, "z", ScriptValue::Boolean(true));
        CHECK(!Interop::DeepEquals(runtime, a, extra));

        ScriptValue changed = runtime.CreateObject();
        runtime.SetField(changed, "x", ScriptValue::Number(1.0));
        runtime.SetField(changed, "y", ScriptValue::Text(String("TWO")));
        CHECK(!Interop::DeepEquals(runtime, a, changed));

        // 对象 vs 数组
        CHECK(!Interop::DeepEquals(runtime, a, left));
    }

    CHECK_SECTION("本体541 / 自引用与循环");
    {
        ScriptRuntime runtime;
        ScriptValue self = runtime.CreateObject();
        runtime.SetField(self, "me", self);
        // 同一句柄直接相等，不会陷入递归
        CHECK(Interop::DeepEquals(runtime, self, self));

        // 两个各自自引用的不同对象无法在深度上限内证明相等
        ScriptValue other = runtime.CreateObject();
        runtime.SetField(other, "me", other);
        CHECK(!Interop::DeepEquals(runtime, self, other));

        // 深层嵌套（未超上限）仍能正确比较
        ScriptValue deepA = ScriptValue::Number(1.0);
        ScriptValue deepB = ScriptValue::Number(1.0);
        for (Int32 level = 0; level < 8; ++level)
        {
            std::vector<ScriptValue> itemsA{deepA};
            std::vector<ScriptValue> itemsB{deepB};
            deepA = runtime.CreateArray(itemsA.data(), itemsA.size());
            deepB = runtime.CreateArray(itemsB.data(), itemsB.size());
        }
        CHECK(Interop::DeepEquals(runtime, deepA, deepB));
    }
}
