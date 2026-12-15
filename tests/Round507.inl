// ============================================================================
//  第 507 批：互操作数值/布尔数组
//  oracle：ToNumbers/FromNumbers 既有行为不变；新增 ToInts/FromInts、
//  ToInt64s/FromInt64s、ToBools/FromBools 的取整、布尔真值、非数组空结果与往返。
// ============================================================================
#include "../ASL/Scripting/NativeInterop.h"

static void TestRound507()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    ScriptRuntime runtime;

    CHECK_SECTION("本体507 / 32 位整数");
    {
        const ScriptValue source = Interop::FromNumbers(runtime, {1.9, -2.2, 3.0, 0.0});
        const std::vector<Int32> ints = Interop::ToInts(runtime, source);
        CHECK(ints.size() == 4);
        CHECK(ints.size() == 4 && ints[0] == 1 && ints[1] == -2 && ints[2] == 3);

        const ScriptValue roundTrip = Interop::FromInts(runtime, {7, -8, 0});
        const std::vector<Float64> numbers = Interop::ToNumbers(runtime, roundTrip);
        CHECK(numbers.size() == 3);
        CHECK(numbers.size() == 3 && numbers[0] == 7.0 && numbers[1] == -8.0);

        CHECK(Interop::ToInts(runtime, ScriptValue::Number(5)).empty());
        CHECK(Interop::ToInts(runtime, ScriptValue::Text(String("x"))).empty());
    }

    CHECK_SECTION("本体507 / 64 位整数");
    {
        const ScriptValue source =
            Interop::FromNumbers(runtime, {4294967296.0, -3.0, 1e12});
        const std::vector<Int64> values = Interop::ToInt64s(runtime, source);
        CHECK(values.size() == 3);
        CHECK(values.size() == 3 && values[0] == 4294967296ll);
        CHECK(values.size() == 3 && values[1] == -3ll);
        CHECK(values.size() == 3 && values[2] == 1000000000000ll);

        const ScriptValue roundTrip = Interop::FromInt64s(runtime, {1ll << 40, -1ll});
        const std::vector<Int64> again = Interop::ToInt64s(runtime, roundTrip);
        CHECK(again.size() == 2);
        CHECK(again.size() == 2 && again[0] == (1ll << 40) && again[1] == -1ll);
    }

    CHECK_SECTION("本体507 / 布尔");
    {
        const ScriptValue source = Interop::FromNumbers(runtime, {1.0, 0.0, -2.0});
        const std::vector<bool> flags = Interop::ToBools(runtime, source);
        CHECK(flags.size() == 3);
        CHECK(flags.size() == 3 && flags[0] && !flags[1] && flags[2]);

        const ScriptValue roundTrip = Interop::FromBools(runtime, {true, false, true});
        const std::vector<bool> again = Interop::ToBools(runtime, roundTrip);
        CHECK(again.size() == 3);
        CHECK(again.size() == 3 && again[0] && !again[1] && again[2]);

        CHECK(Interop::ToBools(runtime, ScriptValue::Null()).empty());
    }

    CHECK_SECTION("本体507 / 字符串数值");
    {
        std::vector<ScriptValue> items;
        items.push_back(ScriptValue::Text(String("42")));
        items.push_back(ScriptValue::Text(String("nope")));
        const ScriptValue array = runtime.CreateArray(items.data(), items.size());
        const std::vector<Int32> ints = Interop::ToInts(runtime, array);
        CHECK(ints.size() == 2);
        CHECK(ints.size() == 2 && ints[0] == 42 && ints[1] == 0);
    }
}
