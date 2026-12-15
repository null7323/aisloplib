// ============================================================================
//  第 505 批：WASM 单表 call_indirect
//  oracle：按表下标间接调用两个同签名函数、表越界/空槽/签名不匹配分别陷阱、
//  非 0 表索引在构造期拒绝。
// ============================================================================
#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"

static void TestRound505()
{
    using namespace ASL;
    using namespace ASL::Emulation::Wasm;

    CHECK_SECTION("本体505 / 间接调用");
    WasmModuleBuilder module;
    const UInt32 unary = module.AddType({WasmValueType::I32}, {WasmValueType::I32});
    const UInt32 resultType = module.AddType({}, {WasmValueType::I32});

    WasmCodeBuilder addTen;
    addTen.LocalGet(0).I32Const(10).Op(0x6A).End();   // i32.add
    const UInt32 addTenFn = module.AddFunction(unary, {}, addTen.Code());

    WasmCodeBuilder addHundred;
    addHundred.LocalGet(0).I32Const(100).Op(0x6A).End();
    const UInt32 addHundredFn = module.AddFunction(unary, {}, addHundred.Code());

    module.SetTable({addTenFn, addHundredFn, WasmModuleImage::InvalidTableElement});

    auto buildCaller = [&module, resultType, unary](UInt32 element) {
        WasmCodeBuilder code;
        code.I32Const(7).I32Const(static_cast<Int32>(element)).CallIndirect(unary).End();
        return module.AddFunction(resultType, {}, code.Code());
    };
    const UInt32 callFirst = buildCaller(0);
    const UInt32 callSecond = buildCaller(1);
    const UInt32 callNull = buildCaller(2);
    const UInt32 callBeyond = buildCaller(9);

    WasmExecutionEngine engine(module.TakeImage());
    CHECK(engine.IsValid());

    {
        String error;
        auto results = engine.Invoke(callFirst, {}, error);
        CHECK(error.IsEmpty());
        CHECK(results.size() == 1 && results[0].I32() == 17u);

        error = String();
        results = engine.Invoke(callSecond, {}, error);
        CHECK(error.IsEmpty());
        CHECK(results.size() == 1 && results[0].I32() == 107u);
    }

    CHECK_SECTION("本体505 / 陷阱路径");
    {
        String error;
        auto results = engine.Invoke(callNull, {}, error);
        CHECK(results.empty());
        CHECK(error.Contains(String("null table element")));

        error = String();
        results = engine.Invoke(callBeyond, {}, error);
        CHECK(results.empty());
        CHECK(error.Contains(String("out of range")));
    }

    CHECK_SECTION("本体505 / 签名校验与构造期拒绝");
    {
        WasmModuleBuilder mismatch;
        const UInt32 unaryType = mismatch.AddType({WasmValueType::I32}, {WasmValueType::I32});
        const UInt32 noArgType = mismatch.AddType({}, {WasmValueType::I32});
        WasmCodeBuilder identity;
        identity.LocalGet(0).End();
        const UInt32 identityFn = mismatch.AddFunction(unaryType, {}, identity.Code());
        mismatch.SetTable({identityFn});
        WasmCodeBuilder caller;
        caller.I32Const(0).I32Const(0).CallIndirect(noArgType).End();
        const UInt32 callerFn = mismatch.AddFunction(noArgType, {}, caller.Code());
        WasmExecutionEngine mismatchEngine(mismatch.TakeImage());
        CHECK(mismatchEngine.IsValid());
        String error;
        const auto results = mismatchEngine.Invoke(callerFn, {}, error);
        CHECK(results.empty());
        CHECK(error.Contains(String("signature mismatch")));

        WasmModuleBuilder bad;
        const UInt32 type = bad.AddType({}, {WasmValueType::I32});
        WasmCodeBuilder badCode;
        badCode.I32Const(0).CallIndirect(type, 1).End();
        bad.AddFunction(type, {}, badCode.Code());
        WasmExecutionEngine badEngine(bad.TakeImage());
        CHECK(!badEngine.IsValid());
        CHECK(!badEngine.Error().IsEmpty());
    }
}
