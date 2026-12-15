// ============================================================================
//  第 151 轮：RV32 表达式即时编译器（Emulation 命名空间）
//  独立 oracle：tools/round151_oracle.py 内从零实现的 Python 解析器、求值器
//  与代码生成器；执行真值再交给第 147 轮 Python 参考解释器跑一遍确认。
//  值向量逐条比对机器码，并在 Rv32Cpu 上执行后核对 a0；错误向量核对
//  错误码、1 基列号与"失败时输出条数为 0"。
// ============================================================================
void TestRound151()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    namespace Rv = ::ASL::Emulation::RiscV;

    // 1) 值向量：机器码逐条比对 + 执行结果对拍
    {
        CHECK_SECTION("模拟151 / 表达式编译与执行对拍");
        for (const auto& c : Rv32ExprCases)
        {
            UInt32 words[64] = {};
            SizeType count = 0;
            UInt32 column = 0;
            const Rv::Rv32ExprError error =
                Rv::CompileExpression(c.Source, std::strlen(c.Source), c.Variables,
                                      static_cast<UInt32>(c.VariableCount), words, 64, count,
                                      &column);
            CHECK(error == Rv::Rv32ExprError::None);
            CHECK(column == 0u);
            CHECK(count == static_cast<SizeType>(c.InstructionCount));
            for (int i = 0; i < c.InstructionCount; ++i)
            {
                CHECK(words[i] == c.Instructions[i]);
            }

            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000u, words, count);
            memory.Write32(0x1000u + static_cast<UInt32>(count) * 4u, 0x00000073u);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000u);
            for (int i = 0; i < c.VariableCount; ++i)
            {
                cpu.SetReg(18u + static_cast<UInt32>(i), c.Values[i]);
            }
            const Rv::Rv32Trap trap = cpu.Run(4096);
            CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(cpu.Reg(10) == c.ExpectedResult);
        }
    }

    // 2) 错误向量：错误码、列号与失败时清零输出条数
    {
        CHECK_SECTION("模拟151 / 错误码与列号");
        for (const auto& c : Rv32ExprErrorCases)
        {
            UInt32 words[64] = {};
            SizeType count = 777;
            UInt32 column = 999;
            const Rv::Rv32ExprError error =
                Rv::CompileExpression(c.Source, std::strlen(c.Source), c.Variables,
                                      static_cast<UInt32>(c.VariableCount), words,
                                      static_cast<SizeType>(c.Capacity), count, &column);
            CHECK(static_cast<int>(error) == c.ExpectedError);
            CHECK(column == c.ExpectedColumn);
            CHECK(count == 0u);
        }
    }

    // 3) 锚点：常量装载边界、容量边界、名称函数与空指针守卫
    {
        CHECK_SECTION("模拟151 / 常量装载与边界锚点");

        // 0 用单条 addi；2048 需要 lui + addi；0x80000000 的高位补偿必须精确。
        {
            UInt32 words[8] = {};
            SizeType count = 0;
            CHECK(Rv::CompileExpression("0", 1, nullptr, 0, words, 8, count) ==
                  Rv::Rv32ExprError::None);
            CHECK(count == 2u);
            CHECK(words[0] == 0x00000293u);
            CHECK(words[1] == 0x00028513u);
        }
        {
            UInt32 words[8] = {};
            SizeType count = 0;
            const char* source = "2048";
            CHECK(Rv::CompileExpression(source, std::strlen(source), nullptr, 0, words, 8, count) ==
                  Rv::Rv32ExprError::None);
            CHECK(count == 3u);
            CHECK(words[0] == 0x000012B7u);
            CHECK(words[1] == 0x80028293u);
            CHECK(words[2] == 0x00028513u);
        }
        {
            UInt32 words[8] = {};
            SizeType count = 0;
            const char* source = "0x80000000";
            CHECK(Rv::CompileExpression(source, std::strlen(source), nullptr, 0, words, 8, count) ==
                  Rv::Rv32ExprError::None);
            CHECK(count == 3u);
            CHECK(words[0] == 0x800002B7u);
            CHECK(words[1] == 0x00028293u);
            CHECK(words[2] == 0x00028513u);
        }

        // 容量边界："1" 需要 addi + mv 两条；给 1 条应报 OutputTooSmall。
        {
            UInt32 words[4] = {};
            SizeType count = 0;
            UInt32 column = 123;
            CHECK(Rv::CompileExpression("1", 1, nullptr, 0, words, 1, count, &column) ==
                  Rv::Rv32ExprError::OutputTooSmall);
            CHECK(count == 0u);
            CHECK(column == 0u);

            CHECK(Rv::CompileExpression("1", 1, nullptr, 0, words, 2, count, &column) ==
                  Rv::Rv32ExprError::None);
            CHECK(count == 2u);
            CHECK(column == 0u);
        }

        // 空指针守卫与错误列号可选输出。
        {
            UInt32 words[4] = {};
            SizeType count = 0;
            CHECK(Rv::CompileExpression(nullptr, 0, nullptr, 0, words, 4, count) ==
                  Rv::Rv32ExprError::EmptyExpression);
            const char* source = "1";
            CHECK(Rv::CompileExpression(source, 1, nullptr, 0, nullptr, 0, count) ==
                  Rv::Rv32ExprError::OutputTooSmall);

            const char* bad = "1 +";
            CHECK(Rv::CompileExpression(bad, std::strlen(bad), nullptr, 0, words, 4, count) ==
                  Rv::Rv32ExprError::UnexpectedToken);
            CHECK(count == 0u);
        }

        // 名称函数逐值覆盖。
        CHECK(std::strcmp(Rv::Rv32ExprErrorName(Rv::Rv32ExprError::None), "None") == 0);
        CHECK(std::strcmp(Rv::Rv32ExprErrorName(Rv::Rv32ExprError::EmptyExpression),
                          "EmptyExpression") == 0);
        CHECK(std::strcmp(Rv::Rv32ExprErrorName(Rv::Rv32ExprError::BadCharacter),
                          "BadCharacter") == 0);
        CHECK(std::strcmp(Rv::Rv32ExprErrorName(Rv::Rv32ExprError::UnexpectedToken),
                          "UnexpectedToken") == 0);
        CHECK(std::strcmp(Rv::Rv32ExprErrorName(Rv::Rv32ExprError::UnbalancedParenthesis),
                          "UnbalancedParenthesis") == 0);
        CHECK(std::strcmp(Rv::Rv32ExprErrorName(Rv::Rv32ExprError::UnknownVariable),
                          "UnknownVariable") == 0);
        CHECK(std::strcmp(Rv::Rv32ExprErrorName(Rv::Rv32ExprError::TooManyVariables),
                          "TooManyVariables") == 0);
        CHECK(std::strcmp(Rv::Rv32ExprErrorName(Rv::Rv32ExprError::TooComplex), "TooComplex") == 0);
        CHECK(std::strcmp(Rv::Rv32ExprErrorName(Rv::Rv32ExprError::OutputTooSmall),
                          "OutputTooSmall") == 0);
    }
}
