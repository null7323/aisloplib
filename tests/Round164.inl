// ============================================================================
//  第 164 轮：RISC 补充（MIPS / Thumb / RVC / 依赖调度）
//  独立 oracle：tools/round164_oracle.py
//  编写期修正：Thumb 分支应立即数符号扩展；RP oracle 应用生产者的延迟；
//  RVC 的 c.jal/c.li 的 funct3 映射与 Rd=x1 链接寄存器。
// ============================================================================
void TestRound164()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) MIPS
    {
        CHECK_SECTION("RISC164 / MIPS32 指令解码");
        for (const auto& c : MpCases)
        {
            const auto d = Emulation::Risc::MipsDecoder::Decode(c.word);
            CHECK(static_cast<int>(d.Format) == c.format);
            CHECK(static_cast<int>(d.Opcode) == c.opcode);
            CHECK(static_cast<int>(d.Rs) == c.rs && static_cast<int>(d.Rt) == c.rt);
            CHECK(static_cast<int>(d.Rd) == c.rd && static_cast<int>(d.Shamt) == c.shamt);
            CHECK(static_cast<int>(d.Funct) == c.funct);
            CHECK(d.Immediate == c.imm && static_cast<int>(d.Target) == c.target);
        }
    }

    // 2) Thumb
    {
        CHECK_SECTION("RISC164 / ARM Thumb-16 解码");
        for (const auto& c : ThCases)
        {
            const auto d = Emulation::Risc::ThumbDecoder::Decode(c.word);
            CHECK(static_cast<int>(d.Group) == c.group);
            CHECK(static_cast<int>(d.Rd) == c.rd && static_cast<int>(d.Rn) == c.rn);
            CHECK(static_cast<int>(d.Rm) == c.rm && d.Immediate == c.imm);
        }
    }

    // 3) RVC
    {
        CHECK_SECTION("RISC164 / RISC-V 压缩指令解码");
        for (const auto& c : RcCases)
        {
            const auto d = Emulation::Risc::RvcDecoder::Decode(c.word);
            CHECK(d.Group == c.group);
            CHECK(static_cast<int>(d.Rd) == c.rd);
            CHECK(static_cast<int>(d.Rs1) == c.rs1 && static_cast<int>(d.Rs2) == c.rs2);
            CHECK(d.Immediate == c.imm);
        }
    }

    // 4) 依赖调度
    {
        CHECK_SECTION("RISC164 / 顺序发射依赖调度");
        for (const auto& c : RpCases)
        {
            std::vector<Emulation::Risc::DependencyInstruction> insns;
            for (int i = 0; i < c.opCount - 1; ++i)
            {
                insns.push_back({c.ops[i].dep, c.ops[i].latency});
            }
            const auto schedule = Emulation::Risc::DependencyScheduler::Schedule(insns);
            CHECK(static_cast<Int32>(schedule.TotalCycles) == c.ops[c.opCount - 1].expected);
        }
        CHECK(Emulation::Risc::DependencyScheduler::Schedule({}).TotalCycles == 0);
    }
}
