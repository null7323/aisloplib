// ============================================================================
//  第 485 批：WASM 符号扩展与饱和截断
//  oracle：i32/i64 extend8/16/32_s 的符号位扩展；0xFC 前缀 trunc_sat 的
//  NaN→0、正负越界钳制到端点、普通值截断；非法子操作码在构造期拒绝。
// ============================================================================
#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"

#include <limits>

static void TestRound485()
{
    using namespace ASL;
    using namespace ASL::Emulation::Wasm;

    CHECK_SECTION("本体485 / 整数符号扩展");
    {
        WasmModuleBuilder module;
        const UInt32 i32Type = module.AddType({WasmValueType::I32},
                                              {WasmValueType::I32});
        const UInt32 i64Type = module.AddType({WasmValueType::I64},
                                              {WasmValueType::I64});

        WasmCodeBuilder extend8;
        extend8.LocalGet(0).I32Extend8S().End();
        const UInt32 extend8Fn = module.AddFunction(i32Type, {}, extend8.Code());

        WasmCodeBuilder extend16;
        extend16.LocalGet(0).I32Extend16S().End();
        const UInt32 extend16Fn = module.AddFunction(i32Type, {}, extend16.Code());

        WasmCodeBuilder extend8I64;
        extend8I64.LocalGet(0).I64Extend8S().End();
        const UInt32 extend8I64Fn = module.AddFunction(i64Type, {}, extend8I64.Code());

        WasmCodeBuilder extend32I64;
        extend32I64.LocalGet(0).I64Extend32S().End();
        const UInt32 extend32I64Fn = module.AddFunction(i64Type, {}, extend32I64.Code());

        WasmExecutionEngine engine(module.TakeImage());
        String error;
        CHECK(engine.IsValid());

        auto low = engine.Invoke(extend8Fn, {WasmValue::FromI32(0x180u)}, error);
        CHECK(error.IsEmpty() && low.size() == 1 && low[0].I32() == 0xFFFFFF80u);
        auto positive = engine.Invoke(extend8Fn, {WasmValue::FromI32(0x7Fu)}, error);
        CHECK(error.IsEmpty() && positive.size() == 1 && positive[0].I32() == 0x7Fu);

        auto wide = engine.Invoke(extend16Fn, {WasmValue::FromI32(0x18000u)}, error);
        CHECK(error.IsEmpty() && wide.size() == 1 && wide[0].I32() == 0xFFFF8000u);

        auto i64Low = engine.Invoke(extend8I64Fn, {WasmValue::FromI64(0x180u)}, error);
        CHECK(error.IsEmpty() && i64Low.size() == 1 &&
              i64Low[0].I64() == 0xFFFFFFFFFFFFFF80ull);

        auto i64Wide = engine.Invoke(extend32I64Fn,
                                     {WasmValue::FromI64(0x180000000ull)}, error);
        CHECK(error.IsEmpty() && i64Wide.size() == 1 &&
              i64Wide[0].I64() == 0xFFFFFFFF80000000ull);
    }

    CHECK_SECTION("本体485 / 饱和截断：有符号 32 位");
    {
        WasmModuleBuilder module;
        const UInt32 f64ToI32 = module.AddType({WasmValueType::F64},
                                               {WasmValueType::I32});
        WasmCodeBuilder code;
        code.LocalGet(0).SaturatingTrunc(2).End();
        const UInt32 function = module.AddFunction(f64ToI32, {}, code.Code());

        WasmExecutionEngine engine(module.TakeImage());
        String error;
        CHECK(engine.IsValid());

        auto nan = engine.Invoke(function,
                                 {WasmValue::FromF64(
                                     std::numeric_limits<Float64>::quiet_NaN())},
                                 error);
        CHECK(error.IsEmpty() && nan.size() == 1 && nan[0].I32() == 0u);

        auto high = engine.Invoke(function, {WasmValue::FromF64(1e20)}, error);
        CHECK(error.IsEmpty() && high.size() == 1 && high[0].I32() == 0x7FFFFFFFu);

        auto low = engine.Invoke(function, {WasmValue::FromF64(-1e20)}, error);
        CHECK(error.IsEmpty() && low.size() == 1 && low[0].I32() == 0x80000000u);

        auto positive = engine.Invoke(function, {WasmValue::FromF64(3.9)}, error);
        CHECK(error.IsEmpty() && positive.size() == 1 && positive[0].I32() == 3u);

        auto negative = engine.Invoke(function, {WasmValue::FromF64(-3.9)}, error);
        CHECK(error.IsEmpty() && negative.size() == 1 &&
              negative[0].I32() == 0xFFFFFFFDu);
    }

    CHECK_SECTION("本体485 / 饱和截断：无符号 32 位与 64 位");
    {
        WasmModuleBuilder module;
        const UInt32 f64ToI32 = module.AddType({WasmValueType::F64},
                                               {WasmValueType::I32});
        const UInt32 f64ToI64 = module.AddType({WasmValueType::F64},
                                               {WasmValueType::I64});
        const UInt32 f32ToI64 = module.AddType({WasmValueType::F32},
                                               {WasmValueType::I64});

        WasmCodeBuilder unsigned32;
        unsigned32.LocalGet(0).SaturatingTrunc(3).End();
        const UInt32 unsigned32Fn = module.AddFunction(f64ToI32, {}, unsigned32.Code());

        WasmCodeBuilder signed64;
        signed64.LocalGet(0).SaturatingTrunc(6).End();
        const UInt32 signed64Fn = module.AddFunction(f64ToI64, {}, signed64.Code());

        WasmCodeBuilder unsigned64;
        unsigned64.LocalGet(0).SaturatingTrunc(5).End();
        const UInt32 unsigned64Fn = module.AddFunction(f32ToI64, {}, unsigned64.Code());

        WasmExecutionEngine engine(module.TakeImage());
        String error;
        CHECK(engine.IsValid());

        auto negative = engine.Invoke(unsigned32Fn, {WasmValue::FromF64(-5.0)}, error);
        CHECK(error.IsEmpty() && negative.size() == 1 && negative[0].I32() == 0u);

        auto overflow = engine.Invoke(unsigned32Fn, {WasmValue::FromF64(5e9)}, error);
        CHECK(error.IsEmpty() && overflow.size() == 1 &&
              overflow[0].I32() == 0xFFFFFFFFu);

        auto fraction = engine.Invoke(unsigned32Fn, {WasmValue::FromF64(3.9)}, error);
        CHECK(error.IsEmpty() && fraction.size() == 1 && fraction[0].I32() == 3u);

        auto high = engine.Invoke(signed64Fn, {WasmValue::FromF64(1e30)}, error);
        CHECK(error.IsEmpty() && high.size() == 1 &&
              high[0].I64() == 0x7FFFFFFFFFFFFFFFull);

        auto low = engine.Invoke(signed64Fn, {WasmValue::FromF64(-1e30)}, error);
        CHECK(error.IsEmpty() && low.size() == 1 &&
              low[0].I64() == 0x8000000000000000ull);

        auto u64High = engine.Invoke(unsigned64Fn, {WasmValue::FromF32(1e30f)}, error);
        CHECK(error.IsEmpty() && u64High.size() == 1 &&
              u64High[0].I64() == 0xFFFFFFFFFFFFFFFFull);

        auto u64Low = engine.Invoke(unsigned64Fn, {WasmValue::FromF32(-1.0f)}, error);
        CHECK(error.IsEmpty() && u64Low.size() == 1 && u64Low[0].I64() == 0u);
    }

    CHECK_SECTION("本体485 / 非法前缀子操作码");
    {
        WasmModuleBuilder module;
        const UInt32 type = module.AddType({}, {WasmValueType::I32});
        WasmCodeBuilder code;
        code.Op(0xFC).U32(9).End();
        const UInt32 function = module.AddFunction(type, {}, code.Code());

        WasmExecutionEngine engine(module.TakeImage());
        CHECK(!engine.IsValid());
        CHECK(!engine.Error().IsEmpty());

        String error;
        auto results = engine.Invoke(function, {}, error);
        CHECK(results.empty());
        CHECK(!error.IsEmpty());
    }
}
