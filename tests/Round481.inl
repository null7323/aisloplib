// ============================================================================
//  第 481 批：WASM MVP —— 全局变量与 memory.size / memory.grow
//  oracle：global.get/set 读写、immutable 全局拒绝写入、grow 返回旧页数、
//  size 跟随增长、超上限返回 -1。
// ============================================================================
#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"

static void TestRound481()
{
    using namespace ASL;
    using namespace ASL::Emulation::Wasm;

    CHECK_SECTION("本体481 / global.get 与 global.set");
    {
        WasmModuleBuilder module;
        const UInt32 getType = module.AddType({}, {WasmValueType::I32});
        const UInt32 setType = module.AddType({WasmValueType::I32}, {});
        const UInt32 global = module.AddGlobal(WasmValueType::I32,
                                               WasmValue::FromI32(41), true);

        WasmCodeBuilder getCode;
        getCode.GlobalGet(global).End();
        const UInt32 getter = module.AddFunction(getType, {}, getCode.Code());

        WasmCodeBuilder setCode;
        setCode.LocalGet(0).GlobalSet(global).End();
        const UInt32 setter = module.AddFunction(setType, {}, setCode.Code());

        WasmExecutionEngine engine(module.TakeImage());
        String error;
        CHECK(engine.IsValid());

        auto initial = engine.Invoke(getter, {}, error);
        CHECK(error.IsEmpty());
        CHECK(initial.size() == 1 && initial[0].I32() == 41u);

        auto none = engine.Invoke(setter, {WasmValue::FromI32(99)}, error);
        CHECK(error.IsEmpty());
        CHECK(none.empty());
        auto updated = engine.Invoke(getter, {}, error);
        CHECK(updated.size() == 1 && updated[0].I32() == 99u);
    }

    CHECK_SECTION("本体481 / immutable 全局拒绝写入");
    {
        WasmModuleBuilder module;
        const UInt32 setType = module.AddType({WasmValueType::I32}, {});
        const UInt32 global = module.AddGlobal(WasmValueType::I32,
                                               WasmValue::FromI32(7), false);
        WasmCodeBuilder code;
        code.LocalGet(0).GlobalSet(global).End();
        const UInt32 setter = module.AddFunction(setType, {}, code.Code());

        WasmExecutionEngine engine(module.TakeImage());
        String error;
        auto results = engine.Invoke(setter, {WasmValue::FromI32(8)}, error);
        CHECK(!error.IsEmpty());
        CHECK(results.empty());
    }

    CHECK_SECTION("本体481 / memory.size 与 memory.grow");
    {
        WasmModuleBuilder module;
        const UInt32 sizeType = module.AddType({}, {WasmValueType::I32});
        const UInt32 growType = module.AddType({WasmValueType::I32},
                                               {WasmValueType::I32});
        module.SetMemory(std::vector<UInt8>(65536 * 1, 0));

        WasmCodeBuilder sizeCode;
        sizeCode.MemorySize().End();
        const UInt32 sizeFunction = module.AddFunction(sizeType, {}, sizeCode.Code());

        WasmCodeBuilder growCode;
        growCode.LocalGet(0).MemoryGrow().End();
        const UInt32 growFunction = module.AddFunction(growType, {}, growCode.Code());

        WasmExecutionEngine engine(module.TakeImage());
        String error;
        auto before = engine.Invoke(sizeFunction, {}, error);
        CHECK(error.IsEmpty() && before.size() == 1 && before[0].I32() == 1u);

        auto grown = engine.Invoke(growFunction, {WasmValue::FromI32(2)}, error);
        CHECK(error.IsEmpty() && grown.size() == 1 && grown[0].I32() == 1u);

        auto after = engine.Invoke(sizeFunction, {}, error);
        CHECK(error.IsEmpty() && after.size() == 1 && after[0].I32() == 3u);
        CHECK(engine.Module().Memory.size() == 65536u * 3);

        // 超过 64 MiB 上限：返回 -1，内存不变
        auto denied = engine.Invoke(growFunction, {WasmValue::FromI32(2000)}, error);
        CHECK(error.IsEmpty() && denied.size() == 1 && denied[0].I32() == 0xFFFFFFFFu);
        CHECK(engine.Module().Memory.size() == 65536u * 3);
    }
}
