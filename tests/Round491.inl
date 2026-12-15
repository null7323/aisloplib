// ============================================================================
//  第 491 批：WASM 批量内存指令
//  oracle：memory.copy 正向/重叠复制（memmove 语义）、memory.fill 填充、
//  越界陷阱、非 0 内存索引在构造期拒绝。
// ============================================================================
#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"

static void TestRound491()
{
    using namespace ASL;
    using namespace ASL::Emulation::Wasm;

    CHECK_SECTION("本体491 / memory.copy 与 memory.fill");
    {
        WasmModuleBuilder module;
        const UInt32 type = module.AddType(
            {WasmValueType::I32, WasmValueType::I32, WasmValueType::I32}, {});
        module.SetMemory(std::vector<UInt8>(65536, 0));

        WasmCodeBuilder copy;
        copy.LocalGet(0).LocalGet(1).LocalGet(2).MemoryCopy().End();
        const UInt32 copyFn = module.AddFunction(type, {}, copy.Code());

        WasmCodeBuilder fill;
        fill.LocalGet(0).LocalGet(1).LocalGet(2).MemoryFill().End();
        const UInt32 fillFn = module.AddFunction(type, {}, fill.Code());

        WasmExecutionEngine engine(module.TakeImage());
        String error;
        CHECK(engine.IsValid());

        for (UInt32 i = 0; i < 10; ++i)
        {
            engine.Memory()[i] = static_cast<UInt8>(i);
        }
        auto copied = engine.Invoke(copyFn,
                                    {WasmValue::FromI32(100),
                                     WasmValue::FromI32(0),
                                     WasmValue::FromI32(8)},
                                    error);
        CHECK(error.IsEmpty() && copied.empty());
        for (UInt32 i = 0; i < 8; ++i)
        {
            CHECK(engine.Memory()[100 + i] == static_cast<UInt8>(i));
        }
        CHECK(engine.Memory()[108] == 0u);

        // 重叠复制按 memmove：dst=2, src=0, len=4 → 0,1,0,1,2,3
        for (UInt32 i = 0; i < 10; ++i)
        {
            engine.Memory()[i] = static_cast<UInt8>(i);
        }
        CHECK(engine.Invoke(copyFn,
                            {WasmValue::FromI32(2), WasmValue::FromI32(0),
                             WasmValue::FromI32(4)},
                            error).empty());
        CHECK(error.IsEmpty());
        CHECK(engine.Memory()[2] == 0u && engine.Memory()[3] == 1u);
        CHECK(engine.Memory()[4] == 2u && engine.Memory()[5] == 3u);
        CHECK(engine.Memory()[6] == 6u);

        auto filled = engine.Invoke(fillFn,
                                    {WasmValue::FromI32(10),
                                     WasmValue::FromI32(0xAB),
                                     WasmValue::FromI32(4)},
                                    error);
        CHECK(error.IsEmpty() && filled.empty());
        for (UInt32 i = 0; i < 4; ++i)
        {
            CHECK(engine.Memory()[10 + i] == 0xABu);
        }
        CHECK(engine.Memory()[14] == 0u);
    }

    CHECK_SECTION("本体491 / 越界陷阱");
    {
        WasmModuleBuilder module;
        const UInt32 type = module.AddType(
            {WasmValueType::I32, WasmValueType::I32, WasmValueType::I32}, {});
        module.SetMemory(std::vector<UInt8>(65536, 0));

        WasmCodeBuilder copy;
        copy.LocalGet(0).LocalGet(1).LocalGet(2).MemoryCopy().End();
        const UInt32 copyFn = module.AddFunction(type, {}, copy.Code());

        WasmCodeBuilder fill;
        fill.LocalGet(0).LocalGet(1).LocalGet(2).MemoryFill().End();
        const UInt32 fillFn = module.AddFunction(type, {}, fill.Code());

        WasmExecutionEngine engine(module.TakeImage());
        String error;
        CHECK(engine.IsValid());

        auto copyFailure = engine.Invoke(copyFn,
                                         {WasmValue::FromI32(65530),
                                          WasmValue::FromI32(0),
                                          WasmValue::FromI32(10)},
                                         error);
        CHECK(copyFailure.empty());
        CHECK(!error.IsEmpty());

        error = String();
        auto fillFailure = engine.Invoke(fillFn,
                                         {WasmValue::FromI32(65535),
                                          WasmValue::FromI32(1),
                                          WasmValue::FromI32(2)},
                                         error);
        CHECK(fillFailure.empty());
        CHECK(!error.IsEmpty());
    }

    CHECK_SECTION("本体491 / 非 0 内存索引");
    {
        WasmModuleBuilder module;
        const UInt32 type = module.AddType({}, {});
        WasmCodeBuilder code;
        code.Op(0xFC).U32(10).U32(1).U32(0).End();
        module.AddFunction(type, {}, code.Code());

        WasmExecutionEngine engine(module.TakeImage());
        CHECK(!engine.IsValid());
        CHECK(!engine.Error().IsEmpty());
    }
}
