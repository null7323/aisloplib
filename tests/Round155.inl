// ============================================================================
//  第 155 轮：RV32IM 多目标文件链接器（Emulation 命名空间）
//  独立 oracle：tools/round155_oracle.py 内从零实现的 Python 链接器模型，
//  另有一份 bytearray/struct 机制的参考实现与模型逐字互查；可执行用例由
//  第 147 轮参考解释器给出期望退出码。本测试回放向量，逐条比对错误码、
//  字数、统计与镜像内容，并在 Rv32Cpu 上执行跨对象 jal/branch 用例；
//  另手工覆盖对象数上限、空指针、部分应用后失败、B/J 型真实边界。
// ============================================================================

namespace
{
    /// <summary>回放一个链接器向量用例。</summary>
    void ReplayLinkCase(const ::ASL::Test::Rv32LinkCase& c)
    {
        using namespace ::ASL;
        namespace Rv = ::ASL::Emulation::RiscV;

        Rv::Rv32LinkObject objectArray[8] = {};
        for (int i = 0; i < c.ObjectCount; ++i)
        {
            objectArray[i].Words = c.Words + c.Objects[i].WordOffset;
            objectArray[i].Count = static_cast<SizeType>(c.Objects[i].Count);
        }

        Rv::Rv32LinkSymbol symbolArray[16] = {};
        for (int i = 0; i < c.SymbolCount; ++i)
        {
            symbolArray[i].Object = c.Symbols[i].Object;
            symbolArray[i].WordIndex = c.Symbols[i].WordIndex;
        }

        Rv::Rv32LinkReloc relocArray[16] = {};
        for (int i = 0; i < c.RelocCount; ++i)
        {
            relocArray[i].Object = c.Relocs[i].Object;
            relocArray[i].WordIndex = c.Relocs[i].WordIndex;
            relocArray[i].Kind = static_cast<Rv::Rv32RelocKind>(c.Relocs[i].Kind);
            relocArray[i].Symbol = c.Relocs[i].Symbol;
            relocArray[i].Addend = c.Relocs[i].Addend;
        }

        UInt32 output[64] = {};
        SizeType wordCount = static_cast<SizeType>(0x5A5A5A5Au);
        Rv::Rv32LinkStats stats;
        const Rv::Rv32LinkError error = Rv::Rv32Linker::Link(
            c.ObjectCount != 0 ? objectArray : nullptr, static_cast<UInt32>(c.ObjectCount),
            c.SymbolCount != 0 ? symbolArray : nullptr, static_cast<UInt32>(c.SymbolCount),
            c.RelocCount != 0 ? relocArray : nullptr, static_cast<UInt32>(c.RelocCount),
            c.BaseAddress, c.WordPoolCount != 0 ? output : nullptr,
            static_cast<SizeType>(c.OutputCapacity), wordCount, &stats);

        if (static_cast<int>(error) != c.ExpectedError)
        {
            std::printf("  [LINK-ERROR] %s: got %s want %d\n",
                        c.Name, Rv::Rv32LinkErrorName(error), c.ExpectedError);
        }
        CHECK(static_cast<int>(error) == c.ExpectedError);
        CHECK(wordCount == static_cast<SizeType>(c.ExpectedWordCount));
        CHECK(stats.ObjectCount == static_cast<UInt32>(c.ExpectedObjectCount));
        CHECK(stats.SymbolCount == static_cast<UInt32>(c.ExpectedSymbolCount));
        CHECK(stats.RelocationCount == static_cast<UInt32>(c.ExpectedRelocCount));
        CHECK(stats.AppliedCount == static_cast<UInt32>(c.ExpectedApplied));
        CHECK(stats.WordCount == static_cast<SizeType>(c.ExpectedWordCount));

        if (c.ExpectedError != 0)
        {
            return;
        }

        bool wordsMatch = wordCount == static_cast<SizeType>(c.ExpectedCount);
        for (int i = 0; wordsMatch && i < c.ExpectedCount; ++i)
        {
            if (output[i] != c.Expected[i])
            {
                wordsMatch = false;
            }
        }
        if (!wordsMatch)
        {
            std::printf("  [LINK-WORDS] %s: mismatch\n", c.Name);
        }
        CHECK(wordsMatch);

        // 可执行用例：链接产物直接投喂 Rv32Cpu，核对退出码。
        if (c.ExpectedExit >= 0)
        {
            Rv::Rv32Memory memory;
            memory.LoadWords(c.BaseAddress, output, wordCount);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(c.BaseAddress);
            const Rv::Rv32Trap trap = cpu.Run(10000);
            if (trap.Reason != Rv::Rv32TrapReason::Ecall)
            {
                std::printf("  [LINK-EXEC] %s: trap %d\n", c.Name, static_cast<int>(trap.Reason));
            }
            CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(cpu.Reg(10) == static_cast<UInt32>(c.ExpectedExit));
        }
    }

