// ============================================================================
//  第 154 轮：RV32IM 程序化代码构建器（Emulation 命名空间）
//  独立 oracle：tools/round154_oracle.py 内从零实现的 Python 构建器模型
//  （前向 fixup 链 + 立即回填 + 粘滞错误），另有一份"先定位后编码"的朴素
//  两遍实现与模型互相印证；手工用例再与第 149 轮 Python 汇编器逐字对拍。
//  本测试回放向量里的操作脚本，逐条比对机器码与错误码，并在 Rv32Cpu 上
//  执行两个可执行用例核对退出码；另与 C++ 的 Rv32Assembler 做文本差分，
//  并覆盖容量、前向/后向偏移边界与粘滞错误。
// ============================================================================

namespace
{
    /// <summary>按容量档位回放一个构建器向量用例。</summary>
    /// <typeparam name="IC">指令容量。</typeparam>
    /// <typeparam name="LC">标签容量。</typeparam>
    /// <typeparam name="FC">fixup 容量。</typeparam>
    template <::ASL::SizeType IC, ::ASL::UInt32 LC, ::ASL::UInt32 FC>
    void ReplayBuilderCase(const ::ASL::Test::Rv32BuilderCase& c)
    {
        using Builder = ::ASL::Emulation::RiscV::Rv32CodeBuilder<IC, LC, FC>;
        using Label = typename Builder::Label;

        Builder builder;
        for (int i = 0; i < c.OpCount; ++i)
        {
            const ::ASL::Test::Rv32BuilderOp& op = c.Ops[i];
            // 脚本里的标签序号就是 builder 的标签句柄（都是 1 基创建顺序）；
            // 引用一个尚未创建的序号会由 builder 报 UnknownLabel，与 oracle 一致。
            const auto handleOf = [](::ASL::UInt32 ordinal) -> Label {
                return static_cast<Label>(ordinal);
            };
            switch (op.Op)
            {
            case 0: builder.Emit(op.A); break;
            case 1: builder.CreateLabel(); break;
            case 2: builder.Bind(handleOf(op.A)); break;
            case 3: builder.EmitJal(op.A, handleOf(op.B)); break;
            case 4: builder.EmitBranch(op.A, op.B, op.C, handleOf(op.D)); break;
            case 5: builder.EmitJ(handleOf(op.A)); break;
            case 6: builder.Finalize(); break;
            default:
                CHECK(false);
                break;
            }
        }

        if (static_cast<int>(builder.Error()) != c.ExpectedError)
        {
            std::printf("  [BUILDER-ERROR] %s: got %d want %d\n",
                        c.Name, static_cast<int>(builder.Error()), c.ExpectedError);
        }
        CHECK(static_cast<int>(builder.Error()) == c.ExpectedError);
        CHECK(builder.Count() == static_cast<SizeType>(c.ExpectedCount));

        bool wordsMatch = builder.Count() == static_cast<SizeType>(c.ExpectedCount);
        for (int i = 0; wordsMatch && i < c.ExpectedCount; ++i)
        {
            if (builder.Data()[i] != c.Expected[i])
            {
                wordsMatch = false;
            }
        }
        if (!wordsMatch)
        {
            std::printf("  [BUILDER-WORDS] %s: mismatch\n", c.Name);
        }
        CHECK(wordsMatch);

        // 可执行用例：构建器产物直接投喂 Rv32Cpu，核对退出码。
        if (c.ExpectedExit >= 0)
        {
            ::ASL::Emulation::RiscV::Rv32Memory memory;
            memory.LoadWords(0x1000u, builder.Data(), builder.Count());
            ::ASL::Emulation::RiscV::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000u);
            const ::ASL::Emulation::RiscV::Rv32Trap trap = cpu.Run(10000);
            if (trap.Reason != ::ASL::Emulation::RiscV::Rv32TrapReason::Ecall)
            {
                std::printf("  [BUILDER-EXEC] %s: trap %d\n", c.Name, static_cast<int>(trap.Reason));
            }
            CHECK(trap.Reason == ::ASL::Emulation::RiscV::Rv32TrapReason::Ecall);
            CHECK(cpu.Reg(10) == static_cast<::ASL::UInt32>(c.ExpectedExit));
        }
    }

    /// <summary>按 Profile 字段把用例分发到对应容量实例。</summary>
    void ReplayBuilderProfile(const ::ASL::Test::Rv32BuilderCase& c)
    {
        switch (c.Profile)
        {
        case 0: ReplayBuilderCase<256, 64, 256>(c); break;
        case 1: ReplayBuilderCase<8, 4, 4>(c); break;
        case 2: ReplayBuilderCase<4, 2, 2>(c); break;
        default:
            CHECK(false);
            break;
        }
    }

    /// <summary>比较文本汇编器输出与构建器输出是否逐字一致。</summary>
    /// <param name="name">用例名（仅用于失败输出）。</param>
    /// <param name="source">RV32 汇编源码。</param>
    /// <param name="builder">等价程序已由构建器发射完毕。</param>
    template <typename BuilderType>
    void CheckAssemblerDifferential(const char* name, const char* source, const BuilderType& builder)
    {
        using namespace ::ASL;
        namespace Rv = ::ASL::Emulation::RiscV;

        UInt32 code[64] = {};
        SizeType count = 0;
        UInt32 errorLine = 0;
        const Rv::Rv32AsmError error = Rv::Rv32Assembler::Assemble(
            source, std::strlen(source), code, 64, count, &errorLine);
        if (error != Rv::Rv32AsmError::None)
        {
            std::printf("  [ASM-ERROR] %s: %s (line %u)\n", name, Rv::Rv32AsmErrorName(error),
                        static_cast<unsigned>(errorLine));
        }
        CHECK(error == Rv::Rv32AsmError::None);
        CHECK(count == builder.Count());

        bool same = count == builder.Count();
        for (SizeType i = 0; same && i < count; ++i)
        {
            if (code[i] != builder.Data()[i])
            {
                same = false;
            }
        }
        if (!same)
        {
            std::printf("  [ASM-DIFF] %s: assembler=%zu builder=%zu\n", name,
                        static_cast<size_t>(count), static_cast<size_t>(builder.Count()));
        }
        CHECK(same);
    }
}  // namespace

