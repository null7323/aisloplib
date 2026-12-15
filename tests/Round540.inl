// ============================================================================
//  第 540 批：WASM 执行统计
//  oracle：成功调用计数、累计指令步数、操作数栈峰值深度、失败的 host 调用
//  不计入、按名调用只计一次、ResetStatistics 清零。
// ============================================================================
#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"

static void TestRound540()
{
    using namespace ASL;
    using namespace ASL::Emulation::Wasm;

    WasmModuleBuilder module;
    const UInt32 binary = module.AddType({WasmValueType::I32, WasmValueType::I32},
                                         {WasmValueType::I32});
    const UInt32 unary = module.AddType({WasmValueType::I32}, {WasmValueType::I32});
    const UInt32 empty = module.AddType({}, {});

    WasmCodeBuilder start;
    start.End();
    const UInt32 startFn = module.AddFunction(empty, {}, start.Code());

    WasmCodeBuilder add;
    add.LocalGet(0).LocalGet(1).Op(0x6A).End();   // i32.add
    const UInt32 addFn = module.AddFunction(binary, {}, add.Code());

    WasmCodeBuilder twice;
    twice.LocalGet(0).LocalGet(0).Op(0x10).U32(addFn).End();   // call add
    const UInt32 twiceFn = module.AddFunction(unary, {}, twice.Code());

    module.AddFunctionExport(String("twice"), twiceFn);
    module.SetStart(startFn);

    WasmExecutionEngine engine(module.TakeImage());
    CHECK(engine.IsValid());

    CHECK_SECTION("本体540 / 构造后初值");
    {
        // start 函数只有一条 end，不碰操作数栈
        CHECK(engine.InvokeCount() == 0);
        CHECK(engine.TotalSteps() == 0);
        CHECK(engine.MaxStackDepth() == 0);
    }

    CHECK_SECTION("本体540 / 成功调用累计");
    {
        String error;
        const auto first = engine.Invoke(UInt32(0), {}, error);
        // 索引 0 是 start，返回空
        CHECK(error.IsEmpty());
        CHECK(first.empty());
        CHECK(engine.InvokeCount() == 1);
        CHECK(engine.TotalSteps() == 1);           // 只有一条 end
        CHECK(engine.MaxStackDepth() == 0);

        const auto doubled = engine.Invoke(String("twice"), {WasmValue::FromI32(5)},
                                           error);
        CHECK(error.IsEmpty());
        CHECK(doubled.size() == 1 && doubled[0].I32() == 10u);
        CHECK(engine.InvokeCount() == 2);
        const SizeType oneCallSteps = engine.TotalSteps() - 1;
        CHECK(oneCallSteps > 0);
        // 实参进函数体前已弹栈，峰值来自两次 local.get（两层）
        CHECK(engine.MaxStackDepth() == 2);

        const auto again = engine.Invoke(UInt32(twiceFn), {WasmValue::FromI32(9)},
                                         error);
        CHECK(error.IsEmpty());
        CHECK(again.size() == 1 && again[0].I32() == 18u);
        CHECK(engine.InvokeCount() == 3);
        CHECK(engine.TotalSteps() == 1 + 2 * oneCallSteps);
    }

    CHECK_SECTION("本体540 / 失败调用不计数");
    {
        const SizeType calls = engine.InvokeCount();
        const SizeType steps = engine.TotalSteps();
        const SizeType depth = engine.MaxStackDepth();

        String error;
        const auto wrongCount = engine.Invoke(String("twice"), {}, error);
        CHECK(!error.IsEmpty());
        CHECK(wrongCount.empty());
        CHECK(engine.InvokeCount() == calls);
        CHECK(engine.TotalSteps() == steps);

        error = String();
        const auto wrongType = engine.Invoke(String("twice"), {WasmValue::FromF64(1.0)},
                                             error);
        CHECK(!error.IsEmpty());
        CHECK(wrongType.empty());
        CHECK(engine.InvokeCount() == calls);
        CHECK(engine.TotalSteps() == steps);

        // 步数上限在函数体内触发：失败后统计保持原值
        WasmRunOptions tight;
        tight.MaxSteps = 1;
        error = String();
        const auto limited = engine.Invoke(String("twice"), {WasmValue::FromI32(3)},
                                           error, tight);
        CHECK(!error.IsEmpty());
        CHECK(limited.empty());
        CHECK(engine.InvokeCount() == calls);
        CHECK(engine.TotalSteps() == steps);
        // 失败调用执行过一条指令，参数已在栈上
        CHECK(engine.MaxStackDepth() == depth);
    }

    CHECK_SECTION("本体540 / 清零与按名调用");
    {
        engine.ResetStatistics();
        CHECK(engine.InvokeCount() == 0);
        CHECK(engine.TotalSteps() == 0);
        CHECK(engine.MaxStackDepth() == 0);

        String error;
        const auto value = engine.Invoke(String("twice"), {WasmValue::FromI32(4)}, error);
        CHECK(error.IsEmpty());
        CHECK(value.size() == 1 && value[0].I32() == 8u);
        // 按名调用只转发到索引版，不能重复计数
        CHECK(engine.InvokeCount() == 1);
        CHECK(engine.TotalSteps() > 0);
        CHECK(engine.MaxStackDepth() == 2);
    }
}
