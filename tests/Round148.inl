// ============================================================================
//  第 148 轮：RV32IM 反汇编器 + ELF32 装载器（Emulation 命名空间）
//  独立 oracle：tools/round148_oracle.py 内从零实现的 Python 反汇编器与
//  ELF32 构造器。反汇编向量覆盖全部 47 种合法指令 + 随机 32 位字 + 定向
//  非法编码；每个字都额外送进 CPU 单步执行，核对"反汇编判定非法 <=> CPU 报
//  非法指令"这条一致性不变量。
//  ELF 向量覆盖多段装载、BSS 清零、ET_DYN、非 PT_LOAD 忽略、16 段上限与
//  16 类畸形输入；成功用例在装载后逐字节核对探针。
// ============================================================================
void TestRound148()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    namespace Rv = ::ASL::Emulation::RiscV;

    // 1) 反汇编对拍 + CPU 合法性交叉核对
    {
        CHECK_SECTION("模拟148 / RV32IM 反汇编对拍");
        for (const auto& c : Rv32DecodeCases)
        {
            Rv::Rv32DecodedInstruction decoded{};
            const bool legal = Rv::Disassemble(c.Word, decoded);
            CHECK(legal == (c.Legal != 0));
            CHECK(std::strcmp(Rv::Mnemonic(decoded.Op), c.Name) == 0);
            CHECK(decoded.Word == c.Word);
            CHECK(decoded.Rd == c.Rd);
            CHECK(decoded.Rs1 == c.Rs1);
            CHECK(decoded.Rs2 == c.Rs2);
            CHECK(decoded.Immediate == c.Immediate);

            Rv::Rv32Memory memory;
            memory.Write32(0x1000, c.Word);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000);
            Rv::Rv32Trap trap;
            (void)cpu.Step(trap);
            if (c.Legal != 0)
            {
                // 合法指令不允许被判成非法；ECALL/EBREAK 会给出各自的陷阱。
                CHECK(trap.Reason != Rv::Rv32TrapReason::IllegalInstruction);
            }
            else
            {
                CHECK(trap.Reason == Rv::Rv32TrapReason::IllegalInstruction);
            }
        }
    }

    // 2) 反汇编字段锚点（按规范手算）
    {
        CHECK_SECTION("模拟148 / 反汇编字段锚点");

        Rv::Rv32DecodedInstruction decoded{};

        // addi x1,x0,-1 → 0xFFF00093：rd=1，rs1=0，立即数符号扩展为 -1。
        CHECK(Rv::Disassemble(0xFFF00093u, decoded));
        CHECK(decoded.Op == Rv::Rv32Opcode::Addi);
        CHECK(decoded.Rd == 1u);
        CHECK(decoded.Rs1 == 0u);
        CHECK(decoded.Immediate == 0xFFFFFFFFu);

        // slli x5,x6,31：立即数字段是移位量，不是符号扩展后的 0x01F。
        CHECK(Rv::Disassemble(Rv::Encoder::Slli(5, 6, 31), decoded));
        CHECK(decoded.Op == Rv::Rv32Opcode::Slli);
        CHECK(decoded.Immediate == 31u);

        // srai x5,x6,3：0x403 里的高 5 位是 funct7，立即数只应是 3。
        CHECK(Rv::Disassemble(Rv::Encoder::Srai(5, 6, 3), decoded));
        CHECK(decoded.Op == Rv::Rv32Opcode::Srai);
        CHECK(decoded.Immediate == 3u);

        // sw x3,8(x2)：S 型立即数分散在两个字的高位与低位。
        CHECK(Rv::Disassemble(Rv::Encoder::Sw(3, 2, 8), decoded));
        CHECK(decoded.Op == Rv::Rv32Opcode::Sw);
        CHECK(decoded.Rd == 8u);   // S 型没有 rd，第 7..11 位属于立即数
        CHECK(decoded.Rs1 == 2u);
        CHECK(decoded.Rs2 == 3u);
        CHECK(decoded.Immediate == 8u);

        // beq x1,x2,-4：B 型立即数符号扩展，最低位恒 0。
        CHECK(Rv::Disassemble(Rv::Encoder::Beq(1, 2, static_cast<UInt32>(-4)), decoded));
        CHECK(decoded.Op == Rv::Rv32Opcode::Beq);
        CHECK(decoded.Immediate == 0xFFFFFFFCu);

        // jal x1,-4。
        CHECK(Rv::Disassemble(Rv::Encoder::Jal(1, static_cast<UInt32>(-4)), decoded));
        CHECK(decoded.Op == Rv::Rv32Opcode::Jal);
        CHECK(decoded.Rd == 1u);
        CHECK(decoded.Immediate == 0xFFFFFFFCu);

        // lui x2,0x12345：立即数是已左移 12 位的原值。
        CHECK(Rv::Disassemble(Rv::Encoder::Lui(2, 0x12345), decoded));
        CHECK(decoded.Op == Rv::Rv32Opcode::Lui);
        CHECK(decoded.Rd == 2u);
        CHECK(decoded.Immediate == 0x12345000u);

        // FENCE.I 与 FENCE 只差 funct3。
        CHECK(Rv::Disassemble(Rv::Encoder::FenceI(), decoded));
        CHECK(decoded.Op == Rv::Rv32Opcode::FenceI);
        CHECK(Rv::Disassemble(Rv::Encoder::Fence(), decoded));
        CHECK(decoded.Op == Rv::Rv32Opcode::Fence);

        // 非法编码：全 1、全 0、JALR 的 funct3≠0。
        CHECK(!Rv::Disassemble(0xFFFFFFFFu, decoded));
        CHECK(decoded.Op == Rv::Rv32Opcode::Illegal);
        CHECK(std::strcmp(Rv::Mnemonic(decoded.Op), "ILLEGAL") == 0);
        CHECK(!Rv::Disassemble(0x00000000u, decoded));
        CHECK(!Rv::Disassemble(Rv::Encoder::I(0, 1, 1, 3, 0x67u), decoded));
    }

    // 3) ELF 解析 / 装载对拍
    {
        CHECK_SECTION("模拟148 / ELF32 解析与装载对拍");
        for (const auto& c : Rv32ElfCases)
        {
            Rv::Rv32ElfImage image;
            const UInt8* data = c.DataSize > 0 ? c.Data : nullptr;
            const Rv::Rv32ElfError error =
                Rv::Parse(data, static_cast<SizeType>(c.DataSize), image);
            CHECK(std::strcmp(Rv::Rv32ElfErrorName(error), c.ExpectedError) == 0);
            CHECK(image.IsParsed() == (error == Rv::Rv32ElfError::None));
            if (error != Rv::Rv32ElfError::None)
            {
                CHECK(image.SegmentCount == 0u);
                continue;
            }

            CHECK(image.Entry == c.ExpectedEntry);
            CHECK(image.SegmentCount == static_cast<UInt32>(c.ExpectedSegmentCount));
            for (int i = 0; i < c.ExpectedSegmentCount; ++i)
            {
                const Rv::Rv32ElfSegment& actual = image.Segments[i];
                const Rv32ElfSegmentCase& expected = c.Segments[i];
                CHECK(actual.VirtualAddress == expected.VirtualAddress);
                CHECK(actual.FileOffset == expected.FileOffset);
                CHECK(actual.FileSize == expected.FileSize);
                CHECK(actual.MemorySize == expected.MemorySize);
                CHECK(actual.Flags == expected.Flags);
            }

            Rv::Rv32Memory memory;
            CHECK(Rv::Load(image, memory) == Rv::Rv32ElfError::None);
            for (int i = 0; i < c.ProbeCount; ++i)
            {
                CHECK(memory.Read8(c.Probes[i].Address) ==
                      static_cast<UInt8>(c.Probes[i].Value));
            }
        }
    }

    // 4) 装载端到端锚点
    {
        CHECK_SECTION("模拟148 / ELF 装载端到端");

        // 未解析的镜像不能装载。
        {
            Rv::Rv32ElfImage image;
            Rv::Rv32Memory memory;
            CHECK(Rv::Load(image, memory) == Rv::Rv32ElfError::NotParsed);
        }

        // multi-with-bss：代码 addi x0,x0,0 + ecall，数据段 4 字节，BSS 6 字节。
        for (const auto& c : Rv32ElfCases)
        {
            if (std::strcmp(c.Name, "multi-with-bss") != 0)
            {
                continue;
            }
            Rv::Rv32ElfImage image;
            CHECK(Rv::Parse(c.Data, static_cast<SizeType>(c.DataSize), image) ==
                  Rv::Rv32ElfError::None);
            CHECK(image.Entry == 0x1000u);
            CHECK(image.SegmentCount == 3u);

            Rv::Rv32Memory memory;
            // 预先弄脏 BSS 区域，确认装载会显式清零而不是"碰巧是零"。
            memory.Fill(0x3000, 0xAAu, 8);
            CHECK(Rv::Load(image, memory) == Rv::Rv32ElfError::None);
            CHECK(memory.Read8(0x3000u) == 0xAAu);
            CHECK(memory.Read8(0x3001u) == 0xBBu);
            for (UInt32 address = 0x3002u; address < 0x3008u; ++address)
            {
                CHECK(memory.Read8(address) == 0u);
            }

            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(image.Entry);
            const Rv::Rv32Trap trap = cpu.Run(10);
            CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(trap.Steps == 1u);
            CHECK(cpu.Pc() == 0x1004u);
        }

        // ET_DYN 与 ET_EXEC 走同一条装载路径，入口直接来自 e_entry。
        for (const auto& c : Rv32ElfCases)
        {
            if (std::strcmp(c.Name, "et-dyn") != 0)
            {
                continue;
            }
            Rv::Rv32ElfImage image;
            CHECK(Rv::Parse(c.Data, static_cast<SizeType>(c.DataSize), image) ==
                  Rv::Rv32ElfError::None);
            CHECK(image.Entry == 0x8000u);
            Rv::Rv32Memory memory;
            CHECK(Rv::Load(image, memory) == Rv::Rv32ElfError::None);
            CHECK(memory.Read32(0x8000u) == 0x00020137u);
        }

        // 空程序头表：解析成功、Load 不写内存，但入口仍然有效。
        for (const auto& c : Rv32ElfCases)
        {
            if (std::strcmp(c.Name, "no-program-headers") != 0)
            {
                continue;
            }
            Rv::Rv32ElfImage image;
            CHECK(Rv::Parse(c.Data, static_cast<SizeType>(c.DataSize), image) ==
                  Rv::Rv32ElfError::None);
            CHECK(image.Entry == 0x1234u);
            CHECK(image.SegmentCount == 0u);
            Rv::Rv32Memory memory;
            CHECK(Rv::Load(image, memory) == Rv::Rv32ElfError::None);
            CHECK(!memory.IsMapped(0x1234u));
        }
    }
}