    /// <summary>链接器手工边界与错误路径。</summary>
    void TestLinkerEdges()
    {
        using namespace ::ASL;
        namespace Rv = ::ASL::Emulation::RiscV;

        CHECK_SECTION("Emulation / Rv32Linker edges");

        // 1) 对象数超过固定容量。
        {
            UInt32 words[65] = {};
            Rv::Rv32LinkObject objects[65] = {};
            for (int i = 0; i < 65; ++i)
            {
                words[i] = Rv::Encoder::Addi(5, 0, 1);
                objects[i].Words = words + i;
                objects[i].Count = 1;
            }
            UInt32 output[65] = {};
            SizeType count = 0;
            CHECK(Rv::Rv32Linker::Link(objects, 65, nullptr, 0, nullptr, 0, 0x1000u,
                                       output, 65, count) == Rv::Rv32LinkError::TooManyObjects);
        }

        // 2) 空指针与空对象指针。
        {
            UInt32 word = Rv::Encoder::Addi(5, 0, 1);
            Rv::Rv32LinkObject object{&word, 1};
            Rv::Rv32LinkSymbol symbol{0, 0};
            Rv::Rv32LinkReloc reloc{0, 0, Rv::Rv32RelocKind::Absolute, 0, 0};
            Rv::Rv32LinkObject badObject{nullptr, 1};
            UInt32 output[4] = {};
            SizeType count = 0;

            CHECK(Rv::Rv32Linker::Link(nullptr, 1, nullptr, 0, nullptr, 0, 0x1000u,
                                       output, 4, count) == Rv::Rv32LinkError::InvalidArgument);
            CHECK(Rv::Rv32Linker::Link(&object, 1, nullptr, 1, nullptr, 0, 0x1000u,
                                       output, 4, count) == Rv::Rv32LinkError::InvalidArgument);
            CHECK(Rv::Rv32Linker::Link(&object, 1, &symbol, 1, nullptr, 1, 0x1000u,
                                       output, 4, count) == Rv::Rv32LinkError::InvalidArgument);
            CHECK(Rv::Rv32Linker::Link(&object, 1, &symbol, 1, &reloc, 1, 0x1000u,
                                       nullptr, 4, count) == Rv::Rv32LinkError::InvalidArgument);
            CHECK(Rv::Rv32Linker::Link(&badObject, 1, nullptr, 0, nullptr, 0, 0x1000u,
                                       output, 4, count) == Rv::Rv32LinkError::InvalidArgument);
        }

        // 3) 部分应用后失败：第一条成功、第二条绝对地址为负，统计应为 1。
        {
            UInt32 words[2] = {Rv::Encoder::Jal(1, 0), 0};
            Rv::Rv32LinkObject object{words, 2};
            Rv::Rv32LinkSymbol symbol{0, 0};
            Rv::Rv32LinkReloc relocs[2] = {
                {0, 0, Rv::Rv32RelocKind::Jal, 0, 0},
                {0, 1, Rv::Rv32RelocKind::Absolute, 0, -0x100000},
            };
            UInt32 output[2] = {};
            SizeType count = 0;
            Rv::Rv32LinkStats stats;
            CHECK(Rv::Rv32Linker::Link(&object, 1, &symbol, 1, relocs, 2, 0x1000u,
                                       output, 2, count, &stats) == Rv::Rv32LinkError::ValueOutOfRange);
            CHECK(stats.AppliedCount == 1);
            CHECK(count == 2);
        }

        // 4) B 型真实边界：1100 字的对象，目标在 1023/1024 字处。
        {
            static UInt32 branchImage[1100] = {};
            static UInt32 branchOutput[1100] = {};
            branchImage[0] = Rv::Encoder::Beq(1, 2, 0);
            Rv::Rv32LinkObject object{branchImage, 1100};
            Rv::Rv32LinkSymbol symbol{0, 1023};
            Rv::Rv32LinkReloc reloc{0, 0, Rv::Rv32RelocKind::Branch, 0, 0};
            SizeType count = 0;

            CHECK(Rv::Rv32Linker::Link(&object, 1, &symbol, 1, &reloc, 1, 0x1000u,
                                       branchOutput, 1100, count) == Rv::Rv32LinkError::None);
            CHECK(count == 1100);
            CHECK(branchOutput[0] == Rv::Encoder::Beq(1, 2, 4092));

            reloc.Addend = 2;
            CHECK(Rv::Rv32Linker::Link(&object, 1, &symbol, 1, &reloc, 1, 0x1000u,
                                       branchOutput, 1100, count) == Rv::Rv32LinkError::None);
            CHECK(branchOutput[0] == Rv::Encoder::Beq(1, 2, 4094));

            reloc.Addend = 4;
            CHECK(Rv::Rv32Linker::Link(&object, 1, &symbol, 1, &reloc, 1, 0x1000u,
                                       branchOutput, 1100, count) == Rv::Rv32LinkError::OffsetOutOfRange);

            // 负向：目标在第 0 字、重定位落在第 1099 字，偏移 -4396 越界。
            reloc.Addend = 0;
            reloc.WordIndex = 1099;
            branchImage[1099] = Rv::Encoder::Bne(3, 4, 0);
            symbol.WordIndex = 0;
            CHECK(Rv::Rv32Linker::Link(&object, 1, &symbol, 1, &reloc, 1, 0x1000u,
                                       branchOutput, 1100, count) == Rv::Rv32LinkError::OffsetOutOfRange);
        }

        // 5) J 型真实边界：262146 字的镜像，跨越 1 MiB 字段上限。
        {
            static UInt32 jumpImage[262146] = {};
            static UInt32 jumpOutput[262146] = {};
            jumpImage[0] = Rv::Encoder::Jal(1, 0);
            jumpImage[262145] = Rv::Encoder::Jal(0, 0);
            Rv::Rv32LinkObject object{jumpImage, 262146};
            Rv::Rv32LinkSymbol symbol{0, 262143};
            Rv::Rv32LinkReloc reloc{0, 0, Rv::Rv32RelocKind::Jal, 0, 0};
            SizeType count = 0;

            // 262143 * 4 = 1048572，落在正向上限（1048574）以内。
            CHECK(Rv::Rv32Linker::Link(&object, 1, &symbol, 1, &reloc, 1, 0x1000u,
                                       jumpOutput, 262146, count) == Rv::Rv32LinkError::None);
            CHECK(jumpOutput[0] == Rv::Encoder::Jal(1, 1048572));

            reloc.Addend = 2;
            CHECK(Rv::Rv32Linker::Link(&object, 1, &symbol, 1, &reloc, 1, 0x1000u,
                                       jumpOutput, 262146, count) == Rv::Rv32LinkError::None);
            CHECK(jumpOutput[0] == Rv::Encoder::Jal(1, 1048574));

            reloc.Addend = 4;
            CHECK(Rv::Rv32Linker::Link(&object, 1, &symbol, 1, &reloc, 1, 0x1000u,
                                       jumpOutput, 262146, count) == Rv::Rv32LinkError::OffsetOutOfRange);

            // 负向：重定位在最后一字，目标在 0，偏移 -1048580 越界。
            reloc.WordIndex = 262145;
            reloc.Addend = 0;
            symbol.WordIndex = 0;
            CHECK(Rv::Rv32Linker::Link(&object, 1, &symbol, 1, &reloc, 1, 0x1000u,
                                       jumpOutput, 262146, count) == Rv::Rv32LinkError::OffsetOutOfRange);
        }
    }

    /// <summary>第 155 轮入口。</summary>
    void TestRound155()
    {
        CHECK_SECTION("Emulation / Rv32Linker vectors");
        for (const ::ASL::Test::Rv32LinkCase& c : ::ASL::Test::Rv32LinkCases)
        {
            ReplayLinkCase(c);
        }
        TestLinkerEdges();
    }
}  // namespace
