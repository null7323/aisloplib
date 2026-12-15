// ============================================================================
//  第 153 轮：RV32IM 机器码窥孔优化器（Emulation 命名空间）
//  独立 oracle：tools/round153_oracle.py 内从零实现的 Python 优化器，
//  原始与优化后的程序分别交给第 147 轮参考解释器执行，比较 32 个寄存器、
//  输出游标与输出窗口；向量表逐条给出期望的优化后机器码。
//  本测试另外在 Rv32Cpu 上执行原始/优化两版，核对寄存器与输出完全一致，
//  并覆盖原地优化、空程序、空指针、容量不足、条数上限与自环跳转等边界。
// ============================================================================
void TestRound153()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    namespace Rv = ::ASL::Emulation::RiscV;

    // 1) 值向量：优化结果逐条比对 + 统计信息
    {
        CHECK_SECTION("模拟153 / 窥孔优化结果与统计");
        UInt32 output[512] = {};
        for (const auto& c : Rv32PeepholeCases)
        {
            SizeType outCount = 0;
            Rv::Rv32PeepholeStats stats;
            const Rv::Rv32PeepholeError error = Rv::Rv32PeepholeOptimizer::Optimize(
                c.Input, static_cast<SizeType>(c.InputCount), output, 512, outCount, &stats);
            CHECK(error == Rv::Rv32PeepholeError::None);
            CHECK(outCount == static_cast<SizeType>(c.ExpectedCount));
            CHECK(static_cast<int>(stats.InputInstructions) == c.InputCount);
            CHECK(static_cast<int>(stats.OutputInstructions) == c.ExpectedCount);
            CHECK(static_cast<int>(stats.MergeCount) == c.MergeCount);

            bool instructionsMatch = (outCount == static_cast<SizeType>(c.ExpectedCount));
            for (int i = 0; instructionsMatch && i < c.ExpectedCount; ++i)
            {
                if (output[i] != c.Expected[i])
                {
                    instructionsMatch = false;
                }
            }
            CHECK(instructionsMatch);
        }
    }

    // 2) 执行等价：原始与优化后的程序在 Rv32Cpu 上得到相同的寄存器与输出
    {
        CHECK_SECTION("模拟153 / 原始与优化执行等价");
        UInt32 optimized[512] = {};
        for (const auto& c : Rv32PeepholeCases)
        {
            SizeType outCount = 0;
            const Rv::Rv32PeepholeError error = Rv::Rv32PeepholeOptimizer::Optimize(
                c.Input, static_cast<SizeType>(c.InputCount), optimized, 512, outCount);
            CHECK(error == Rv::Rv32PeepholeError::None);

            Rv::Rv32Memory originalMemory;
            originalMemory.LoadWords(0x1000u, c.Input, static_cast<SizeType>(c.InputCount));
            Rv::Rv32Cpu originalCpu(originalMemory);
            originalCpu.Reset(0x1000u);
            const Rv::Rv32Trap originalTrap = originalCpu.Run(200000);

            Rv::Rv32Memory optimizedMemory;
            optimizedMemory.LoadWords(0x1000u, optimized, outCount);
            Rv::Rv32Cpu optimizedCpu(optimizedMemory);
            optimizedCpu.Reset(0x1000u);
            const Rv::Rv32Trap optimizedTrap = optimizedCpu.Run(200000);

            CHECK(originalTrap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(optimizedTrap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(originalCpu.Reg(10) == c.ExpectedExit);
            CHECK(optimizedCpu.Reg(10) == c.ExpectedExit);

            bool registersMatch = true;
            for (UInt32 index = 0; index < 32; ++index)
            {
                if (originalCpu.Reg(index) != optimizedCpu.Reg(index))
                {
                    registersMatch = false;
                    break;
                }
            }
            CHECK(registersMatch);

            bool outputsMatch = true;
            for (int i = 0; i < c.OutputCount; ++i)
            {
                const UInt32 address = 0x00020000u + 4u * static_cast<UInt32>(i);
                if (originalMemory.Read32(address) != c.Outputs[i] ||
                    optimizedMemory.Read32(address) != c.Outputs[i])
                {
                    outputsMatch = false;
                    break;
                }
            }
            CHECK(outputsMatch);

            // 输出窗口之外的影子写入也应完全一致（本组程序不写其它地址）。
            bool windowMatch = true;
            for (UInt32 i = 0; i < 16u; ++i)
            {
                const UInt32 address = 0x00020000u + 4u * i;
                if (originalMemory.Read32(address) != optimizedMemory.Read32(address))
                {
                    windowMatch = false;
                    break;
                }
            }
            CHECK(windowMatch);
        }
    }

    // 3) 原地优化：input 与 output 为同一缓冲区
    {
        CHECK_SECTION("模拟153 / 原地优化");
        UInt32 buffer[512] = {};
        for (const auto& c : Rv32PeepholeCases)
        {
            for (int i = 0; i < c.InputCount; ++i)
            {
                buffer[i] = c.Input[i];
            }
            SizeType outCount = 0;
            const Rv::Rv32PeepholeError error = Rv::Rv32PeepholeOptimizer::Optimize(
                buffer, static_cast<SizeType>(c.InputCount), buffer, 512, outCount);
            CHECK(error == Rv::Rv32PeepholeError::None);
            CHECK(outCount == static_cast<SizeType>(c.ExpectedCount));

            bool instructionsMatch = (outCount == static_cast<SizeType>(c.ExpectedCount));
            for (int i = 0; instructionsMatch && i < c.ExpectedCount; ++i)
            {
                if (buffer[i] != c.Expected[i])
                {
                    instructionsMatch = false;
                }
            }
            CHECK(instructionsMatch);
        }
    }

    // 4) 错误向量
    {
        CHECK_SECTION("模拟153 / 错误码");
        UInt32 output[16] = {};
        for (const auto& c : Rv32PeepholeErrorCases)
        {
            SizeType outCount = 99;
            const Rv::Rv32PeepholeError error = Rv::Rv32PeepholeOptimizer::Optimize(
                c.Input, static_cast<SizeType>(c.InputCount), output, 16, outCount);
            CHECK(static_cast<int>(error) == c.ExpectedError);
            CHECK(outCount == 0u);
        }
    }

    // 5) 边界与锚点
    {
        CHECK_SECTION("模拟153 / 边界与编码锚点");

        // 空程序：允许空指针，输出条数为 0。
        {
            SizeType outCount = 7;
            CHECK(Rv::Rv32PeepholeOptimizer::Optimize(nullptr, 0, nullptr, 0, outCount) ==
                  Rv::Rv32PeepholeError::None);
            CHECK(outCount == 0u);
        }

        // 空指针与容量不足。
        {
            UInt32 dummy = 0;
            SizeType outCount = 7;
            CHECK(Rv::Rv32PeepholeOptimizer::Optimize(nullptr, 1, &dummy, 1, outCount) ==
                  Rv::Rv32PeepholeError::InvalidArgument);
            CHECK(outCount == 0u);
            CHECK(Rv::Rv32PeepholeOptimizer::Optimize(&dummy, 1, nullptr, 1, outCount) ==
                  Rv::Rv32PeepholeError::InvalidArgument);
            UInt32 pair[2] = {0u, 0u};
            CHECK(Rv::Rv32PeepholeOptimizer::Optimize(pair, 2, &dummy, 1, outCount) ==
                  Rv::Rv32PeepholeError::OutputTooSmall);
        }

        // 条数上限：检查发生在读取输入之前，因此用单元素缓冲区也安全。
        {
            UInt32 dummy = 0;
            SizeType outCount = 7;
            CHECK(Rv::Rv32PeepholeOptimizer::Optimize(&dummy, 16385, &dummy, 16385, outCount) ==
                  Rv::Rv32PeepholeError::TooManyInstructions);
            CHECK(outCount == 0u);
        }

        // jal x0, 0 是自环，不是空操作；其后的直线段是死代码。
        {
            UInt32 program[4] = {Rv::Encoder::Jal(0u, 0u), Rv::Encoder::Addi(10u, 0u, 1u),
                                 Rv::Encoder::Addi(17u, 0u, 2u), Rv::Encoder::Ecall()};
            UInt32 output[4] = {};
            SizeType outCount = 0;
            CHECK(Rv::Rv32PeepholeOptimizer::Optimize(program, 4, output, 4, outCount) ==
                  Rv::Rv32PeepholeError::None);
            CHECK(outCount == 1u);
            CHECK(output[0] == Rv::Encoder::Jal(0u, 0u));
        }

        // jal x0, 4 是直落，可删除；被它标记为目标的下一指令仍保留。
        {
            UInt32 program[4] = {Rv::Encoder::Jal(0u, 4u), Rv::Encoder::Addi(10u, 0u, 1u),
                                 Rv::Encoder::Addi(17u, 0u, 2u), Rv::Encoder::Ecall()};
            UInt32 output[4] = {};
            SizeType outCount = 0;
            CHECK(Rv::Rv32PeepholeOptimizer::Optimize(program, 4, output, 4, outCount) ==
                  Rv::Rv32PeepholeError::None);
            CHECK(outCount == 3u);
            CHECK(output[0] == Rv::Encoder::Addi(10u, 0u, 1u));
        }

        // 删除空操作后，分支偏移必须重定位：8 字节 -> 4 字节。
        {
            UInt32 program[6] = {Rv::Encoder::Addi(5u, 0u, 1u), Rv::Encoder::Beq(0u, 0u, 8u),
                                 Rv::Encoder::Addi(5u, 5u, 0u), Rv::Encoder::Addi(10u, 0u, 11u),
                                 Rv::Encoder::Addi(17u, 0u, 2u), Rv::Encoder::Ecall()};
            UInt32 output[6] = {};
            SizeType outCount = 0;
            CHECK(Rv::Rv32PeepholeOptimizer::Optimize(program, 6, output, 6, outCount) ==
                  Rv::Rv32PeepholeError::None);
            CHECK(outCount == 5u);
            CHECK(output[1] == Rv::Encoder::Beq(0u, 0u, 4u));

            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000u, output, outCount);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000u);
            CHECK(cpu.Run(200000).Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(cpu.Reg(10) == 11u);
        }

        // 条件分支自环是合法程序，不是空操作，必须原样保留。
        {
            UInt32 program[1] = {Rv::Encoder::Beq(1u, 2u, 0u)};
            UInt32 output[1] = {};
            SizeType outCount = 0;
            CHECK(Rv::Rv32PeepholeOptimizer::Optimize(program, 1, output, 1, outCount) ==
                  Rv::Rv32PeepholeError::None);
            CHECK(outCount == 1u);
            CHECK(output[0] == Rv::Encoder::Beq(1u, 2u, 0u));
        }

        // 错误码名称稳定。
        CHECK(Rv::Rv32PeepholeErrorName(Rv::Rv32PeepholeError::None)[0] == 'N');
        CHECK(Rv::Rv32PeepholeErrorName(Rv::Rv32PeepholeError::InvalidArgument)[0] == 'I');
        CHECK(Rv::Rv32PeepholeErrorName(Rv::Rv32PeepholeError::TooManyInstructions)[0] == 'T');
        CHECK(Rv::Rv32PeepholeErrorName(Rv::Rv32PeepholeError::OutputTooSmall)[0] == 'O');
        CHECK(Rv::Rv32PeepholeErrorName(Rv::Rv32PeepholeError::TargetOutOfRange)[0] == 'T');
        CHECK(Rv::Rv32PeepholeErrorName(Rv::Rv32PeepholeError::UnalignedTarget)[0] == 'U');
        CHECK(Rv::Rv32PeepholeErrorName(Rv::Rv32PeepholeError::RelocationOverflow)[0] == 'R');
    }
}
