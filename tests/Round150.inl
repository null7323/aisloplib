// ============================================================================
//  第 150 轮：RV32 宿主运行时 + 断点调试器（Emulation 命名空间）
//  独立 oracle：tools/round150_oracle.py 内从零实现的 ECALL 分派与
//  Continue/RunTo 停止判定，执行真值来自第 147 轮 Python 参考解释器。
//  宿主向量逐项核对错误码、返回值、退出码、输出字节与推进后的 Pc；
//  调试向量核对停止原因、陷阱原因、Pc、步数与全部 32 个寄存器，另附
//  "汇编 -> 运行 -> write/exit" 的多调用端到端用例。
// ============================================================================
void TestRound150()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    namespace Rv = ::ASL::Emulation::RiscV;

    // 1) 宿主运行时对拍
    {
        CHECK_SECTION("模拟150 / ECALL 宿主对拍");
        for (const auto& c : Rv32HostCases)
        {
            Rv::Rv32Memory memory;
            memory.Write32(0x1000u, 0x00000073u);
            for (int i = 0; i < c.MemoryCount; ++i)
            {
                memory.Write32(c.Memory[i].Address, c.Memory[i].Value);
            }

            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000u);
            cpu.SetReg(10u, c.Registers[0]);  // a0
            cpu.SetReg(11u, c.Registers[1]);  // a1
            cpu.SetReg(12u, c.Registers[2]);  // a2
            cpu.SetReg(17u, c.Registers[3]);  // a7

            Rv::Rv32Host host(0x4000u);
            Rv::Rv32HostResult result;
            const Rv::Rv32HostError error = host.Handle(cpu, result);

            CHECK(std::strcmp(Rv::Rv32HostErrorName(error), c.ExpectedError) == 0);
            CHECK(result.Error == error);
            CHECK(result.ReturnValue == c.ExpectedReturnValue);
            CHECK(result.Exited == (c.ExpectedExited != 0));
            CHECK(result.ExitCode == c.ExpectedExitCode);
            CHECK(host.OutputLength() == static_cast<SizeType>(c.ExpectedOutputLength));
            const SizeType compareLength =
                host.OutputLength() < 32u ? host.OutputLength() : static_cast<SizeType>(32);
            for (SizeType i = 0; i < compareLength; ++i)
            {
                CHECK(host.Output()[i] == c.ExpectedOutput[i]);
            }
            CHECK(cpu.Pc() == c.ExpectedPc);
        }
    }

    // 2) 宿主锚点：非 ECALL、输出清空、多调用端到端
    {
        CHECK_SECTION("模拟150 / 宿主锚点与端到端");

        // Pc 处不是 ECALL：拒绝处理，不推进 Pc、不产生输出。
        {
            Rv::Rv32Memory memory;
            memory.Write32(0x1000u, Rv::Encoder::Addi(0, 0, 0));
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000u);
            Rv::Rv32Host host;
            Rv::Rv32HostResult result;
            CHECK(host.Handle(cpu, result) == Rv::Rv32HostError::NotAtEcall);
            CHECK(cpu.Pc() == 0x1000u);
            CHECK(host.OutputLength() == 0u);
        }

        // 程序依次写两次 "AB"、再 exit(9)：输出应为 "ABAB"。
        {
            const char* source =
                "    lui a1, 0x3\n"
                "    li a2, 2\n"
                "    li a7, 1\n"
                "    li a0, 1\n"
                "    ecall\n"
                "    li a7, 1\n"
                "    ecall\n"
                "    li a7, 2\n"
                "    li a0, 9\n"
                "    ecall\n";
            UInt32 words[32] = {};
            SizeType count = 0;
            CHECK(Rv::Rv32Assembler::Assemble(source, std::strlen(source), words, 32, count) ==
                  Rv::Rv32AsmError::None);

            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000u, words, count);
            memory.Write8(0x3000u, 'A');
            memory.Write8(0x3001u, 'B');
            memory.Write8(0x3002u, 'C');
            memory.Write8(0x3003u, 'D');

            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000u);
            Rv::Rv32Host host(0x4000u);
            Rv::Rv32HostResult result;

            for (int i = 0; i < 16 && !result.Exited; ++i)
            {
                const Rv::Rv32Trap trap = cpu.Run(32);
                CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
                CHECK(host.Handle(cpu, result) == Rv::Rv32HostError::None);
            }

            CHECK(result.Exited);
            CHECK(result.ExitCode == 9u);
            CHECK(host.OutputLength() == 4u);
            CHECK(std::memcmp(host.Output(), "ABAB", 4) == 0);

            host.ClearOutput();
            CHECK(host.OutputLength() == 0u);
        }
    }

    // 3) 调试器对拍
    {
        CHECK_SECTION("模拟150 / 断点调试对拍");
        for (const auto& c : Rv32DebugCases)
        {
            UInt32 words[32] = {};
            SizeType count = 0;
            CHECK(Rv::Rv32Assembler::Assemble(c.Source, std::strlen(c.Source), words, 32, count) ==
                  Rv::Rv32AsmError::None);

            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000u, words, count);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000u);

            Rv::Rv32Debugger debugger(cpu);
            for (int i = 0; i < c.BreakpointCount; ++i)
            {
                CHECK(debugger.AddBreakpoint(c.Breakpoints[i]));
            }

            const Rv::Rv32DebugStop stop =
                (c.Mode == 0) ? debugger.Continue(c.MaxSteps)
                              : debugger.RunTo(c.RunToAddress, c.MaxSteps);

            CHECK(static_cast<int>(stop.Reason) == c.ExpectedReason);
            CHECK(stop.Trap.Pc == c.ExpectedPc);
            CHECK(static_cast<int>(stop.Trap.Reason) == c.ExpectedTrapReason);
            CHECK(stop.Steps == c.ExpectedSteps);
            for (UInt32 i = 0; i < 32u; ++i)
            {
                CHECK(cpu.Reg(i) == c.ExpectedRegisters[i]);
            }
        }
    }

    // 4) 断点表管理
    {
        CHECK_SECTION("模拟150 / 断点表管理");
        Rv::Rv32Memory memory;
        Rv::Rv32Cpu cpu(memory);
        cpu.Reset(0x1000u);
        Rv::Rv32Debugger debugger(cpu);

        CHECK(debugger.BreakpointCount() == 0u);
        CHECK(debugger.AddBreakpoint(0x1000u));
        CHECK(!debugger.AddBreakpoint(0x1000u));
        CHECK(debugger.BreakpointCount() == 1u);
        CHECK(debugger.HasBreakpoint(0x1000u));
        CHECK(!debugger.HasBreakpoint(0x1004u));

        for (UInt32 i = 1; i < Rv::Rv32Debugger::MaxBreakpoints; ++i)
        {
            CHECK(debugger.AddBreakpoint(0x1000u + i * 4u));
        }
        CHECK(debugger.BreakpointCount() == Rv::Rv32Debugger::MaxBreakpoints);
        CHECK(!debugger.AddBreakpoint(0x2000u));

        CHECK(!debugger.RemoveBreakpoint(0x2000u));
        CHECK(debugger.RemoveBreakpoint(0x1004u));
        CHECK(debugger.BreakpointCount() == Rv::Rv32Debugger::MaxBreakpoints - 1u);
        CHECK(!debugger.HasBreakpoint(0x1004u));

        CHECK(debugger.BreakpointAt(0u) != 0u);
        CHECK(debugger.BreakpointAt(Rv::Rv32Debugger::MaxBreakpoints) == 0u);

        debugger.ClearBreakpoints();
        CHECK(debugger.BreakpointCount() == 0u);
        CHECK(!debugger.HasBreakpoint(0x1000u));
    }

    // 5) 单步与运行到地址的边界行为
    {
        CHECK_SECTION("模拟150 / 单步与 RunTo 边界");

        const char* source = "addi a0, x0, 5\necall\n";
        UInt32 words[8] = {};
        SizeType count = 0;
        CHECK(Rv::Rv32Assembler::Assemble(source, std::strlen(source), words, 8, count) ==
              Rv::Rv32AsmError::None);

        Rv::Rv32Memory memory;
        memory.LoadWords(0x1000u, words, count);
        Rv::Rv32Cpu cpu(memory);
        cpu.Reset(0x1000u);
        Rv::Rv32Debugger debugger(cpu);

        const Rv::Rv32DebugStop first = debugger.Step();
        CHECK(first.Reason == Rv::Rv32DebugStopReason::None);
        CHECK(first.Steps == 1u);
        CHECK(cpu.Reg(10) == 5u);
        CHECK(cpu.Pc() == 0x1004u);

        const Rv::Rv32DebugStop second = debugger.Step();
        CHECK(second.Reason == Rv::Rv32DebugStopReason::Trap);
        CHECK(second.Steps == 0u);
        CHECK(second.Trap.Reason == Rv::Rv32TrapReason::Ecall);
        CHECK(cpu.Pc() == 0x1004u);

        // 非法指令：单步即报陷阱，且不计入步数。
        {
            Rv::Rv32Memory bad;
            bad.Write32(0x1000u, 0xFFFFFFFFu);
            Rv::Rv32Cpu badCpu(bad);
            badCpu.Reset(0x1000u);
            Rv::Rv32Debugger badDebugger(badCpu);
            const Rv::Rv32DebugStop stop = badDebugger.Step();
            CHECK(stop.Reason == Rv::Rv32DebugStopReason::Trap);
            CHECK(stop.Steps == 0u);
            CHECK(stop.Trap.Reason == Rv::Rv32TrapReason::IllegalInstruction);
        }

        // RunTo 过程中若先撞上已登记断点，应停在断点而不是目标。
        {
            const char* chain = "addi a0, x0, 1\naddi a0, a0, 1\naddi a0, a0, 1\necall\n";
            UInt32 chainWords[8] = {};
            SizeType chainCount = 0;
            CHECK(Rv::Rv32Assembler::Assemble(chain, std::strlen(chain), chainWords, 8, chainCount) ==
                  Rv::Rv32AsmError::None);

            Rv::Rv32Memory chainMemory;
            chainMemory.LoadWords(0x1000u, chainWords, chainCount);
            Rv::Rv32Cpu chainCpu(chainMemory);
            chainCpu.Reset(0x1000u);
            Rv::Rv32Debugger chainDebugger(chainCpu);
            CHECK(chainDebugger.AddBreakpoint(0x1004u));

            const Rv::Rv32DebugStop stop = chainDebugger.RunTo(0x100Cu, 0);
            CHECK(stop.Reason == Rv::Rv32DebugStopReason::Breakpoint);
            CHECK(stop.Trap.Pc == 0x1004u);
            CHECK(stop.Steps == 1u);
            CHECK(chainCpu.Reg(10) == 1u);
        }
    }
}
