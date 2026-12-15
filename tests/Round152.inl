// ============================================================================
//  第 152 轮：RV32 语句级迷你语言编译器（Emulation 命名空间）
//  独立 oracle：tools/round152_oracle.py 内从零实现的 Python 解析器、
//  单遍代码生成器与树遍历解释器；生成的指令再交给第 147 轮 Python 参考
//  解释器执行，确认退出码、输出序列与最终变量三路一致。
//  值向量逐条比对机器码，并在 Rv32Cpu 上执行后核对 a0 / 输出区 / 变量寄存器；
//  错误向量核对错误码与 1 基行号、行内列号，以及失败时输出清零。
// ============================================================================
void TestRound152()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    namespace Rv = ::ASL::Emulation::RiscV;

    // 1) 值向量：机器码逐条比对 + 执行后核对退出码 / 输出 / 变量
    {
        CHECK_SECTION("模拟152 / 迷你语言编译与执行对拍");
        for (const auto& c : Rv32MiniCases)
        {
            UInt32 words[512] = {};
            SizeType count = 0;
            UInt32 variableCount = 0;
            UInt32 line = 7;
            UInt32 column = 7;
            const Rv::Rv32MiniError error = Rv::Rv32MiniCompiler::Compile(
                c.Source, std::strlen(c.Source), words, 512, count, variableCount, &line, &column);
            CHECK(error == Rv::Rv32MiniError::None);
            CHECK(line == 0u);
            CHECK(column == 0u);
            CHECK(variableCount == static_cast<UInt32>(c.VariableCount));
            CHECK(count == static_cast<SizeType>(c.InstructionCount));
            bool instructionsMatch = true;
            for (int i = 0; i < c.InstructionCount; ++i)
            {
                if (words[i] != c.Instructions[i])
                {
                    instructionsMatch = false;
                    break;
                }
            }
            CHECK(instructionsMatch);

            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000u, words, count);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000u);
            const Rv::Rv32Trap trap = cpu.Run(200000);
            CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(cpu.Reg(Rv::Rv32MiniCompiler::ResultRegister) == c.ExpectedExit);
            CHECK(cpu.Reg(Rv::Rv32MiniCompiler::OutputCursorRegister) ==
                  Rv::Rv32MiniCompiler::OutputBase +
                      4u * static_cast<UInt32>(c.OutputCount));

            bool outputsMatch = true;
            for (int i = 0; i < c.OutputCount; ++i)
            {
                const UInt32 address =
                    Rv::Rv32MiniCompiler::OutputBase + 4u * static_cast<UInt32>(i);
                if (memory.Read32(address) != c.Outputs[i])
                {
                    outputsMatch = false;
                    break;
                }
            }
            CHECK(outputsMatch);

            bool variablesMatch = true;
            for (int i = 0; i < c.VariableCount; ++i)
            {
                const UInt32 reg = Rv::Rv32MiniCompiler::FirstVariableRegister +
                                   static_cast<UInt32>(i);
                if (cpu.Reg(reg) != c.ExpectedVariables[i])
                {
                    variablesMatch = false;
                    break;
                }
            }
            CHECK(variablesMatch);
        }
    }

    // 2) 错误向量：错误码、1 基行号/列号与失败时清零
    {
        CHECK_SECTION("模拟152 / 错误码与行列号");
        UInt32 words[4096] = {};
        for (const auto& c : Rv32MiniErrorCases)
        {
            SizeType count = 777;
            UInt32 variableCount = 777;
            UInt32 line = 999;
            UInt32 column = 999;
            const Rv::Rv32MiniError error = Rv::Rv32MiniCompiler::Compile(
                c.Source, std::strlen(c.Source), words, static_cast<SizeType>(c.Capacity), count,
                variableCount, &line, &column);
            CHECK(static_cast<int>(error) == c.ExpectedError);
            CHECK(line == c.ExpectedLine);
            CHECK(column == c.ExpectedColumn);
            CHECK(count == 0u);
            CHECK(variableCount == 0u);
        }
    }

    // 3) 锚点：序言/尾声编码、空程序、容量边界、常量与名称函数
    {
        CHECK_SECTION("模拟152 / 序言尾声与边界锚点");

        // 空程序 = 序言（lui x26, 0x20）+ 尾声（a0=0 / a7=2 / ecall）。
        {
            UInt32 words[8] = {};
            SizeType count = 0;
            UInt32 variableCount = 9;
            UInt32 line = 9;
            UInt32 column = 9;
            CHECK(Rv::Rv32MiniCompiler::Compile("", 0, words, 8, count, variableCount, &line,
                                                &column) == Rv::Rv32MiniError::None);
            CHECK(count == 4u);
            CHECK(variableCount == 0u);
            CHECK(line == 0u);
            CHECK(column == 0u);
            CHECK(words[0] == 0x00020D37u);
            CHECK(words[1] == 0x00000513u);
            CHECK(words[2] == 0x00200893u);
            CHECK(words[3] == 0x00000073u);

            // 容量差一条都装不下：序言写 1 条后，尾声第一条在 EOF 处报错。
            CHECK(Rv::Rv32MiniCompiler::Compile("", 0, words, 3, count, variableCount) ==
                  Rv::Rv32MiniError::OutputTooSmall);
            CHECK(count == 0u);
            CHECK(variableCount == 0u);
        }

        // 单个声明 + exit 的完整机器码（与 oracle 向量同源，但此处独立手写）。
        {
            const char* source = "let x = 1; exit(x);";
            UInt32 words[32] = {};
            SizeType count = 0;
            UInt32 variableCount = 0;
            CHECK(Rv::Rv32MiniCompiler::Compile(source, std::strlen(source), words, 32, count,
                                                variableCount) == Rv::Rv32MiniError::None);
            CHECK(count == 11u);
            CHECK(variableCount == 1u);
            CHECK(words[0] == 0x00020D37u);
            CHECK(words[1] == 0x00100293u);
            CHECK(words[2] == 0x00028513u);
            CHECK(words[3] == 0x00050913u);
            CHECK(words[4] == 0x00090293u);
            CHECK(words[5] == 0x00028513u);
            CHECK(words[6] == 0x00200893u);
            CHECK(words[7] == 0x00000073u);
            CHECK(words[8] == 0x00000513u);
            CHECK(words[9] == 0x00200893u);
            CHECK(words[10] == 0x00000073u);
        }

        // 公开常量口径。
        CHECK(Rv::Rv32MiniCompiler::OutputBase == 0x00020000u);
        CHECK(Rv::Rv32MiniCompiler::MaxVariables == 8u);
        CHECK(Rv::Rv32MiniCompiler::MaxIdentifierLength == 31u);
        CHECK(Rv::Rv32MiniCompiler::MaxBlockDepth == 64u);
        CHECK(Rv::Rv32MiniCompiler::ResultRegister == 10u);
        CHECK(Rv::Rv32MiniCompiler::SyscallNumberRegister == 17u);
        CHECK(Rv::Rv32MiniCompiler::ExitSyscall == 2u);
        CHECK(Rv::Rv32MiniCompiler::OutputCursorRegister == 26u);
        CHECK(Rv::Rv32MiniCompiler::FirstVariableRegister == 18u);

        // 空指针与容量为 0 的守卫。
        {
            UInt32 words[4] = {};
            SizeType count = 5;
            UInt32 variableCount = 5;
            CHECK(Rv::Rv32MiniCompiler::Compile(nullptr, 0, words, 4, count, variableCount) ==
                  Rv::Rv32MiniError::InvalidArgument);
            CHECK(count == 0u);
            CHECK(variableCount == 0u);

            SizeType nullCount = 5;
            CHECK(Rv::Rv32MiniCompiler::Compile("", 0, nullptr, 0, nullCount, variableCount) ==
                  Rv::Rv32MiniError::OutputTooSmall);
            CHECK(nullCount == 0u);
            CHECK(variableCount == 0u);
        }

        // 初始化式不能引用正在声明的变量。
        {
            const char* source = "let x = x;";
            UInt32 words[16] = {};
            SizeType count = 0;
            UInt32 variableCount = 0;
            UInt32 line = 0;
            UInt32 column = 0;
            CHECK(Rv::Rv32MiniCompiler::Compile(source, std::strlen(source), words, 16, count,
                                                variableCount, &line, &column) ==
                  Rv::Rv32MiniError::UnknownVariable);
            CHECK(line == 1u);
            CHECK(column == 9u);
        }

        // 运行期语义：条件非零即真；while 每次重算条件；exit 立即停机。
        {
            const char* source = "let i = 0; while (i - 3) { print(i); i = i + 1; } exit(i);";
            UInt32 words[128] = {};
            SizeType count = 0;
            UInt32 variableCount = 0;
            CHECK(Rv::Rv32MiniCompiler::Compile(source, std::strlen(source), words, 128, count,
                                                variableCount) == Rv::Rv32MiniError::None);
            CHECK(variableCount == 1u);
            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000u, words, count);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000u);
            const Rv::Rv32Trap trap = cpu.Run(20000);
            CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(cpu.Reg(10) == 3u);
            CHECK(memory.Read32(Rv::Rv32MiniCompiler::OutputBase) == 0u);
            CHECK(memory.Read32(Rv::Rv32MiniCompiler::OutputBase + 4u) == 1u);
            CHECK(memory.Read32(Rv::Rv32MiniCompiler::OutputBase + 8u) == 2u);
            CHECK(cpu.Reg(26) == Rv::Rv32MiniCompiler::OutputBase + 12u);
        }

        // else 分支未执行时不产生输出；exit 在循环体内立即返回。
        {
            const char* source = "let x = 1; if (x) { } else { print(9); } while (1) { exit(4); } exit(8);";
            UInt32 words[64] = {};
            SizeType count = 0;
            UInt32 variableCount = 0;
            CHECK(Rv::Rv32MiniCompiler::Compile(source, std::strlen(source), words, 64, count,
                                                variableCount) == Rv::Rv32MiniError::None);
            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000u, words, count);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000u);
            const Rv::Rv32Trap trap = cpu.Run(20000);
            CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(cpu.Reg(10) == 4u);
            CHECK(cpu.Reg(26) == Rv::Rv32MiniCompiler::OutputBase);
        }

        // 名称函数逐值覆盖。
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::None), "None") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::InvalidArgument),
                          "InvalidArgument") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::BadCharacter),
                          "BadCharacter") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::UnexpectedToken),
                          "UnexpectedToken") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::ExpectedIdentifier),
                          "ExpectedIdentifier") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::ExpectedAssign),
                          "ExpectedAssign") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::ExpectedSemicolon),
                          "ExpectedSemicolon") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::ExpectedOpenParen),
                          "ExpectedOpenParen") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::ExpectedCloseParen),
                          "ExpectedCloseParen") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::ExpectedBlock),
                          "ExpectedBlock") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::ExpectedCloseBrace),
                          "ExpectedCloseBrace") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::UnknownVariable),
                          "UnknownVariable") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::RedeclaredVariable),
                          "RedeclaredVariable") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::TooManyVariables),
                          "TooManyVariables") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::NameTooLong),
                          "NameTooLong") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::TooDeep), "TooDeep") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::JumpTooFar),
                          "JumpTooFar") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::TooComplex),
                          "TooComplex") == 0);
        CHECK(std::strcmp(Rv::Rv32MiniErrorName(Rv::Rv32MiniError::OutputTooSmall),
                          "OutputTooSmall") == 0);
    }
}
