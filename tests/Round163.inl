// ============================================================================
//  第 163 轮：CISC 硬件四件套（x86 解码 / 微码 / EFLAGS / 记分板）
//  独立 oracle：tools/round163_oracle.py
//  编写期修的 oracle 缺陷：ModRM 解析中 elif 链导致有 SIB 时位移漏算
//  （C++ 实现用独立 if 是正确的）。
// ============================================================================
void TestRound163()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) x86 解码
    {
        CHECK_SECTION("CISC163 / x86-64 指令格式解码");
        for (const auto& c : XdCases)
        {
            const auto d = Emulation::Cisc::X86Decoder::Decode(c.bytes, static_cast<SizeType>(c.byteCount));
            CHECK(d.Valid);
            CHECK(static_cast<int>(d.Length) == c.length);
            CHECK(static_cast<int>(d.Opcode) == c.opcode);
            CHECK((d.HasModrm ? 1 : 0) == c.hasModrm);
            CHECK(d.Mod == c.mod && d.Reg == c.reg && d.Rm == c.rm);
            CHECK((d.HasSib ? 1 : 0) == c.hasSib);
            CHECK(d.SibBase == c.sibBase && d.SibIndex == c.sibIndex && d.SibScale == c.sibScale);
            CHECK(d.DispSize == c.dispSize && d.ImmSize == c.immSize);
        }
        CHECK(!Emulation::Cisc::X86Decoder::Decode(nullptr, 0).Valid);
        const UInt8 bad[] = {0xFF, 0xFF};    // 未支持 opcode
        CHECK(!Emulation::Cisc::X86Decoder::Decode(bad, 2).Valid);
    }

    // 2) 微码 ROM
    {
        CHECK_SECTION("CISC163 / 微码 ROM");
        for (const auto& c : McCases)
        {
            for (int i = 0; i < c.count; ++i)
            {
                const Emulation::Cisc::MicroOp* ops = nullptr;
                const SizeType n = Emulation::Cisc::MicrocodeRom::Lookup(
                    static_cast<UInt8>(c.opcodes[i]), ops);
                CHECK(static_cast<int>(n) == c.counts[i]);
                int checksum = 0;
                for (SizeType k = 0; k < n; ++k) { checksum += static_cast<int>(ops[k]); }
                CHECK(checksum == c.checksums[i]);
            }
        }
        const Emulation::Cisc::MicroOp* none = nullptr;
        CHECK(Emulation::Cisc::MicrocodeRom::Lookup(0xFF, none) == 0 && none == nullptr);
        CHECK(Emulation::Cisc::MicrocodeRom::EntryCount() == 8);
    }

    // 3) EFLAGS
    {
        CHECK_SECTION("CISC163 / EFLAGS 标志计算");
        for (const auto& c : FgCases)
        {
            UInt32 result = 0;
            const auto flags = (c.kind == 0)
                ? Emulation::Cisc::EflagsCalculator::Add(c.a, c.b, result)
                : Emulation::Cisc::EflagsCalculator::Sub(c.a, c.b, result);
            CHECK((flags.ZF ? 1 : 0) == c.zf);
            CHECK((flags.SF ? 1 : 0) == c.sf);
            CHECK((flags.CF ? 1 : 0) == c.cf);
            CHECK((flags.OF ? 1 : 0) == c.of);
            CHECK((flags.AF ? 1 : 0) == c.af);
            CHECK((flags.PF ? 1 : 0) == c.pf);
        }
        // 手算锚点：0x7FFFFFFF + 1 => OF=1, CF=0
        UInt32 result = 0;
        const auto overflow = Emulation::Cisc::EflagsCalculator::Add(0x7FFFFFFFu, 1u, result);
        CHECK(overflow.OF && !overflow.CF && result == 0x80000000u);
        const auto borrow = Emulation::Cisc::EflagsCalculator::Sub(0u, 1u, result);
        CHECK(borrow.CF && result == 0xFFFFFFFFu);
    }

    // 4) 记分板
    {
        CHECK_SECTION("CISC163 / 乱序执行记分板");
        for (const auto& c : SbCases)
        {
            Emulation::Cisc::Scoreboard sb(static_cast<SizeType>(c.regCount));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { got = sb.Issue(op.dest, op.s1, op.s2); }
                else if (op.kind == 1) { sb.Complete(op.dest); got = 0; }
                else { got = sb.IsBusy(op.dest) ? 1 : 0; }
                CHECK(got == op.expected);
            }
        }
        Emulation::Cisc::Scoreboard sb(4);
        CHECK(!sb.IsBusy(0));
        CHECK(sb.Issue(0, -1, -1) == 0);
        CHECK(sb.IsBusy(0));
        CHECK(sb.Issue(1, 0, -1) == 1);   // RAW
        CHECK(sb.Issue(0, -1, -1) == 1);  // WAW
        sb.Complete(0);
        CHECK(!sb.IsBusy(0));
    }
}
