// ============================================================================
//  第 149 轮：RV32IM 文本汇编器 + ELF32 写出器（Emulation 命名空间）
//  独立 oracle：tools/round149_oracle.py 内从零实现的两遍式 Python 汇编器、
//  第 147 轮已提交的 Python 参考解释器，以及按文档布局实现的 ELF 构造器。
//  汇编向量逐条比对机器码并做"每个字都能被反汇编"的往返检查；执行向量把
//  汇编产物装进 CPU 运行，核对全部 32 个寄存器、陷阱现场、步数与内存探针；
//  ELF 向量做字节级比对，并用 Write -> Parse -> Load -> Run 端到端验证。
// ============================================================================
void TestRound149()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    namespace Rv = ::ASL::Emulation::RiscV;

    // 1) 汇编对拍：成功用例逐字比对 + 反汇编往返；错误用例核对错误码与行号
    {
        CHECK_SECTION("模拟149 / RV32IM 汇编对拍");
        for (const auto& c : Rv32AsmCases)
        {
            UInt32 words[48] = {};
            SizeType count = 0;
            UInt32 line = 0;
            const Rv::Rv32AsmError error = Rv::Rv32Assembler::Assemble(
                c.Source, std::strlen(c.Source), words, 48, count, &line);

            CHECK(std::strcmp(Rv::Rv32AsmErrorName(error), c.ExpectedError) == 0);
            CHECK(line == static_cast<UInt32>(c.ExpectedErrorLine));
            if (error != Rv::Rv32AsmError::None)
            {
                CHECK(count == 0);
                continue;
            }

            CHECK(count == static_cast<SizeType>(c.WordCount));
            for (int i = 0; i < c.WordCount; ++i)
            {
                CHECK(words[i] == c.Words[i]);
                Rv::Rv32DecodedInstruction decoded{};
                CHECK(Rv::Disassemble(words[i], decoded));
            }
        }
    }

    // 2) 汇编锚点：伪指令展开与边界行为按规范手算
    {
        CHECK_SECTION("模拟149 / 汇编锚点");

        // nop 就是 addi x0,x0,0；ret 就是 jalr x0,0(ra)。
        CHECK(Rv::Encoder::Addi(0, 0, 0) == 0x00000013u);
        CHECK(Rv::Encoder::Jalr(0, 1, 0) == 0x00008067u);

        UInt32 words[8] = {};
        SizeType count = 0;

        // li x5,-1 -> addi x5,x0,-1。
        const char* loadNegative = "li x5, -1";
        CHECK(Rv::Rv32Assembler::Assemble(loadNegative, std::strlen(loadNegative), words, 8, count) ==
              Rv::Rv32AsmError::None);
        CHECK(count == 1u);
        CHECK(words[0] == 0xFFF00293u);

        // 标号在自身位置：j 的偏移为 0。
        const char* selfJump = "l1:\n  j l1\n";
        CHECK(Rv::Rv32Assembler::Assemble(selfJump, std::strlen(selfJump), words, 8, count) ==
              Rv::Rv32AsmError::None);
        CHECK(count == 1u);
        CHECK(words[0] == Rv::Encoder::Jal(0, 0));

        // 数字目标按相对字节偏移解释：beq x1,x2,4。
        const char* branch = "beq x1, x2, 4\n";
        CHECK(Rv::Rv32Assembler::Assemble(branch, std::strlen(branch), words, 8, count) ==
              Rv::Rv32AsmError::None);
        CHECK(words[0] == Rv::Encoder::Beq(1, 2, 4));

        // 负偏移访存与 ABI 别名。
        const char* store = "sw s0, -4(sp)\n";
        CHECK(Rv::Rv32Assembler::Assemble(store, std::strlen(store), words, 8, count) ==
              Rv::Rv32AsmError::None);
        CHECK(words[0] == Rv::Encoder::Sw(8, 2, static_cast<UInt32>(-4)));

        // mv a0,a1 展开成 addi a0,a1,0。
        const char* move = "mv a0, a1\n";
        CHECK(Rv::Rv32Assembler::Assemble(move, std::strlen(move), words, 8, count) ==
              Rv::Rv32AsmError::None);
        CHECK(words[0] == Rv::Encoder::Addi(10, 11, 0));

        // 输出缓冲区不足：一条也放不下时必须报错且不写指令。
        const char* two = "nop\nnop\n";
        CHECK(Rv::Rv32Assembler::Assemble(two, std::strlen(two), words, 1, count) ==
              Rv::Rv32AsmError::OutputTooSmall);
        CHECK(count == 0u);

        // 空源码与空指针。
        CHECK(Rv::Rv32Assembler::Assemble("", 0, words, 8, count) == Rv::Rv32AsmError::None);
        CHECK(count == 0u);
        CHECK(Rv::Rv32Assembler::Assemble(nullptr, 0, words, 8, count) == Rv::Rv32AsmError::BadOperand);

        // 出错行号：前两行合法，第三行是未知助记符。
        const char* late = "nop\naddi x1, x2, 3\nfrobnicate\n";
        UInt32 line = 0;
        CHECK(Rv::Rv32Assembler::Assemble(late, std::strlen(late), words, 8, count, &line) ==
              Rv::Rv32AsmError::UnknownMnemonic);
        CHECK(line == 3u);
    }

    // 3) 执行对拍：汇编 -> 装载 -> 运行，核对寄存器、陷阱与内存
    {
        CHECK_SECTION("模拟149 / 汇编产物执行对拍");
        for (const auto& c : Rv32AsmProgramCases)
        {
            UInt32 words[64] = {};
            SizeType count = 0;
            CHECK(Rv::Rv32Assembler::Assemble(c.Source, std::strlen(c.Source), words, 64, count) ==
                  Rv::Rv32AsmError::None);
            CHECK(count > 0u);

            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000u, words, count);
            for (int i = 0; i < c.InitialMemoryCount; ++i)
            {
                memory.Write32(c.InitialMemory[i].Address, c.InitialMemory[i].Value);
            }

            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000u);
            for (UInt32 i = 0; i < 32u; ++i)
            {
                cpu.SetReg(i, c.InitialRegisters[i]);
            }

            const Rv::Rv32Trap trap = cpu.Run(static_cast<UInt64>(c.MaxSteps));
            CHECK(trap.Reason == static_cast<Rv::Rv32TrapReason>(c.ExpectedReason));
            CHECK(trap.Pc == c.ExpectedPc);
            CHECK(trap.Steps == c.ExpectedSteps);
            CHECK(trap.EcallNumber == c.ExpectedEcallNumber);
            for (UInt32 i = 0; i < 32u; ++i)
            {
                CHECK(cpu.Reg(i) == c.ExpectedRegisters[i]);
            }
            for (int i = 0; i < c.ProbeCount; ++i)
            {
                CHECK(memory.Read32(c.Probes[i].Address) == c.Probes[i].Value);
            }
        }
    }

    // 4) ELF 写出：字节级比对 + 装载器往返 + 端到端执行
    {
        CHECK_SECTION("模拟149 / ELF32 写出对拍");
        for (const auto& c : Rv32ElfWriteCases)
        {
            UInt8 blob[256] = {};
            SizeType written = 0;
            CHECK(Rv::WriteExecutable(c.Words, static_cast<SizeType>(c.WordCount), c.LoadAddress, c.Entry,
                                      blob, sizeof(blob), written) == Rv::Rv32ElfWriteError::None);
            CHECK(written == static_cast<SizeType>(c.ExpectedSize));
            for (int i = 0; i < c.ExpectedSize; ++i)
            {
                CHECK(blob[i] == c.Expected[i]);
            }

            Rv::Rv32ElfImage image;
            CHECK(Rv::Parse(blob, written, image) == Rv::Rv32ElfError::None);
            CHECK(image.Entry == c.Entry);
            CHECK(image.SegmentCount == 1u);
            CHECK(image.Segments[0].VirtualAddress == c.LoadAddress);
            CHECK(image.Segments[0].FileSize == static_cast<UInt32>(c.WordCount) * 4u);
            CHECK(image.Segments[0].MemorySize == static_cast<UInt32>(c.WordCount) * 4u);
            CHECK(image.Segments[0].Flags == 5u);

            Rv::Rv32Memory memory;
            CHECK(Rv::Load(image, memory) == Rv::Rv32ElfError::None);
            for (int i = 0; i < c.WordCount; ++i)
            {
                CHECK(memory.Read32(c.LoadAddress + static_cast<UInt32>(i) * 4u) == c.Words[i]);
            }
        }
    }

    // 5) 端到端：汇编 -> 写 ELF -> 解析 -> 装载 -> 运行 -> 陷阱
    {
        CHECK_SECTION("模拟149 / 汇编到执行端到端");
        const char* source =
            "        li t0, 3\n"
            "loop:\n"
            "        addi t0, t0, -1\n"
            "        bnez t0, loop\n"
            "        li a7, 5\n"
            "        ecall\n";
        UInt32 words[16] = {};
        SizeType count = 0;
        CHECK(Rv::Rv32Assembler::Assemble(source, std::strlen(source), words, 16, count) ==
              Rv::Rv32AsmError::None);
        CHECK(count == 5u);

        UInt8 blob[256] = {};
        SizeType written = 0;
        CHECK(Rv::WriteExecutable(words, count, 0x4000u, 0x4000u, blob, sizeof(blob), written) ==
              Rv::Rv32ElfWriteError::None);

        Rv::Rv32ElfImage image;
        CHECK(Rv::Parse(blob, written, image) == Rv::Rv32ElfError::None);
        Rv::Rv32Memory memory;
        CHECK(Rv::Load(image, memory) == Rv::Rv32ElfError::None);

        Rv::Rv32Cpu cpu(memory);
        cpu.Reset(image.Entry);
        const Rv::Rv32Trap trap = cpu.Run(64);
        CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
        CHECK(trap.EcallNumber == 5u);
        CHECK(cpu.Reg(5) == 0u);
        CHECK(cpu.Pc() == 0x4000u + 4u * 4u);
    }

    // 6) 多段写出：代码 RX + 数据 RW + BSS，BSS 必须被显式清零
    {
        CHECK_SECTION("模拟149 / 多段 ELF 与 BSS");
        const UInt8 code[8] = {0x13u, 0x00u, 0x00u, 0x00u, 0x73u, 0x00u, 0x00u, 0x00u};
        const UInt8 data[4] = {0xAAu, 0xBBu, 0xCCu, 0xDDu};

        Rv::Rv32ElfWriteSegment segments[2];
        segments[0].VirtualAddress = 0x1000u;
        segments[0].Flags = 5u;
        segments[0].Data = code;
        segments[0].FileSize = sizeof(code);
        segments[0].MemorySize = sizeof(code);
        segments[1].VirtualAddress = 0x3000u;
        segments[1].Flags = 6u;
        segments[1].Data = data;
        segments[1].FileSize = sizeof(data);
        segments[1].MemorySize = 16u;

        UInt8 blob[512] = {};
        SizeType written = 0;
        CHECK(Rv::WriteElf32(segments, 2, 0x1000u, blob, sizeof(blob), written) ==
              Rv::Rv32ElfWriteError::None);

        Rv::Rv32ElfImage image;
        CHECK(Rv::Parse(blob, written, image) == Rv::Rv32ElfError::None);
        CHECK(image.Entry == 0x1000u);
        CHECK(image.SegmentCount == 2u);
        CHECK(image.Segments[1].VirtualAddress == 0x3000u);
        CHECK(image.Segments[1].FileSize == 4u);
        CHECK(image.Segments[1].MemorySize == 16u);

        Rv::Rv32Memory memory;
        memory.Fill(0x3000u, 0x5Au, 16u);
        CHECK(Rv::Load(image, memory) == Rv::Rv32ElfError::None);
        CHECK(memory.Read8(0x3000u) == 0xAAu);
        CHECK(memory.Read8(0x3001u) == 0xBBu);
        CHECK(memory.Read8(0x3002u) == 0xCCu);
        CHECK(memory.Read8(0x3003u) == 0xDDu);
        for (UInt32 address = 0x3004u; address < 0x3010u; ++address)
        {
            CHECK(memory.Read8(address) == 0u);
        }

        Rv::Rv32Cpu cpu(memory);
        cpu.Reset(image.Entry);
        const Rv::Rv32Trap trap = cpu.Run(8);
        CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
        CHECK(trap.Steps == 1u);
    }

    // 7) 写出错误码
    {
        CHECK_SECTION("模拟149 / ELF 写出错误码");
        const UInt32 words[4] = {0x00000013u, 0x00000013u, 0x00000013u, 0x00000013u};
        UInt8 blob[256] = {};
        SizeType written = 99;

        UInt32 one = 0x00000013u;
        CHECK(Rv::WriteExecutable(&one, 1, 0x1000u, 0x1000u, nullptr, 256, written) ==
              Rv::Rv32ElfWriteError::NullOutput);
        CHECK(written == 0u);

        CHECK(Rv::WriteExecutable(words, 4, 0x1000u, 0x1000u, blob, 8, written) ==
              Rv::Rv32ElfWriteError::OutputTooSmall);
        CHECK(written == 0u);

        CHECK(Rv::WriteExecutable(words, 4, 0x1000u, 0x1002u, blob, sizeof(blob), written) ==
              Rv::Rv32ElfWriteError::UnalignedEntry);
        CHECK(Rv::WriteExecutable(words, 4, 0x1002u, 0x1000u, blob, sizeof(blob), written) ==
              Rv::Rv32ElfWriteError::UnalignedLoadAddress);
        CHECK(Rv::WriteExecutable(nullptr, 4, 0x1000u, 0x1000u, blob, sizeof(blob), written) ==
              Rv::Rv32ElfWriteError::NullSegmentData);

        Rv::Rv32ElfWriteSegment segment;
        segment.VirtualAddress = 0x1000u;
        segment.Data = reinterpret_cast<const UInt8*>(&one);
        segment.FileSize = 4u;
        segment.MemorySize = 2u;
        CHECK(Rv::WriteElf32(&segment, 1, 0x1000u, blob, sizeof(blob), written) ==
              Rv::Rv32ElfWriteError::SegmentFileSizeExceedsMemory);

        segment.MemorySize = 8u;
        segment.VirtualAddress = 0xFFFFFFFCu;
        CHECK(Rv::WriteElf32(&segment, 1, 0x1000u, blob, sizeof(blob), written) ==
              Rv::Rv32ElfWriteError::SegmentAddressOverflow);

        segment.VirtualAddress = 0x1000u;
        segment.Data = nullptr;
        CHECK(Rv::WriteElf32(&segment, 1, 0x1000u, blob, sizeof(blob), written) ==
              Rv::Rv32ElfWriteError::NullSegmentData);

        CHECK(Rv::WriteElf32(nullptr, 1, 0x1000u, blob, sizeof(blob), written) ==
              Rv::Rv32ElfWriteError::NoSegments);
        CHECK(Rv::WriteElf32(&segment, 0, 0x1000u, blob, sizeof(blob), written) ==
              Rv::Rv32ElfWriteError::NoSegments);

        Rv::Rv32ElfWriteSegment many[17] = {};
        CHECK(Rv::WriteElf32(many, 17, 0x1000u, blob, sizeof(blob), written) ==
              Rv::Rv32ElfWriteError::TooManySegments);

        Rv::Rv32ElfWriteSegment empty;
        empty.VirtualAddress = 0x1000u;
        empty.Data = nullptr;
        empty.FileSize = 0u;
        empty.MemorySize = 0u;
        CHECK(Rv::WriteElf32(&empty, 1, 0x1000u, blob, sizeof(blob), written) ==
              Rv::Rv32ElfWriteError::None);
        CHECK(written == 84u);
    }
}