void TestRound154()
{
    using namespace ::ASL;
    namespace Rv = ::ASL::Emulation::RiscV;
    using Case = ::ASL::Test::Rv32BuilderCase;

    // 1) 向量回放：操作脚本 -> 机器码/错误码逐条比对
    {
        CHECK_SECTION("模拟154 / 构建器向量回放");
        for (const Case& c : ::ASL::Test::Rv32BuilderCases)
        {
            ReplayBuilderProfile(c);
        }
    }

    // 2) 与文本汇编器差分：同一程序两条生成路径必须逐字相同
    {
        CHECK_SECTION("模拟154 / 与 Rv32Assembler 差分");
        {
            const char* source =
                "  addi x5, x0, 0\n"
                "  addi x6, x0, 10\n"
                "  addi x7, x0, 1\n"
                "loop:\n"
                "  add x5, x5, x6\n"
                "  sub x6, x6, x7\n"
                "  bne x6, x0, loop\n"
                "  addi x10, x5, 0\n"
                "  addi x17, x0, 2\n"
                "  ecall\n";
            Rv::Rv32CodeBuilder<64, 8, 8> builder;
            const auto loop = builder.CreateLabel();
            builder.Emit(Rv::Encoder::Addi(5, 0, 0));
            builder.Emit(Rv::Encoder::Addi(6, 0, 10));
            builder.Emit(Rv::Encoder::Addi(7, 0, 1));
            builder.Bind(loop);
            builder.Emit(Rv::Encoder::R(0, 6, 5, 0, 5, 0x33u));
            builder.Emit(Rv::Encoder::R(0x20u, 7, 6, 0, 6, 0x33u));
            builder.EmitBne(6, 0, loop);
            builder.Emit(Rv::Encoder::Addi(10, 5, 0));
            builder.Emit(Rv::Encoder::Addi(17, 0, 2));
            builder.Emit(0x00000073u);
            CHECK(builder.Finalize());
            CheckAssemblerDifferential("asm-loop", source, builder);
        }
        {
            const char* source =
                "  beq x1, x2, target\n"
                "  bne x3, x4, target\n"
                "  blt x5, x6, target\n"
                "  bge x7, x8, target\n"
                "  bltu x9, x10, target\n"
                "  bgeu x11, x12, target\n"
                "  jal x1, target\n"
                "  jal x0, target\n"
                "target:\n"
                "  addi x10, x0, 42\n"
                "  addi x17, x0, 2\n"
                "  ecall\n";
            Rv::Rv32CodeBuilder<64, 8, 8> builder;
            const auto target = builder.CreateLabel();
            builder.EmitBeq(1, 2, target);
            builder.EmitBne(3, 4, target);
            builder.EmitBlt(5, 6, target);
            builder.EmitBge(7, 8, target);
            builder.EmitBltu(9, 10, target);
            builder.EmitBgeu(11, 12, target);
            builder.EmitJal(1, target);
            builder.EmitJ(target);
            builder.Bind(target);
            builder.Emit(Rv::Encoder::Addi(10, 0, 42));
            builder.Emit(Rv::Encoder::Addi(17, 0, 2));
            builder.Emit(0x00000073u);
            CHECK(builder.Finalize());
            CheckAssemblerDifferential("asm-six-branches", source, builder);
        }
        {
            const char* source =
                "start:\n"
                "  addi x5, x5, 1\n"
                "  beq x5, x0, start\n"
                "  jal x1, start\n"
                "  addi x10, x5, 0\n";
            Rv::Rv32CodeBuilder<64, 8, 8> builder;
            const auto start = builder.CreateLabel();
            builder.Bind(start);
            builder.Emit(Rv::Encoder::Addi(5, 5, 1));
            builder.EmitBeq(5, 0, start);
            builder.EmitJal(1, start);
            builder.Emit(Rv::Encoder::Addi(10, 5, 0));
            CHECK(builder.Finalize());
            CheckAssemblerDifferential("asm-backward", source, builder);
        }
    }

    // 3) 访问器与 fixup 槽位语义
    {
        CHECK_SECTION("模拟154 / 访问器与 fixup 槽位");
        Rv::Rv32CodeBuilder<8, 4, 4> builder;
        CHECK(builder.Count() == 0);
        CHECK(builder.Here() == 0);
        CHECK(builder.Data() != nullptr);
        CHECK(builder.CreatedLabelCount() == 0);
        CHECK(!builder.Failed());
        CHECK(builder.Error() == Rv::Rv32CodeBuilderError::None);

        const auto label = builder.CreateLabel();
        CHECK(label != decltype(builder)::InvalidLabel);
        CHECK(builder.CreatedLabelCount() == 1);
        CHECK(builder.FixupCount() == 0);
        CHECK(builder.EmitJal(1, label));
        CHECK(builder.Count() == 1);
        CHECK(builder.Here() == 1);
        CHECK(builder.FixupCount() == 1);
        CHECK(builder.Bind(label));
        // 槽位不回收：绑定只清空链头，记录仍占位，避免复杂度从 O(1) 退化。
        CHECK(builder.FixupCount() == 1);
        CHECK(builder.Finalize());
        CHECK(builder.Data()[0] == Rv::Encoder::Jal(1, 4));
    }

    // 4) 容量错误：指令溢出、标签过多、fixup 过多，且错误粘滞
    {
        CHECK_SECTION("模拟154 / 容量错误与粘滞语义");
        {
            Rv::Rv32CodeBuilder<4, 4, 4> builder;
            for (UInt32 i = 0; i < 4; ++i)
            {
                CHECK(builder.Emit(Rv::Encoder::Addi(5, 0, static_cast<UInt32>(i))));
            }
            CHECK(!builder.Emit(0));
            CHECK(builder.Error() == Rv::Rv32CodeBuilderError::InstructionOverflow);
            CHECK(builder.Count() == 4);
            // 粘滞：后续任何操作失败且不覆盖首个错误码。
            CHECK(!builder.Emit(0));
            CHECK(builder.Error() == Rv::Rv32CodeBuilderError::InstructionOverflow);
            CHECK(builder.CreateLabel() == decltype(builder)::InvalidLabel);
            CHECK(builder.Error() == Rv::Rv32CodeBuilderError::InstructionOverflow);
            CHECK(!builder.Finalize());
            CHECK(builder.Error() == Rv::Rv32CodeBuilderError::InstructionOverflow);
        }
        {
            Rv::Rv32CodeBuilder<8, 2, 4> builder;
            CHECK(builder.CreateLabel() == 1);
            CHECK(builder.CreateLabel() == 2);
            CHECK(builder.CreateLabel() == decltype(builder)::InvalidLabel);
            CHECK(builder.Error() == Rv::Rv32CodeBuilderError::TooManyLabels);
        }
        {
            Rv::Rv32CodeBuilder<8, 4, 2> builder;
            const auto a = builder.CreateLabel();
            const auto b = builder.CreateLabel();
            const auto c = builder.CreateLabel();
            CHECK(builder.EmitBeq(1, 2, a));
            CHECK(builder.EmitBeq(1, 2, b));
            CHECK(!builder.EmitBeq(1, 2, c));
            CHECK(builder.Error() == Rv::Rv32CodeBuilderError::TooManyFixups);
            CHECK(builder.FixupCount() == 2);
        }
    }

    // 5) B/J 偏移边界：4080 与 4092 通过、4096 越界；负向同理
    {
        CHECK_SECTION("模拟154 / 偏移范围边界");
        {
            Rv::Rv32CodeBuilder<1100, 4, 4> builder;
            const auto label = builder.CreateLabel();
            CHECK(builder.EmitBlt(5, 6, label));
            for (int i = 0; i < 1022; ++i)
            {
                builder.Emit(0);
            }
            CHECK(builder.Bind(label));
            CHECK(!builder.Failed());
            CHECK(builder.Data()[0] == Rv::Encoder::Blt(5, 6, 4092u));
        }
        {
            Rv::Rv32CodeBuilder<1100, 4, 4> builder;
            const auto label = builder.CreateLabel();
            CHECK(builder.EmitBlt(5, 6, label));
            for (int i = 0; i < 1023; ++i)
            {
                builder.Emit(0);
            }
            CHECK(!builder.Bind(label));
            CHECK(builder.Error() == Rv::Rv32CodeBuilderError::OffsetOutOfRange);
        }
        {
            Rv::Rv32CodeBuilder<1100, 4, 4> builder;
            const auto label = builder.CreateLabel();
            CHECK(builder.Bind(label));
            for (int i = 0; i < 1024; ++i)
            {
                builder.Emit(0);
            }
            CHECK(builder.EmitBne(7, 8, label));
            CHECK(!builder.Failed());
            CHECK(builder.Data()[1024] == Rv::Encoder::Bne(7, 8, static_cast<UInt32>(-4096)));
        }
        {
            Rv::Rv32CodeBuilder<1100, 4, 4> builder;
            const auto label = builder.CreateLabel();
            CHECK(builder.Bind(label));
            for (int i = 0; i < 1025; ++i)
            {
                builder.Emit(0);
            }
            CHECK(!builder.EmitBne(7, 8, label));
            CHECK(builder.Error() == Rv::Rv32CodeBuilderError::OffsetOutOfRange);
        }
    }

    // 6) J 型 1 MiB 边界（静态存储，避免 1 MiB 栈对象）
    {
        CHECK_SECTION("模拟154 / J 型 1MiB 边界");
        {
            static Rv::Rv32CodeBuilder<262200, 4, 4> builder;
            const auto label = builder.CreateLabel();
            CHECK(builder.EmitJal(1, label));
            bool emitted = true;
            for (SizeType i = 0; i < 262142 && emitted; ++i)
            {
                emitted = builder.Emit(0);
            }
            CHECK(emitted);
            CHECK(builder.Bind(label));
            CHECK(!builder.Failed());
            CHECK(builder.Data()[0] == Rv::Encoder::Jal(1, 1048572u));
        }
        {
            static Rv::Rv32CodeBuilder<262300, 4, 4> builder;
            const auto label = builder.CreateLabel();
            CHECK(builder.EmitJal(1, label));
            bool emitted = true;
            for (SizeType i = 0; i < 262143 && emitted; ++i)
            {
                emitted = builder.Emit(0);
            }
            CHECK(emitted);
            CHECK(!builder.Bind(label));
            CHECK(builder.Error() == Rv::Rv32CodeBuilderError::OffsetOutOfRange);
        }
    }

    // 7) 错误码名称稳定（向量表与日志共用）
    {
        CHECK_SECTION("模拟154 / 错误码名称");
        CHECK(std::strcmp(Rv::Rv32CodeBuilderErrorName(Rv::Rv32CodeBuilderError::None), "None") == 0);
        CHECK(std::strcmp(Rv::Rv32CodeBuilderErrorName(
                              Rv::Rv32CodeBuilderError::InstructionOverflow),
                          "InstructionOverflow") == 0);
        CHECK(std::strcmp(Rv::Rv32CodeBuilderErrorName(Rv::Rv32CodeBuilderError::TooManyLabels),
                          "TooManyLabels") == 0);
        CHECK(std::strcmp(Rv::Rv32CodeBuilderErrorName(Rv::Rv32CodeBuilderError::TooManyFixups),
                          "TooManyFixups") == 0);
        CHECK(std::strcmp(Rv::Rv32CodeBuilderErrorName(Rv::Rv32CodeBuilderError::UnknownLabel),
                          "UnknownLabel") == 0);
        CHECK(std::strcmp(Rv::Rv32CodeBuilderErrorName(Rv::Rv32CodeBuilderError::DuplicateBind),
                          "DuplicateBind") == 0);
        CHECK(std::strcmp(Rv::Rv32CodeBuilderErrorName(Rv::Rv32CodeBuilderError::OffsetOutOfRange),
                          "OffsetOutOfRange") == 0);
        CHECK(std::strcmp(Rv::Rv32CodeBuilderErrorName(Rv::Rv32CodeBuilderError::UnboundLabel),
                          "UnboundLabel") == 0);
        CHECK(std::strcmp(Rv::Rv32CodeBuilderErrorName(Rv::Rv32CodeBuilderError::InvalidLabel),
                          "InvalidLabel") == 0);
    }
}
