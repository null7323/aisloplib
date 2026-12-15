// ============================================================================
//  第 544 批：WASM 线性内存读写辅助
//  oracle：小端 U32/U64 往返、边界端点、越界不部分写入、字节块读写、
//  空写入的边界语义、与 i32.store 执行结果互通。
// ============================================================================
#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"

static void TestRound544()
{
    using namespace ASL;
    using namespace ASL::Emulation::Wasm;

    WasmModuleBuilder module;
    module.SetMemory(std::vector<UInt8>(128, 0));
    const UInt32 storeType = module.AddType({WasmValueType::I32, WasmValueType::I32}, {});
    WasmCodeBuilder store;
    store.LocalGet(0).LocalGet(1).Op(0x36).U32(2).U32(0).End();   // i32.store
    const UInt32 storeFn = module.AddFunction(storeType, {}, store.Code());
    module.AddFunctionExport(String("store"), storeFn);

    WasmExecutionEngine engine(module.TakeImage());
    CHECK(engine.IsValid());

    CHECK_SECTION("本体544 / U32 与 U64");
    {
        CHECK(engine.TryWriteU32(0, 0x12345678u));
        CHECK(engine.Memory()[0] == 0x78u);
        CHECK(engine.Memory()[1] == 0x56u);
        CHECK(engine.Memory()[2] == 0x34u);
        CHECK(engine.Memory()[3] == 0x12u);
        UInt32 value = 0;
        CHECK(engine.TryReadU32(0, value));
        CHECK(value == 0x12345678u);

        // 末尾 4 字节合法，越过 1 字节非法
        CHECK(engine.TryWriteU32(124, 0xAABBCCDDu));
        CHECK(engine.TryReadU32(124, value));
        CHECK(value == 0xAABBCCDDu);
        CHECK(!engine.TryReadU32(125, value));
        CHECK(!engine.TryWriteU32(125, 1u));
        CHECK(engine.Memory()[124] == 0xDDu);

        CHECK(engine.TryWriteU64(8, 0x1122334455667788ull));
        UInt64 wide = 0;
        CHECK(engine.TryReadU64(8, wide));
        CHECK(wide == 0x1122334455667788ull);
        CHECK(engine.Memory()[8] == 0x88u);
        CHECK(engine.Memory()[15] == 0x11u);
        CHECK(!engine.TryReadU64(121, wide));

        // 只剩 7 字节时 U64 写入整体失败，不能只写低 4 字节
        CHECK(engine.TryWriteU32(121, 0x0BADF00Du));
        CHECK(!engine.TryWriteU64(121, 0xFFFFFFFFFFFFFFFFull));
        CHECK(engine.TryReadU32(121, value));
        CHECK(value == 0x0BADF00Du);
        CHECK(engine.Memory()[120] == 0u);
    }

    CHECK_SECTION("本体544 / 字节块");
    {
        const std::vector<UInt8> payload{1u, 2u, 3u, 4u};
        CHECK(engine.WriteMemory(16, payload));
        const std::vector<UInt8> readBack = engine.ReadMemory(16, 4);
        CHECK(readBack.size() == 4);
        CHECK(readBack[0] == 1u && readBack[3] == 4u);
        CHECK(engine.Memory()[16] == 1u);

        // 越界整体拒绝
        const std::vector<UInt8> tooLong{9u, 9u, 9u, 9u};
        CHECK(!engine.WriteMemory(126, tooLong));
        CHECK(engine.Memory()[126] == 0xBBu);
        CHECK(engine.ReadMemory(126, 4).empty());
        CHECK(engine.ReadMemory(0, 129).empty());
        CHECK(engine.ReadMemory(0, 128).size() == 128);

        // 空写入：恰好落在末尾合法，越过 1 字节非法
        CHECK(engine.WriteMemory(128, {}));
        CHECK(!engine.WriteMemory(129, {}));
        CHECK(engine.WriteMemory(0, {}));
    }

    CHECK_SECTION("本体544 / 与执行互通");
    {
        String error;
        const auto results = engine.Invoke(
            String("store"),
            {WasmValue::FromI32(32), WasmValue::FromI32(0xDEADBEEFu)}, error);
        CHECK(error.IsEmpty());
        CHECK(results.empty());

        UInt32 value = 0;
        CHECK(engine.TryReadU32(32, value));
        CHECK(value == 0xDEADBEEFu);
        CHECK(engine.Memory()[32] == 0xEFu);
        CHECK(engine.Memory()[35] == 0xDEu);

        // 辅助写入对后续执行可见（i32.store 覆盖同一地址）
        CHECK(engine.TryWriteU32(36, 0x01020304u));
        const auto overwritten = engine.Invoke(
            String("store"),
            {WasmValue::FromI32(36), WasmValue::FromI32(0x0A0B0C0Du)}, error);
        CHECK(error.IsEmpty());
        CHECK(overwritten.empty());
        CHECK(engine.TryReadU32(36, value));
        CHECK(value == 0x0A0B0C0Du);

        // 越界地址由执行的语义检查拒绝，不会改动内存
        UInt32 tail = 0;
        CHECK(engine.TryReadU32(124, tail));
        const auto bad = engine.Invoke(
            String("store"),
            {WasmValue::FromI32(200), WasmValue::FromI32(1u)}, error);
        CHECK(!error.IsEmpty());
        CHECK(bad.empty());
        UInt32 tailAfter = 0;
        CHECK(engine.TryReadU32(124, tailAfter));
        CHECK(tailAfter == tail);
    }
}
