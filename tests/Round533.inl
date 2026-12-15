// ============================================================================
//  第 533 批：WASM 引擎自省
//  oracle：函数/全局/导出/表/内存页计数、导出名顺序、HasExport、
//  SignatureOf 参数与结果、TryGetGlobal 当前值、IsGlobalMutable、
//  TryGetTableElement 的空槽与越界。
// ============================================================================
#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"

static void TestRound533()
{
    using namespace ASL;
    using namespace ASL::Emulation::Wasm;

    WasmModuleBuilder module;
    const UInt32 binary = module.AddType({WasmValueType::I32, WasmValueType::I32},
                                         {WasmValueType::I32});
    module.SetMemory(std::vector<UInt8>(2 * 65536, 0));

    WasmCodeBuilder add;
    add.LocalGet(0).LocalGet(1).Op(0x6A).End();   // i32.add
    const UInt32 addFn = module.AddFunction(binary, {}, add.Code());

    WasmCodeBuilder mul;
    mul.LocalGet(0).LocalGet(1).Op(0x6C).End();   // i32.mul
    const UInt32 mulFn = module.AddFunction(binary, {}, mul.Code());

    const UInt32 mutableGlobal =
        module.AddGlobal(WasmValueType::I32, WasmValue::FromI32(5), true);
    const UInt32 constantGlobal =
        module.AddGlobal(WasmValueType::I32, WasmValue::FromI32(9), false);

    module.AddFunctionExport(String("add"), addFn);
    module.AddFunctionExport(String("mul"), mulFn);
    module.AddExport(String("mem"), 2, 0);
    module.AddExport(String("g"), 3, mutableGlobal);
    module.AddTableElement(addFn);
    module.AddTableElement(mulFn);
    module.AddNullTableElement();

    WasmExecutionEngine engine(module.TakeImage());
    CHECK(engine.IsValid());

    CHECK_SECTION("本体533 / 计数");
    {
        CHECK(engine.FunctionCount() == 2);
        CHECK(engine.GlobalCount() == 2);
        CHECK(engine.ExportCount() == 4);
        CHECK(engine.TableSize() == 3);
        CHECK(engine.MemoryPages() == 2);
    }

    CHECK_SECTION("本体533 / 导出名");
    {
        const std::vector<String> names = engine.ExportNames();
        CHECK(names.size() == 4);
        CHECK(names[0] == String("add"));
        CHECK(names[1] == String("mul"));
        CHECK(names[2] == String("mem"));
        CHECK(names[3] == String("g"));
        CHECK(engine.HasExport(String("add")));
        CHECK(engine.HasExport(String("g")));
        CHECK(!engine.HasExport(String("missing")));
    }

    CHECK_SECTION("本体533 / 签名");
    {
        const WasmFunctionSignature* signature = engine.SignatureOf(0);
        CHECK(signature != nullptr);
        if (signature != nullptr)
        {
            CHECK(signature->Parameters.size() == 2);
            CHECK(signature->Parameters[0] == WasmValueType::I32);
            CHECK(signature->Results.size() == 1);
            CHECK(signature->Results[0] == WasmValueType::I32);
        }
        CHECK(engine.SignatureOf(2) == nullptr);
    }

    CHECK_SECTION("本体533 / 全局与表");
    {
        WasmValue value;
        CHECK(engine.TryGetGlobal(mutableGlobal, value));
        CHECK(value.Type == WasmValueType::I32);
        CHECK(value.I32() == 5u);
        CHECK(engine.TryGetGlobal(constantGlobal, value));
        CHECK(value.I32() == 9u);
        CHECK(!engine.TryGetGlobal(99, value));
        CHECK(engine.IsGlobalMutable(mutableGlobal));
        CHECK(!engine.IsGlobalMutable(constantGlobal));
        CHECK(!engine.IsGlobalMutable(99));

        UInt32 functionIndex = 0xFFFFFFFFu;
        CHECK(engine.TryGetTableElement(0, functionIndex));
        CHECK(functionIndex == addFn);
        CHECK(engine.TryGetTableElement(1, functionIndex));
        CHECK(functionIndex == mulFn);
        CHECK(!engine.TryGetTableElement(2, functionIndex));
        CHECK(!engine.TryGetTableElement(99, functionIndex));
    }

    CHECK_SECTION("本体533 / 调用不受影响");
    {
        String error;
        const auto results = engine.Invoke(String("add"),
                                           {WasmValue::FromI32(3), WasmValue::FromI32(4)},
                                           error);
        CHECK(error.IsEmpty());
        CHECK(results.size() == 1 && results[0].I32() == 7u);
        const auto product = engine.Invoke(String("mul"),
                                           {WasmValue::FromI32(6), WasmValue::FromI32(7)},
                                           error);
        CHECK(error.IsEmpty());
        CHECK(product.size() == 1 && product[0].I32() == 42u);
    }
}
