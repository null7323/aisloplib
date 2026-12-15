// ============================================================================
//  第 167 批：WebAssembly 最小工具链（LEB128 / 模块头 / 栈校验 / 迷你解释器）
//  独立 oracle：tools/round167_oracle.py
//  编写期修正：WmCase 字节缓冲从 32 扩到 48（3 函数模块有 39 字节）。
// ============================================================================
void TestRound167()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) LEB128
    {
        CHECK_SECTION("WASM167 / LEB128 编解码");
        for (const auto& c : LbCases)
        {
            for (int i = 0; i < c.count; ++i)
            {
                UInt8 buffer[8] = {0};
                const SizeType n = Emulation::Wasm::Leb128::EncodeUInt32(c.values[i], buffer, 8);
                CHECK(static_cast<int>(n) == c.byteCounts[i]);
                for (int k = 0; k < static_cast<int>(n); ++k)
                {
                    CHECK(buffer[k] == c.bytes[i][k]);
                }
                SizeType consumed = 0;
                UInt32 decoded = 0;
                CHECK(Emulation::Wasm::Leb128::DecodeUInt32(
                    c.bytes[i], static_cast<SizeType>(c.byteCounts[i]), consumed, decoded));
                CHECK(decoded == c.values[i]);
                CHECK(consumed == static_cast<SizeType>(c.byteCounts[i]));
            }
        }
        CHECK(Emulation::Wasm::Leb128::EncodeUInt32(1, nullptr, 0) == 0);
    }

    // 2) 模块头
    {
        CHECK_SECTION("WASM167 / 模块头与段解码");
        for (const auto& c : WasmModCases)
        {
            const auto info = Emulation::Wasm::WasmModule::Decode(
                c.bytes, static_cast<SizeType>(c.byteCount));
            CHECK((info.Valid ? 1 : 0) == c.valid);
            CHECK(static_cast<int>(info.FunctionCount) == c.funcCount);
            CHECK(static_cast<int>(info.TypeCount) == c.typeCount);
        }
    }

    // 3) 栈校验
    {
        CHECK_SECTION("WASM167 / 操作数栈校验");
        for (const auto& c : WvCases)
        {
            Emulation::Wasm::WasmValidator validator;
            for (int i = 0; i < c.opCount; ++i)
            {
                const Int32 depth = validator.Step(
                    static_cast<Emulation::Wasm::WasmOpKind>(c.ops[i].kind));
                CHECK(depth == c.ops[i].expectedDepth);
                CHECK((validator.Valid() ? 1 : 0) == c.ops[i].expectedValid);
            }
        }
        Emulation::Wasm::WasmValidator validator;
        validator.Step(Emulation::Wasm::WasmOpKind::Add);   // 下溢
        CHECK(!validator.Valid());
        validator.Reset();
        CHECK(validator.Valid() && validator.Depth() == 0);
    }

    // 4) 迷你解释器
    {
        CHECK_SECTION("WASM167 / 迷你整数解释器");
        for (const auto& c : WiCases)
        {
            const auto r = Emulation::Wasm::WasmInterpreter::Run(
                c.bytes, static_cast<SizeType>(c.byteCount));
            CHECK(r.Success);
            CHECK(static_cast<Int32>(r.Value) == c.expected);
        }
        const UInt8 empty[] = {0, 0x0b};
        CHECK(!Emulation::Wasm::WasmInterpreter::Run(empty, 2).Success);
    }
}
