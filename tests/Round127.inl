// ============================================================================
//  第 127 轮：ARM 逆向支持（AArch64 / AArch32 / Thumb 指令解码）
//  断言的真值全部来自**手工编码实例**，其编码值来自汇编器，
//  与库内任何实现无关。
// ============================================================================
#include "../ASL/ReverseEngineering/ReverseEngineering.h"

namespace Round127Detail
{
    using ReverseEngineering::Arm32Decoder;
    using ReverseEngineering::Arm32Instruction;
    using ReverseEngineering::Arm32Opcode;
    using ReverseEngineering::Arm64Condition;
    using ReverseEngineering::Arm64Decoder;
    using ReverseEngineering::Arm64Instruction;
    using ReverseEngineering::Arm64Opcode;
    using ReverseEngineering::ArmState;

    template <typename TValue>
    using List = Collections::List<TValue>;

    // ------------------------------------------------------------------
    //  ARM64
    // ------------------------------------------------------------------

    inline void TestArm64Arithmetic()
    {
        Arm64Instruction instruction;
        // add x0, x1, #4  ->  0x91001020
        CHECK(Arm64Decoder::Decode(0x91001020u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Add);
        CHECK(instruction.Is64Bit);
        CHECK(instruction.Destination == 0);
        CHECK(instruction.Source == 1);
        CHECK(instruction.Immediate == 4);

        // sub x6, x7, #16  ->  0xD10040E6（imm12 = 0x10，编码里不能写成 0x08）
        CHECK(Arm64Decoder::Decode(0xD10040E6u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Sub);
        CHECK(instruction.Immediate == 16);
        CHECK(instruction.Destination == 6);
        CHECK(instruction.Source == 7);

        // add w4, w5, #0xff  ->  0x1103FCA4（32 位宽度）
        CHECK(Arm64Decoder::Decode(0x1103FCA4u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Add);
        CHECK(!instruction.Is64Bit);
        CHECK(instruction.Immediate == 0xFF);

        // add x2, x3, #1, lsl #12  ->  0x91400462（移位形式，立即数被左移 12）
        CHECK(Arm64Decoder::Decode(0x91400462u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Add);
        CHECK(instruction.Immediate == 0x1000);

        // add x11, x12, x13  ->  0x8B0D018B（移位寄存器形式）
        CHECK(Arm64Decoder::Decode(0x8B0D018Bu, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Add);
        CHECK(instruction.Destination == 11);
        CHECK(instruction.Source == 12);
        CHECK(instruction.Source2 == 13);
        // 位移量与类型折在 Immediate 里：量在低 8 位，类型在 bit8..9
        CHECK((instruction.Immediate & 0xFF) == 0);

        // mov x23, x24  ->  0xAA1803F7（ORR Xd, XZR, Xm）
        CHECK(Arm64Decoder::Decode(0xAA1803F7u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::MovRegister);
        CHECK(instruction.Destination == 23);
        CHECK(instruction.Source == 24);
        CHECK(instruction.Is64Bit);
    }

    inline void TestArm64MoveImmediate()
    {
        Arm64Instruction instruction;
        // movz x0, #0x1234  ->  0xD2824680
        CHECK(Arm64Decoder::Decode(0xD2824680u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Movz);
        CHECK(instruction.Destination == 0);
        CHECK((instruction.Immediate & 0xFFFF) == 0x1234);
        // 半字索引为 0
        CHECK((instruction.Immediate >> 16) == 0);

        // movz x1, #0x5678, lsl #16  ->  0xD2B8ACF1（半字索引 1）
        CHECK(Arm64Decoder::Decode(0xD2B8ACF1u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Movz);
        CHECK((instruction.Immediate >> 16) == 1);

        // movk x4, #0x1111, lsl #32  ->  0xF2C22224（半字索引 hw=2 在 bit22..21）
        CHECK(Arm64Decoder::Decode(0xF2C22224u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Movk);
        CHECK((instruction.Immediate >> 16) == 2);
        CHECK((instruction.Immediate & 0xFFFF) == 0x1111);
    }

    inline void TestArm64Memory()
    {
        Arm64Instruction instruction;
        // ldr x3, [x4, #16]  ->  0xF9400883（scale 3 = 8 字节）
        CHECK(Arm64Decoder::Decode(0xF9400883u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Load);
        CHECK(instruction.Destination == 3);
        CHECK(instruction.Source == 4);
        CHECK(instruction.Offset == 16);
        CHECK(instruction.Is64Bit);
        CHECK(!instruction.WriteBack);

        // str w14, [x15, #8]  ->  0xB90009EE（scale 2 = 4 字节）
        CHECK(Arm64Decoder::Decode(0xB90009EEu, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Store);
        CHECK(!instruction.Is64Bit);
        CHECK(instruction.Offset == 8);

        // ldrb w16, [x17, #1]  ->  0x39400630（scale 0 = 1 字节）
        CHECK(Arm64Decoder::Decode(0x39400630u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::LoadByte);
        CHECK(instruction.Offset == 1);

        // strb w18, [x19, #2]  ->  0x39000A72
        CHECK(Arm64Decoder::Decode(0x39000A72u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::StoreByte);
        CHECK(instruction.Offset == 2);

        // ldr x26, [x27, #8]!  ->  0xF8408F7A（前变址，写回）
        CHECK(Arm64Decoder::Decode(0xF8408F7Au, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Load);
        CHECK(instruction.WriteBack);
        CHECK(instruction.PreIndex);
        CHECK(instruction.Offset == 8);

        // ldr x28, [x29], #8  ->  0xF84087BC（后变址，写回但不前置）
        CHECK(Arm64Decoder::Decode(0xF84087BCu, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Load);
        CHECK(instruction.WriteBack);
        CHECK(!instruction.PreIndex);
        CHECK(instruction.Offset == 8);

        // 前变址与后变址必须可区分：把两者当成同一个会给出错误的访问地址
        Arm64Instruction preIndex;
        Arm64Instruction postIndex;
        CHECK(Arm64Decoder::Decode(0xF8408F7Au, 0x1000, preIndex));
        CHECK(Arm64Decoder::Decode(0xF84087BCu, 0x1000, postIndex));
        CHECK(preIndex.PreIndex != postIndex.PreIndex);
    }

    inline void TestArm64Branches()
    {
        Arm64Instruction instruction;
        // ret  ->  0xD65F03C0
        CHECK(Arm64Decoder::Decode(0xD65F03C0u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Return);
        CHECK(instruction.Source == 30);
        CHECK(Arm64Decoder::IsBlockTerminator(instruction, 0x1000));

        // br x10  ->  0xD61F0140
        CHECK(Arm64Decoder::Decode(0xD61F0140u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::BranchRegister);
        CHECK(instruction.Source == 10);
        CHECK(Arm64Decoder::IsBlockTerminator(instruction, 0x1000));

        // blr x11  ->  0xD63F0160（不终结基本块：还有一条返回后的后继）
        CHECK(Arm64Decoder::Decode(0xD63F0160u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::BranchLinkRegister);
        CHECK(!Arm64Decoder::IsBlockTerminator(instruction, 0x1000));

        // b .+8  ->  0x14000002：目标 = 当前 + 8 = 0x1008。
        // 0x1008 不是「下一条」（下一条是 0x1004），所以这条 b **是**基本块终结。
        // 只有目标恰为 address+4（即所谓 b .）时才是直落、不终结。
        CHECK(Arm64Decoder::Decode(0x14000002u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Branch);
        CHECK(instruction.Target == 0x1008);
        CHECK(Arm64Decoder::IsBlockTerminator(instruction, 0x1000));
        // 同一个编码在别的地址上……目标依然是 0x1008，与 0x2004 不同，仍是终结
        CHECK(Arm64Decoder::IsBlockTerminator(instruction, 0x2000));

        // b 向后跳（负偏移）必须符号扩展成更小的地址
        CHECK(Arm64Decoder::Decode(0x17FFFFFFu, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::Branch);
        CHECK(instruction.Target < 0x1000);

        // b.eq .+16  ->  0x54000080：条件码在低 4 位
        CHECK(Arm64Decoder::Decode(0x54000080u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::BranchConditional);
        CHECK(instruction.Condition == Arm64Condition::Equal);
        CHECK(instruction.Target == 0x1010);
        // 条件分支**不**终结基本块
        CHECK(!Arm64Decoder::IsBlockTerminator(instruction, 0x1000));

        // b.ne .-8  ->  0x54FFFFC1
        CHECK(Arm64Decoder::Decode(0x54FFFFC1u, 0x1000, instruction));
        CHECK(instruction.Condition == Arm64Condition::NotEqual);
        CHECK(instruction.Target == 0x0FF8);

        // cbz x4, .+8  ->  0xB4000044
        CHECK(Arm64Decoder::Decode(0xB4000044u, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::CompareBranchZero);
        CHECK(instruction.Source == 4);
        CHECK(instruction.Target == 0x1008);

        // nop  ->  0xD503201F
        CHECK(Arm64Decoder::Decode(0xD503201Fu, 0x1000, instruction));
        CHECK(instruction.Opcode == Arm64Opcode::NoOperation);
        CHECK(!Arm64Decoder::IsBlockTerminator(instruction, 0x1000));

        // 不覆盖的编码必须返回 false 而不是猜一个助记符
        CHECK(!Arm64Decoder::Decode(0xFFFFFFFFu, 0x1000, instruction));
    }

    inline void TestArm64Formatting()
    {
        Arm64Instruction instruction;
        CHECK(Arm64Decoder::Decode(0x91001020u, 0x1000, instruction));
        CHECK(Arm64Decoder::Format(instruction) == String("add x0, x1, #4"));
        CHECK(Arm64Decoder::Decode(0xD65F03C0u, 0x1000, instruction));
        CHECK(Arm64Decoder::Format(instruction) == String("ret x30"));
        CHECK(Arm64Decoder::Decode(0xD503201Fu, 0x1000, instruction));
        CHECK(Arm64Decoder::Format(instruction) == String("nop"));
        CHECK(Arm64Decoder::ConditionName(Arm64Condition::LessThan) == String("lt"));
    }

    // ------------------------------------------------------------------
    //  ARM32 / Thumb
    // ------------------------------------------------------------------

    /// <summary>把 32 位编码按小端摊成字节，供 ARM 态解码。</summary>
    inline List<Byte> LittleEndian32(UInt32 word)
    {
        List<Byte> bytes;
        for (int shift = 0; shift < 32; shift += 8)
        {
            bytes.Add(static_cast<Byte>((word >> shift) & 0xFFu));
        }
        return bytes;
    }

    /// <summary>把 16 位编码按小端摊成字节，供 Thumb 态解码。</summary>
    inline List<Byte> LittleEndian16(UInt16 halfword)
    {
        List<Byte> bytes;
        bytes.Add(static_cast<Byte>(halfword & 0xFFu));
        bytes.Add(static_cast<Byte>((halfword >> 8) & 0xFFu));
        return bytes;
    }

    inline bool DecodeArm(UInt32 word, UInt64 address, Arm32Instruction& instruction)
    {
        const List<Byte> bytes = LittleEndian32(word);
        return Arm32Decoder::Decode(Collections::Span<const Byte>(bytes.Data(), bytes.Count()),
                                    bytes.Count(), address, ArmState::Arm, instruction);
    }

    inline bool DecodeThumb(UInt16 halfword, UInt64 address, Arm32Instruction& instruction)
    {
        const List<Byte> bytes = LittleEndian16(halfword);
        return Arm32Decoder::Decode(Collections::Span<const Byte>(bytes.Data(), bytes.Count()),
                                    bytes.Count(), address, ArmState::Thumb, instruction);
    }

    inline void TestArm32Data()
    {
        Arm32Instruction instruction;
        // add r0, r1, #4  ->  0xE2810004
        CHECK(DecodeArm(0xE2810004u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Add);
        CHECK(instruction.Destination == 0);
        CHECK(instruction.Source == 1);
        CHECK(instruction.Immediate == 4);
        CHECK(instruction.Size == 4);

        // sub r4, r5, #16  ->  0xE2454010
        CHECK(DecodeArm(0xE2454010u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Sub);
        CHECK(instruction.Immediate == 16);

        // mov r6, #0x34  ->  0xE3A06034（MOV 不能被误判成 MVN）
        CHECK(DecodeArm(0xE3A06034u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Move);
        CHECK(instruction.Destination == 6);
        CHECK(instruction.Immediate == 0x34);

        // mvn r8, #0  ->  0xE3E08000
        CHECK(DecodeArm(0xE3E08000u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::MoveNot);
        CHECK(instruction.Destination == 8);

        // mov r7, #0x100  ->  0xE3A07C01（旋转立即数：imm8=1, rot=12）
        CHECK(DecodeArm(0xE3A07C01u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Move);
        CHECK(instruction.Immediate == 0x100);

        // cmp r9, #1  ->  0xE3590001
        CHECK(DecodeArm(0xE3590001u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Compare);
        CHECK(instruction.Source == 9);
        CHECK(instruction.Immediate == 1);

        // tst r10, #0x80  ->  0xE31A0080
        CHECK(DecodeArm(0xE31A0080u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Test);
        CHECK(instruction.Source == 10);
        CHECK(instruction.Immediate == 0x80);

        // movw r0, #0x1234  ->  0xE3010234
        CHECK(DecodeArm(0xE3010234u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::MoveWide);
        CHECK(instruction.Immediate == 0x1234);

        // movt r1, #0x5678  ->  0xE3451678
        CHECK(DecodeArm(0xE3451678u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::MoveTop);
        CHECK(instruction.Immediate == 0x5678);
    }

    inline void TestArm32MemoryAndStack()
    {
        Arm32Instruction instruction;
        // ldr r3, [r4, #16]  ->  0xE5943010
        CHECK(DecodeArm(0xE5943010u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Load);
        CHECK(instruction.Destination == 3);
        CHECK(instruction.Source == 4);
        CHECK(instruction.Offset == 16);

        // str r5, [r6, #24]  ->  0xE5865018
        CHECK(DecodeArm(0xE5865018u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Store);
        CHECK(instruction.Offset == 24);

        // str r0, [r1, #-4]  ->  0xE5010004（U=0 表示减）
        CHECK(DecodeArm(0xE5010004u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Store);
        CHECK(instruction.Offset == -4);

        // ldrb r7, [r8, #1]  ->  0xE5D87001
        CHECK(DecodeArm(0xE5D87001u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::LoadByte);
        CHECK(instruction.Offset == 1);

        // push {r4, r5, lr}  ->  0xE92D4030
        CHECK(DecodeArm(0xE92D4030u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Push);
        // r4 与 r5 各占一位
        CHECK((instruction.RegisterList & (1u << 4)) != 0);
        CHECK((instruction.RegisterList & (1u << 5)) != 0);

        // pop {r4, r5, pc}  ->  0xE8BD8030
        CHECK(DecodeArm(0xE8BD8030u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Pop);
        CHECK((instruction.RegisterList & (1u << 15)) != 0);
    }

    inline void TestArm32Branches()
    {
        Arm32Instruction instruction;
        // b .+8 在地址 0 处：0xEA000000 -> 目标 = 0 + 8 + 0 = 8
        CHECK(DecodeArm(0xEA000000u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Branch);
        CHECK(instruction.Target == 8);

        // bl .+12 在地址 4 处：0xEB000001 -> 目标 = 4 + 8 + 4 = 16
        CHECK(DecodeArm(0xEB000001u, 4, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::BranchLink);
        CHECK(instruction.Target == 16);

        // ARM 态的 PC 基准是「当前 + 8」：同一编码在地址 0 与 4 处的目标
        // 必须相差 4，而不是 4 之外再加一次 +8。
        Arm32Instruction atZero;
        Arm32Instruction atFour;
        CHECK(DecodeArm(0xEA000001u, 0, atZero));
        CHECK(DecodeArm(0xEA000001u, 4, atFour));
        CHECK(atFour.Target == atZero.Target + 4);

        // bx lr  ->  0xE12FFF1E
        CHECK(DecodeArm(0xE12FFF1Eu, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::BranchExchange);
        CHECK(instruction.Source == 14);
        CHECK(instruction.TargetIsThumb);

        // blx r3  ->  0xE12FFF33
        CHECK(DecodeArm(0xE12FFF33u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::BranchLinkExchange);
        CHECK(instruction.Source == 3);
    }

    inline void TestThumb()
    {
        Arm32Instruction instruction;
        // adds r0, r1, #4  ->  0x1D08（立即数形式，不是寄存器形式）
        CHECK(DecodeThumb(0x1D08u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Add);
        CHECK(instruction.Destination == 0);
        CHECK(instruction.Source == 1);
        CHECK(instruction.Immediate == 4);
        CHECK(instruction.Size == 2);

        // subs r3, r4, #3  ->  0x1EE3
        CHECK(DecodeThumb(0x1EE3u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Sub);
        CHECK(instruction.Immediate == 3);

        // adds r5, r6, r7  ->  0x19F5（寄存器形式）
        CHECK(DecodeThumb(0x19F5u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Add);
        CHECK(instruction.Destination == 5);
        CHECK(instruction.Source == 6);
        CHECK(instruction.Source2 == 7);

        // movs r4, #0x34  ->  0x2434
        CHECK(DecodeThumb(0x2434u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Move);
        CHECK(instruction.Destination == 4);
        CHECK(instruction.Immediate == 0x34);

        // ldr r3, [r4, #8]  ->  0x68A3（字访问的位移按 4 缩放：imm5=2 -> 8）
        CHECK(DecodeThumb(0x68A3u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Load);
        CHECK(instruction.Offset == 8);

        // ldrb r5, [r6, #3]  ->  0x78F5（字节访问不缩放）
        CHECK(DecodeThumb(0x78F5u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::LoadByte);
        CHECK(instruction.Offset == 3);

        // push {r4, r5, lr}  ->  0xB530：M=1 表示额外压 LR，必须置 bit14（不是 bit15）
        CHECK(DecodeThumb(0xB530u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Push);
        CHECK((instruction.RegisterList & (1u << 4)) != 0);
        CHECK((instruction.RegisterList & (1u << 5)) != 0);
        CHECK((instruction.RegisterList & (1u << 14)) != 0);
        CHECK((instruction.RegisterList & (1u << 15)) == 0);

        // pop {r4, r5, pc}  ->  0xBD30：P=1 表示额外弹出 PC，置 bit15
        CHECK(DecodeThumb(0xBD30u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Pop);
        CHECK((instruction.RegisterList & (1u << 15)) != 0);

        // cmp r0, #5  ->  0x2805
        CHECK(DecodeThumb(0x2805u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Compare);
        CHECK(instruction.Source == 0);
        CHECK(instruction.Immediate == 5);

        // bx lr  ->  0x4770
        CHECK(DecodeThumb(0x4770u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::BranchExchange);
        CHECK(instruction.Source == 14);

        // blx r3  ->  0x4798（Rm 在 bit6..3，掩码不能把它吞掉）
        CHECK(DecodeThumb(0x4798u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::BranchLinkExchange);
        CHECK(instruction.Source == 3);

        // nop  ->  0xBF00
        CHECK(DecodeThumb(0xBF00u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::NoOperation);
        CHECK(instruction.Size == 2);

        // Thumb 的无条件 B：0xE000 在地址 0 处 -> 目标 = 0 + 4 + 0 = 4
        CHECK(DecodeThumb(0xE000u, 0, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Branch);
        CHECK(instruction.Target == 4);

        // Thumb 的 PC 基准是「当前 + 4」，与 ARM 的 +8 不同。
        // 同一半字在地址 0 与 2 处的目标相差 2。
        Arm32Instruction atZero;
        Arm32Instruction atTwo;
        CHECK(DecodeThumb(0xE000u, 0, atZero));
        CHECK(DecodeThumb(0xE000u, 2, atTwo));
        CHECK(atTwo.Target == atZero.Target + 2);

        // 条件 B：0xD1FE 是 bne .-4 之类的形式，条件码在 bit11..8
        CHECK(DecodeThumb(0xD1FEu, 0x10, instruction));
        CHECK(instruction.Opcode == Arm32Opcode::Branch);
        CHECK(instruction.Condition == ReverseEngineering::Arm32Condition::NotEqual);
    }

    inline void TestDecoderRejection()
    {
        // 未知编码必须返回 false，且 Size 仍被填好，供调用方继续扫描
        Arm32Instruction instruction;
        CHECK(!DecodeArm(0xFFFFFFFFu, 0, instruction));
        CHECK(instruction.Size == 4);

        CHECK(!DecodeThumb(0xDEADu, 0, instruction));
        CHECK(instruction.Size == 2);

        // 字节不足时也必须给出合理的 Size，而不是让调用方死循环
        List<Byte> oneByte;
        oneByte.Add(0x00);
        CHECK(!Arm32Decoder::Decode(Collections::Span<const Byte>(oneByte.Data(), oneByte.Count()),
                                    1, 0, ArmState::Arm, instruction));
        CHECK(instruction.Size == 4);
        CHECK(!Arm32Decoder::Decode(Collections::Span<const Byte>(oneByte.Data(), oneByte.Count()),
                                    1, 0, ArmState::Thumb, instruction));
        CHECK(instruction.Size == 2);

        // ARM64 解码器：不覆盖的编码返回 false
        Arm64Instruction arm64;
        CHECK(!Arm64Decoder::Decode(0x00000000u, 0, arm64));
        CHECK(arm64.Opcode == Arm64Opcode::Unknown);
    }
} // namespace Round127Detail

/// <summary>
/// 第 127 轮测试入口：ARM 逆向支持 —— AArch64 定长解码（算术 / 立即数 /
/// 内存 / 分支 / 格式化）与 AArch32+Thumb 变长解码（数据处理 / 内存 /
/// 栈操作 / 分支 / 两种 PC 基准的差异）。
/// </summary>
inline void TestRound127()
{
    Round127Detail::TestArm64Arithmetic();
    Round127Detail::TestArm64MoveImmediate();
    Round127Detail::TestArm64Memory();
    Round127Detail::TestArm64Branches();
    Round127Detail::TestArm64Formatting();
    Round127Detail::TestArm32Data();
    Round127Detail::TestArm32MemoryAndStack();
    Round127Detail::TestArm32Branches();
    Round127Detail::TestThumb();
    Round127Detail::TestDecoderRejection();
}
