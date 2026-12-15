// ============================================================================
//  第 511 批：WASM 启动函数与导出调用
//  oracle：构造期执行 start（写内存可见）、按导出名调用函数、缺失导出 /
//  非函数导出报错、start 签名非法与 start 陷阱使引擎无效、导出索引越界拒绝。
// ============================================================================
#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"

static void TestRound511()
{
    using namespace ASL;
    using namespace ASL::Emulation::Wasm;

    CHECK_SECTION("本体511 / 启动函数与导出");
    WasmModuleBuilder module;
    const UInt32 noArgs = module.AddType({}, {});
    const UInt32 returnsI32 = module.AddType({}, {WasmValueType::I32});
    module.SetMemory(std::vector<UInt8>(65536, 0));

    WasmCodeBuilder start;
    start.I32Const(0).I32Const(42).Memory(0x36, 2, 0).End();   // i32.store
    const UInt32 startFn = module.AddFunction(noArgs, {}, start.Code());
    module.SetStart(startFn);

    WasmCodeBuilder answer;
    answer.I32Const(7).End();
    const UInt32 answerFn = module.AddFunction(returnsI32, {}, answer.Code());
    module.AddFunctionExport(String("answer"), answerFn);
    module.AddExport(String("memory"), 2, 0);

    WasmExecutionEngine engine(module.TakeImage());
    CHECK(engine.IsValid());
    CHECK(engine.Memory()[0] == 42u);

    {
        String error;
        const auto results = engine.Invoke(String("answer"), {}, error);
        CHECK(error.IsEmpty());
        CHECK(results.size() == 1 && results[0].I32() == 7u);

        const auto byIndex = engine.Invoke(answerFn, {}, error);
        CHECK(error.IsEmpty());
        CHECK(byIndex.size() == 1 && byIndex[0].I32() == 7u);
    }

    CHECK_SECTION("本体511 / 导出错误路径");
    {
        String error;
        CHECK(engine.Invoke(String("missing"), {}, error).empty());
        CHECK(error.Contains(String("export not found")));

        error = String();
        CHECK(engine.Invoke(String("memory"), {}, error).empty());
        CHECK(error.Contains(String("not a function")));
        CHECK(engine.FindExport(String("answer")) != nullptr);
        CHECK(engine.FindExport(String("missing")) == nullptr);
    }

    CHECK_SECTION("本体511 / 非法 start");
    {
        WasmModuleBuilder badSignature;
        const UInt32 unary = badSignature.AddType({WasmValueType::I32}, {});
        WasmCodeBuilder body;
        body.End();
        badSignature.SetStart(badSignature.AddFunction(unary, {}, body.Code()));
        WasmExecutionEngine badEngine(badSignature.TakeImage());
        CHECK(!badEngine.IsValid());
        CHECK(badEngine.Error().Contains(String("start function")));

        WasmModuleBuilder trapping;
        const UInt32 type = trapping.AddType({}, {});
        WasmCodeBuilder unreachable;
        unreachable.Op(0x00).End();   // unreachable
        trapping.SetStart(trapping.AddFunction(type, {}, unreachable.Code()));
        WasmExecutionEngine trapEngine(trapping.TakeImage());
        CHECK(!trapEngine.IsValid());
        CHECK(!trapEngine.Error().IsEmpty());
    }

    CHECK_SECTION("本体511 / 导出索引校验");
    {
        WasmModuleBuilder badExport;
        const UInt32 type = badExport.AddType({}, {});
        WasmCodeBuilder body;
        body.End();
        badExport.AddFunction(type, {}, body.Code());
        badExport.AddFunctionExport(String("oops"), 9);
        WasmExecutionEngine bad(badExport.TakeImage());
        CHECK(!bad.IsValid());
        CHECK(bad.Error().Contains(String("export")));
    }
}
