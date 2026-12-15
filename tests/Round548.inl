// ============================================================================
//  第 548 批：WASM 全局变量写入
//  oracle：可变全局写入与回读、类型不符拒绝且不改值、不可变与越界拒绝、
//  host 写入对脚本 global.get 可见、脚本 global.set 对 host 可见。
// ============================================================================
#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"

static void TestRound548()
{
    using namespace ASL;
    using namespace ASL::Emulation::Wasm;

    WasmModuleBuilder module;
    const UInt32 mutableI32 =
        module.AddGlobal(WasmValueType::I32, WasmValue::FromI32(5), true);
    const UInt32 constantI32 =
        module.AddGlobal(WasmValueType::I32, WasmValue::FromI32(9), false);
    const UInt32 mutableF64 =
        module.AddGlobal(WasmValueType::F64, WasmValue::FromF64(1.5), true);

    const UInt32 readerType = module.AddType({}, {WasmValueType::I32});
    WasmCodeBuilder reader;
    reader.GlobalGet(mutableI32).End();
    const UInt32 readerFn = module.AddFunction(readerType, {}, reader.Code());

    const UInt32 writerType = module.AddType({}, {});
    WasmCodeBuilder writer;
    writer.I32Const(42).GlobalSet(mutableI32).End();
    const UInt32 writerFn = module.AddFunction(writerType, {}, writer.Code());

    module.AddFunctionExport(String("read"), readerFn);
    module.AddFunctionExport(String("write"), writerFn);

    WasmExecutionEngine engine(module.TakeImage());
    CHECK(engine.IsValid());

    CHECK_SECTION("本体548 / 写入与类型");
    {
        WasmValue value;
        CHECK(engine.TryGetGlobal(mutableI32, value));
        CHECK(value.I32() == 5u);
        CHECK(engine.IsGlobalMutable(mutableI32));
        CHECK(!engine.IsGlobalMutable(constantI32));

        CHECK(engine.TrySetGlobal(mutableI32, WasmValue::FromI32(9)));
        CHECK(engine.TryGetGlobal(mutableI32, value));
        CHECK(value.I32() == 9u);

        // 类型不符：拒绝且不改值
        CHECK(!engine.TrySetGlobal(mutableI32, WasmValue::FromF64(2.0)));
        CHECK(engine.TryGetGlobal(mutableI32, value));
        CHECK(value.I32() == 9u);
        CHECK(!engine.TrySetGlobal(mutableI32, WasmValue::FromI64(3)));

        // 不可变 / 越界
        CHECK(!engine.TrySetGlobal(constantI32, WasmValue::FromI32(1)));
        CHECK(engine.TryGetGlobal(constantI32, value));
        CHECK(value.I32() == 9u);
        CHECK(!engine.TrySetGlobal(99, WasmValue::FromI32(1)));

        // F64 全局可写
        CHECK(engine.TrySetGlobal(mutableF64, WasmValue::FromF64(2.5)));
        CHECK(engine.TryGetGlobal(mutableF64, value));
        CHECK(value.F64() == 2.5);
        CHECK(!engine.TrySetGlobal(mutableF64, WasmValue::FromI32(1)));
    }

    CHECK_SECTION("本体548 / 与脚本互通");
    {
        String error;
        const auto read = engine.Invoke(String("read"), {}, error);
        CHECK(error.IsEmpty());
        CHECK(read.size() == 1 && read[0].I32() == 9u);

        const auto written = engine.Invoke(String("write"), {}, error);
        CHECK(error.IsEmpty());
        CHECK(written.empty());
        WasmValue value;
        CHECK(engine.TryGetGlobal(mutableI32, value));
        CHECK(value.I32() == 42u);

        const auto afterWrite = engine.Invoke(String("read"), {}, error);
        CHECK(error.IsEmpty());
        CHECK(afterWrite.size() == 1 && afterWrite[0].I32() == 42u);

        // host 再次写入，脚本读到新值
        CHECK(engine.TrySetGlobal(mutableI32, WasmValue::FromI32(7)));
        const auto reread = engine.Invoke(String("read"), {}, error);
        CHECK(error.IsEmpty());
        CHECK(reread.size() == 1 && reread[0].I32() == 7u);
    }
}
