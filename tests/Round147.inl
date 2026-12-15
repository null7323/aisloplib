// ============================================================================
//  第 147 轮：RV32IM 指令集解释器（Emulation 命名空间）
//  独立 oracle：tools/round147_oracle.py 内的 Python RV32IM 参考解释器。
//  随机程序覆盖 ALU / M 扩展 / 访存 / 分支 / 混合 五类，逐用例比对 32 个寄存器、
//  数据区内存、停机原因、Pc 与执行步数；另有按规范手算的指令语义锚点。
//  编写期抓到的真实缺陷：OP-IMM 的 funct3 映射整体错位（把 SLLI 当成 SLTI、
//  把 ORI 当成 SLLI），随机程序在第 15 条指令就以非法指令停机才发现。
// ============================================================================
void TestRound147()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    namespace Rv = ::ASL::Emulation::RiscV;

    // 1) 随机程序对拍
    {
        CHECK_SECTION("模拟147 / RV32IM 随机程序对拍");
        for (const auto& c : Rv32Cases)
        {
            Rv::Rv32Memory memory;
            memory.LoadWords(c.StartPc, c.Instructions, static_cast<SizeType>(c.InstructionCount));
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(c.StartPc);
            for (int i = 0; i < c.InitialCount; ++i)
            {
                cpu.SetReg(static_cast<UInt32>(c.Initial[i].Index), c.Initial[i].Value);
            }

            const Rv::Rv32Trap trap = cpu.Run(c.MaxSteps);
            CHECK(static_cast<int>(trap.Reason) == c.ExpectedReason);
            CHECK(trap.Pc == c.ExpectedPc);
            CHECK(trap.Steps == c.ExpectedSteps);
            CHECK(trap.EcallNumber == c.ExpectedEcallNumber);
            for (UInt32 index = 0; index < Rv::Rv32Cpu::RegisterCount; ++index)
            {
                CHECK(cpu.Reg(index) == c.ExpectedRegs[index]);
            }
            for (int i = 0; i < c.MemoryCount; ++i)
            {
                CHECK(memory.Read32(c.Memory[i].Address) == c.Memory[i].Value);
            }
        }
    }

    // 2) 指令语义锚点
    {
        CHECK_SECTION("模拟147 / 指令语义锚点");

        // 零寄存器与 32 位回绕
        {
            const UInt32 program[] = {
                Rv::Encoder::Addi(0, 0, 5),
                Rv::Encoder::Addi(1, 0, 0xFFFFFFFFu),
                Rv::Encoder::Addi(2, 1, 1),
                Rv::Encoder::Ecall(),
            };
            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000, program, 4);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000);
            const Rv::Rv32Trap trap = cpu.Run(100);
            CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(cpu.Reg(0) == 0u);
            CHECK(cpu.Reg(1) == 0xFFFFFFFFu);
            CHECK(cpu.Reg(2) == 0u);
            CHECK(cpu.Pc() == 0x100Cu);
        }

        // 有符号/无符号比较
        {
            const UInt32 program[] = {
                Rv::Encoder::Addi(1, 0, 0xFFFFFFFFu),
                Rv::Encoder::Addi(2, 0, 1),
                Rv::Encoder::Slt(3, 1, 2),
                Rv::Encoder::Sltu(4, 1, 2),
                Rv::Encoder::Slti(5, 1, 0xFFFFFFFFu),
                Rv::Encoder::Sltiu(6, 1, 0xFFFFFFFFu),
            };
            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000, program, 6);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000);
            (void)cpu.Run(100);
            CHECK(cpu.Reg(3) == 1u);   // -1 < 1
            CHECK(cpu.Reg(4) == 0u);   // 0xFFFFFFFF < 1 为假
            CHECK(cpu.Reg(5) == 0u);   // -1 < -1 为假
            CHECK(cpu.Reg(6) == 0u);   // 0xFFFFFFFF < 0xFFFFFFFF 为假
        }

        // 移位：算术右移补符号位，逻辑右移补零，左移溢出丢弃
        {
            const UInt32 program[] = {
                Rv::Encoder::Addi(1, 0, static_cast<UInt32>(-8)),
                Rv::Encoder::Srai(2, 1, 1),
                Rv::Encoder::Srli(3, 1, 1),
                Rv::Encoder::Addi(4, 0, 1),
                Rv::Encoder::Slli(5, 4, 31),
                Rv::Encoder::Slli(6, 4, 32),   // 移位量取低 5 位 = 0，结果仍为 1
            };
            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000, program, 6);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000);
            (void)cpu.Run(100);
            CHECK(cpu.Reg(2) == 0xFFFFFFFCu);
            CHECK(cpu.Reg(3) == 0x7FFFFFFCu);
            CHECK(cpu.Reg(5) == 0x80000000u);
            CHECK(cpu.Reg(6) == 1u);
        }

        // M 扩展：符号性组合与除零语义
        {
            const UInt32 program[] = {
                Rv::Encoder::Lui(1, 0x80000),       // x1 = 0x80000000
                Rv::Encoder::Addi(2, 0, 0xFFFFFFFFu), // x2 = -1
                Rv::Encoder::Addi(3, 0, 0),
                Rv::Encoder::Mul(4, 1, 2),
                Rv::Encoder::Mulh(5, 1, 2),
                Rv::Encoder::Mulhsu(6, 1, 2),
                Rv::Encoder::Mulhu(7, 1, 2),
                Rv::Encoder::Div(8, 1, 2),   // INT_MIN / -1 溢出
                Rv::Encoder::Rem(9, 1, 2),   // 溢出余数为 0
                Rv::Encoder::Div(10, 1, 3),  // 除零得 -1
                Rv::Encoder::Rem(11, 1, 3),  // 除零得被除数
                Rv::Encoder::Divu(12, 1, 3), // 无符号除零得全 1
                Rv::Encoder::Remu(13, 1, 3), // 无符号除零得被除数
            };
            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000, program, 13);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000);
            (void)cpu.Run(100);
            CHECK(cpu.Reg(4) == 0x80000000u);
            CHECK(cpu.Reg(5) == 0u);
            CHECK(cpu.Reg(6) == 0x80000000u);
            CHECK(cpu.Reg(7) == 0x7FFFFFFFu);
            CHECK(cpu.Reg(8) == 0x80000000u);
            CHECK(cpu.Reg(9) == 0u);
            CHECK(cpu.Reg(10) == 0xFFFFFFFFu);
            CHECK(cpu.Reg(11) == 0x80000000u);
            CHECK(cpu.Reg(12) == 0xFFFFFFFFu);
            CHECK(cpu.Reg(13) == 0x80000000u);
        }

        // 访存：符号/零扩展、半字与字节的截断、非对齐访问
        {
            const UInt32 program[] = {
                Rv::Encoder::Lui(5, 8),                 // x5 = 0x8000
                Rv::Encoder::Addi(6, 0, 0x7AB),
                Rv::Encoder::Sb(6, 5, 0),
                Rv::Encoder::Lbu(7, 5, 0),
                Rv::Encoder::Lb(8, 5, 0),
                Rv::Encoder::Sh(6, 5, 2),
                Rv::Encoder::Lhu(9, 5, 2),
                Rv::Encoder::Lh(10, 5, 2),
                Rv::Encoder::Sw(6, 5, 4),
                Rv::Encoder::Lw(11, 5, 4),
                Rv::Encoder::Addi(12, 0, 0xFFFFFFFFu),
                Rv::Encoder::Sh(12, 5, 6),
                Rv::Encoder::Lh(13, 5, 6),
                Rv::Encoder::Lhu(14, 5, 6),
                Rv::Encoder::Sw(6, 5, 9),               // 非对齐写
                Rv::Encoder::Lw(15, 5, 9),
            };
            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000, program, 16);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000);
            (void)cpu.Run(100);
            CHECK(cpu.Reg(7) == 0xABu);
            CHECK(cpu.Reg(8) == 0xFFFFFFABu);
            CHECK(cpu.Reg(9) == 0x7ABu);
            CHECK(cpu.Reg(10) == 0x7ABu);
            CHECK(cpu.Reg(11) == 0x7ABu);
            CHECK(cpu.Reg(13) == 0xFFFFFFFFu);
            CHECK(cpu.Reg(14) == 0xFFFFu);
            CHECK(cpu.Reg(15) == 0x7ABu);
        }

        // 分支与跳转：只执行预期路径；JAL 链接 pc+4，JALR 清最低位
        {
            const UInt32 program[] = {
                Rv::Encoder::Lui(11, 1),             // 0x1000：x11 = 0x1000
                Rv::Encoder::Addi(1, 0, 3),          // 0x1004
                Rv::Encoder::Addi(2, 0, 3),          // 0x1008
                Rv::Encoder::Beq(1, 2, 8),           // 0x100C → 0x1014
                Rv::Encoder::Addi(3, 0, 111),        // 0x1010 跳过
                Rv::Encoder::Bne(1, 2, 8),           // 0x1014 不跳
                Rv::Encoder::Addi(4, 0, 222),        // 0x1018
                Rv::Encoder::Blt(1, 2, 8),           // 0x101C 不跳
                Rv::Encoder::Bge(1, 2, 8),           // 0x1020 → 0x1028
                Rv::Encoder::Addi(5, 0, 333),        // 0x1024 跳过
                Rv::Encoder::Bltu(1, 2, 8),          // 0x1028 不跳
                Rv::Encoder::Bgeu(1, 2, 8),          // 0x102C → 0x1034
                Rv::Encoder::Addi(6, 0, 444),        // 0x1030 跳过
                Rv::Encoder::Jal(7, 8),              // 0x1034 → 0x103C
                Rv::Encoder::Addi(8, 0, 555),        // 0x1038 跳过
                Rv::Encoder::Jalr(9, 11, 64),        // 0x103C → 0x1040
                Rv::Encoder::Ecall(),                // 0x1040
            };
            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000, program, 17);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000);
            const Rv::Rv32Trap trap = cpu.Run(100);
            CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(trap.Pc == 0x1040u);
            CHECK(cpu.Reg(3) == 0u && cpu.Reg(5) == 0u && cpu.Reg(6) == 0u);
            CHECK(cpu.Reg(8) == 0u && cpu.Reg(10) == 0u);
            CHECK(cpu.Reg(4) == 222u);
            CHECK(cpu.Reg(7) == 0x1038u);
            CHECK(cpu.Reg(9) == 0x1040u);
        }

        // 后向分支循环：1..10 求和
        {
            const UInt32 program[] = {
                Rv::Encoder::Addi(1, 0, 0),    // sum
                Rv::Encoder::Addi(2, 0, 10),   // counter
                Rv::Encoder::Add(1, 1, 2),     // 0x1008
                Rv::Encoder::Addi(2, 2, 0xFFFFFFFFu),
                Rv::Encoder::Bne(2, 0, static_cast<UInt32>(-8)),  // → 0x1008
                Rv::Encoder::Ecall(),
            };
            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000, program, 6);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000);
            const Rv::Rv32Trap trap = cpu.Run(100);
            CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(trap.Pc == 0x1014u);
            CHECK(cpu.Reg(1) == 55u);
            CHECK(cpu.Reg(2) == 0u);
        }

        // 调用/返回：JAL 建立链接、JALR 回到调用点的下一条
        {
            const UInt32 program[] = {
                Rv::Encoder::Jal(1, 12),       // 0x1000 → 0x100C，ra=0x1004
                Rv::Encoder::Addi(2, 0, 7),    // 0x1004
                Rv::Encoder::Ecall(),          // 0x1008
                Rv::Encoder::Addi(3, 0, 9),    // 0x100C
                Rv::Encoder::Jalr(0, 1, 0),    // 0x1010 → ra
            };
            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000, program, 5);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000);
            const Rv::Rv32Trap trap = cpu.Run(100);
            CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(trap.Pc == 0x1008u);
            CHECK(cpu.Reg(1) == 0x1004u);
            CHECK(cpu.Reg(2) == 7u);
            CHECK(cpu.Reg(3) == 9u);
        }

        // AUIPC 与 LUI
        {
            const UInt32 program[] = {
                Rv::Encoder::Auipc(1, 0),
                Rv::Encoder::Lui(2, 0x12345),
                Rv::Encoder::Auipc(3, 1),
            };
            Rv::Rv32Memory memory;
            memory.LoadWords(0x2000, program, 3);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x2000);
            (void)cpu.Run(10);
            CHECK(cpu.Reg(1) == 0x2000u);
            CHECK(cpu.Reg(2) == 0x12345000u);
            CHECK(cpu.Reg(3) == 0x3008u);
        }

        // ECALL / EBREAK / 非法指令
        {
            Rv::Rv32Memory memory;
            Rv::Rv32Cpu cpu(memory);
            const UInt32 ecallProgram[] = {
                Rv::Encoder::Addi(17, 0, 93),
                Rv::Encoder::Ecall(),
            };
            memory.LoadWords(0x1000, ecallProgram, 2);
            cpu.Reset(0x1000);
            Rv::Rv32Trap trap = cpu.Run(10);
            CHECK(trap.Reason == Rv::Rv32TrapReason::Ecall);
            CHECK(trap.Pc == 0x1004u);
            CHECK(trap.EcallNumber == 93u);
            CHECK(cpu.Pc() == 0x1004u);
            CHECK(cpu.Reg(17) == 93u);

            const UInt32 breakProgram[] = { Rv::Encoder::Ebreak() };
            memory.LoadWords(0x3000, breakProgram, 1);
            cpu.Reset(0x3000);
            trap = cpu.Run(10);
            CHECK(trap.Reason == Rv::Rv32TrapReason::Breakpoint);
            CHECK(trap.Pc == 0x3000u);

            const UInt32 illegalProgram[] = { 0xFFFFFFFFu };
            memory.LoadWords(0x4000, illegalProgram, 1);
            cpu.Reset(0x4000);
            trap = cpu.Run(10);
            CHECK(trap.Reason == Rv::Rv32TrapReason::IllegalInstruction);
            CHECK(trap.Instruction == 0xFFFFFFFFu);
            CHECK(cpu.Pc() == 0x4000u);

            const UInt32 zeroProgram[] = { 0x00000000u };
            memory.LoadWords(0x5000, zeroProgram, 1);
            cpu.Reset(0x5000);
            trap = cpu.Run(10);
            CHECK(trap.Reason == Rv::Rv32TrapReason::IllegalInstruction);

            // 未定义 funct3：LOAD funct3=3、STORE funct3=3、BRANCH funct3=2、JALR funct3=1
            const UInt32 badFunct3[] = {
                Rv::Encoder::I(0, 1, 3, 2, 0x03u),
                Rv::Encoder::S(0, 1, 2, 3, 0x23u),
                Rv::Encoder::B(0, 1, 2, 2, 0x63u),
                Rv::Encoder::I(0, 1, 1, 2, 0x67u),
                Rv::Encoder::I(0, 1, 0, 2, 0x73u),  // CSR 指令：本模拟器不支持
            };
            for (SizeType i = 0; i < 5; ++i)
            {
                memory.Write32(0x6000, badFunct3[i]);
                cpu.Reset(0x6000);
                trap = cpu.Run(10);
                CHECK(trap.Reason == Rv::Rv32TrapReason::IllegalInstruction);
            }
        }

        // 取指未对齐（JALR 清 bit0 后仍可能是 2 mod 4）
        {
            const UInt32 program[] = {
                Rv::Encoder::Auipc(5, 0),
                Rv::Encoder::Addi(5, 5, 4),
                Rv::Encoder::Jalr(0, 5, 2),   // 目标 0x1006
            };
            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000, program, 3);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000);
            const Rv::Rv32Trap trap = cpu.Run(10);
            CHECK(trap.Reason == Rv::Rv32TrapReason::InstructionAddressMisaligned);
            CHECK(trap.Pc == 0x1006u);

            cpu.Reset(0x1002);
            Rv::Rv32Trap direct;
            CHECK(!cpu.Step(direct));
            CHECK(direct.Reason == Rv::Rv32TrapReason::InstructionAddressMisaligned);
        }

        // 步数上限与 Pc 回绕
        {
            const UInt32 loop[] = { Rv::Encoder::Jal(0, 0) };
            Rv::Rv32Memory memory;
            memory.LoadWords(0x1000, loop, 1);
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000);
            const Rv::Rv32Trap trap = cpu.Run(1000);
            CHECK(trap.Reason == Rv::Rv32TrapReason::StepLimit);
            CHECK(trap.Steps == 1000ull);
            CHECK(cpu.Pc() == 0x1000u);
            CHECK(cpu.Steps() == 1000ull);

            memory.Write32(0xFFFFFFFCu, Rv::Encoder::Addi(1, 0, 7));
            cpu.Reset(0xFFFFFFFCu);
            const Rv::Rv32Trap wrap = cpu.Run(1);
            CHECK(wrap.Reason == Rv::Rv32TrapReason::StepLimit);
            CHECK(wrap.Steps == 1ull);
            CHECK(cpu.Pc() == 0u);
            CHECK(cpu.Reg(1) == 7u);
        }

        // Reset 语义
        {
            Rv::Rv32Memory memory;
            Rv::Rv32Cpu cpu(memory);
            cpu.Reset(0x1000);
            cpu.SetReg(1, 42);
            CHECK(cpu.Reg(1) == 42u);
            cpu.Reset(0x2000);
            CHECK(cpu.Reg(1) == 0u);
            CHECK(cpu.Pc() == 0x2000u);
            CHECK(cpu.Steps() == 0ull);
        }
    }

    // 3) 内存模型与编码器
    {
        CHECK_SECTION("模拟147 / 稀疏内存与编码器");
        Rv::Rv32Memory memory;
        CHECK(!memory.IsMapped(0x100u));
        CHECK(memory.Read32(0x100u) == 0u);
        memory.Write8(0x100u, 0x11);
        memory.Write8(0x101u, 0x22);
        memory.Write8(0x102u, 0x33);
        memory.Write8(0x103u, 0x44);
        CHECK(memory.IsMapped(0x100u));
        CHECK(memory.Read32(0x100u) == 0x44332211u);
        CHECK(memory.Read16(0x102u) == 0x4433u);
        CHECK(memory.Read8(0x103u) == 0x44u);
        memory.Write16(0x102u, 0xBBAAu);
        CHECK(memory.Read32(0x100u) == 0xBBAA2211u);
        memory.Write32(0x104u, 0xDEADBEEFu);
        CHECK(memory.Read8(0x104u) == 0xEFu);
        CHECK(memory.Read8(0x107u) == 0xDEu);

        // 跨页边界：0xFFE 处的 32 位写跨越两个 4 KiB 页
        memory.Write32(0xFFEu, 0x01020304u);
        CHECK(memory.Read8(0xFFEu) == 0x04u);
        CHECK(memory.Read8(0x1001u) == 0x01u);
        CHECK(memory.Read32(0xFFEu) == 0x01020304u);

        memory.Fill(0x200u, 0x5A, 8);
        for (UInt32 i = 0; i < 8; ++i)
        {
            CHECK(memory.Read8(0x200u + i) == 0x5Au);
        }

        const UInt8 image[] = { 1, 2, 3, 4 };
        memory.LoadImage(0x300u, image, 4);
        CHECK(memory.Read32(0x300u) == 0x04030201u);

        // 编码器锚点（按 RISC-V 规范手算）
        CHECK(Rv::Encoder::Addi(1, 0, 1) == 0x00100093u);
        CHECK(Rv::Encoder::Lui(2, 0x12345) == 0x12345137u);
        CHECK(Rv::Encoder::Add(3, 1, 2) == 0x002081B3u);
        CHECK(Rv::Encoder::Sw(3, 2, 8) == 0x00312423u);
        CHECK(Rv::Encoder::Jal(1, 0) == 0x000000EFu);
        CHECK(Rv::Encoder::Beq(1, 2, 0) == 0x00208063u);
        CHECK(Rv::Encoder::Srai(1, 2, 3) == 0x40315093u);
        CHECK(Rv::Encoder::Lw(5, 6, static_cast<UInt32>(-4)) == 0xFFC32283u);
        CHECK(Rv::Encoder::Ecall() == 0x00000073u);
        CHECK(Rv::Encoder::Ebreak() == 0x00100073u);
    }
}
