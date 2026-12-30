#pragma once

// ============================================================================
//  ASL/Scripting/X64Assembler.h
//  轻量 x86-64 机器码发射器（JIT 代码生成的前端）
//
//  定位
//  --------------------------------------------------------------------------
//  不依赖任何汇编器 / LLVM，只做「字节序列 + 符号标签 + 重定位」：
//    * 指令覆盖局部 JIT 必需的一层：整数搬运/算术/位运算/比较、内存
//      读写（基址 + 变址 * 比例 + 位移）、条件跳转、调用与返回；
//    * 标签支持前向/后向跳转，BindLabel 时回填 32 位相对位移；
//    * 提供 X64Abi 查询参数寄存器与调用约定常量；
//    * 生成结果交给 JitCode 复制进可执行内存并执行。
//
//  约定
//  --------------------------------------------------------------------------
//  * 寄存器编号 0..15 与硬件一致；8 位操作一律指低字节（al..r15b），
//    不支持 ah/ch/dh/bh（选择低字节时按需自动补 REX 前缀）。
//  * 立即数：64 位算术指令只接受可符号扩展的 32 位立即数，超出范围时
//    标记 Failed()；需要完整 64 位常量请用 MovImm64 或先装入寄存器。
//  * 变址寄存器不能是 Rsp；比例只接受 1/2/4/8。
//  * 调用绝对地址（CallAbsolute / JumpAbsolute）借用 R11 作为暂存
//    （Windows x64 与 System V AMD64 均把 R11 列为易失寄存器）。
//  * 所有编码错误都会置 Failed() 并使后续操作成为空操作，不会写出
//    越界或未定义指令；调用方在编译完成后检查 Failed()。
// ============================================================================

#include "../Core/Types.h"

#include <cstdint>
#include <initializer_list>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>x86-64 通用寄存器（编号与硬件一致，0..15）。</summary>
    enum class X64Register : UInt8
    {
        /// <summary>RAX，累加器 / 返回值，易失。</summary>
        Rax = 0,
        /// <summary>RCX，Windows 第一个参数，易失。</summary>
        Rcx = 1,
        /// <summary>RDX，第二/第三个参数，易失。</summary>
        Rdx = 2,
        /// <summary>RBX，被调用者保存。</summary>
        Rbx = 3,
        /// <summary>RSP，栈指针。</summary>
        Rsp = 4,
        /// <summary>RBP，帧指针（被调用者保存）。</summary>
        Rbp = 5,
        /// <summary>RSI，源变址（被调用者保存，System V 第二参数）。</summary>
        Rsi = 6,
        /// <summary>RDI，目的变址（被调用者保存，System V 第一参数）。</summary>
        Rdi = 7,
        /// <summary>R8，参数 / 通用寄存器，易失。</summary>
        R8 = 8,
        /// <summary>R9，参数 / 通用寄存器，易失。</summary>
        R9 = 9,
        /// <summary>R10，通用暂存，易失。</summary>
        R10 = 10,
        /// <summary>R11，JIT 绝对调用暂存，易失。</summary>
        R11 = 11,
        /// <summary>R12，被调用者保存。</summary>
        R12 = 12,
        /// <summary>R13，被调用者保存。</summary>
        R13 = 13,
        /// <summary>R14，被调用者保存。</summary>
        R14 = 14,
        /// <summary>R15，被调用者保存。</summary>
        R15 = 15,
    };

    /// <summary>x86-64 SSE 寄存器（XMM0..XMM15，编号与硬件一致）。</summary>
    enum class X64XmmRegister : UInt8
    {
        /// <summary>XMM0，浮点参数 / 返回与暂存。</summary>
        Xmm0 = 0,
        /// <summary>XMM1，浮点参数 / 暂存。</summary>
        Xmm1 = 1,
        /// <summary>XMM2，暂存。</summary>
        Xmm2 = 2,
        /// <summary>XMM3，暂存 / 浮点参数。</summary>
        Xmm3 = 3,
        /// <summary>XMM4，暂存 / 浮点参数。</summary>
        Xmm4 = 4,
        /// <summary>XMM5，暂存 / 浮点参数。</summary>
        Xmm5 = 5,
        /// <summary>XMM6，Windows x64 下为非易失寄存器。</summary>
        Xmm6 = 6,
        /// <summary>XMM7，Windows x64 下为非易失寄存器。</summary>
        Xmm7 = 7,
        /// <summary>XMM8，Windows x64 下为非易失寄存器。</summary>
        Xmm8 = 8,
        /// <summary>XMM9，Windows x64 下为非易失寄存器。</summary>
        Xmm9 = 9,
        /// <summary>XMM10，Windows x64 下为非易失寄存器。</summary>
        Xmm10 = 10,
        /// <summary>XMM11，Windows x64 下为非易失寄存器。</summary>
        Xmm11 = 11,
        /// <summary>XMM12，Windows x64 下为非易失寄存器。</summary>
        Xmm12 = 12,
        /// <summary>XMM13，Windows x64 下为非易失寄存器。</summary>
        Xmm13 = 13,
        /// <summary>XMM14，Windows x64 下为非易失寄存器。</summary>
        Xmm14 = 14,
        /// <summary>XMM15，Windows x64 下为非易失寄存器。</summary>
        Xmm15 = 15,
    };

    /// <summary>操作数宽度（决定前缀、REX.W 与立即数宽度）。</summary>
    enum class X64Width : UInt8
    {
        /// <summary>8 位。</summary>
        Byte = 8,
        /// <summary>16 位。</summary>
        Word = 16,
        /// <summary>32 位。</summary>
        Dword = 32,
        /// <summary>64 位。</summary>
        Qword = 64,
    };

    /// <summary>条件跳转条件码（低 4 位与 x86 编码一致）。</summary>
    enum class X64Condition : UInt8
    {
        /// <summary>溢出（OF=1）。</summary>
        Overflow = 0x0,
        /// <summary>未溢出（OF=0）。</summary>
        NoOverflow = 0x1,
        /// <summary>无符号小于（CF=1）。</summary>
        Below = 0x2,
        /// <summary>无符号大于等于（CF=0）。</summary>
        AboveOrEqual = 0x3,
        /// <summary>相等（ZF=1）。</summary>
        Equal = 0x4,
        /// <summary>不相等（ZF=0）。</summary>
        NotEqual = 0x5,
        /// <summary>无符号小于等于（CF=1 或 ZF=1）。</summary>
        BelowOrEqual = 0x6,
        /// <summary>无符号大于（CF=0 且 ZF=0）。</summary>
        Above = 0x7,
        /// <summary>符号位为 1（SF=1）。</summary>
        Sign = 0x8,
        /// <summary>符号位为 0（SF=0）。</summary>
        NotSign = 0x9,
        /// <summary>奇偶为偶（PF=1）。</summary>
        Parity = 0xA,
        /// <summary>奇偶为奇（PF=0）。</summary>
        NotParity = 0xB,
        /// <summary>有符号小于（SF != OF）。</summary>
        Less = 0xC,
        /// <summary>有符号大于等于（SF == OF）。</summary>
        GreaterOrEqual = 0xD,
        /// <summary>有符号小于等于（ZF=1 或 SF != OF）。</summary>
        LessOrEqual = 0xE,
        /// <summary>有符号大于（ZF=0 且 SF == OF）。</summary>
        Greater = 0xF,
    };

    /// <summary>移位 / 循环移位操作（对应 ModRM 的 /digit 字段）。</summary>
    enum class X64Shift : UInt8
    {
        /// <summary>循环左移（ROL）。</summary>
        RotateLeft = 0,
        /// <summary>循环右移（ROR）。</summary>
        RotateRight = 1,
        /// <summary>逻辑左移（SHL）。</summary>
        ShiftLeft = 4,
        /// <summary>逻辑右移（SHR）。</summary>
        ShiftRight = 5,
        /// <summary>算术右移（SAR）。</summary>
        ArithmeticShiftRight = 7,
    };

    /// <summary>内存操作数：[Base + Index * Scale + Displacement]。</summary>
    struct X64Memory final
    {
        /// <summary>基址寄存器。</summary>
        X64Register Base = X64Register::Rax;
        /// <summary>变址寄存器（仅 HasIndex 为 true 时使用）。</summary>
        X64Register Index = X64Register::Rax;
        /// <summary>是否启用变址寄存器。</summary>
        bool HasIndex = false;
        /// <summary>变址比例，只接受 1 / 2 / 4 / 8。</summary>
        UInt8 Scale = 1;
        /// <summary>有符号 32 位位移。</summary>
        Int32 Displacement = 0;

        /// <summary>构造 [base + displacement]。</summary>
        /// <param name="base">基址寄存器。</param>
        /// <param name="displacement">位移。</param>
        /// <returns>内存操作数。</returns>
        [[nodiscard]] static X64Memory At(X64Register base, Int32 displacement = 0) noexcept
        {
            X64Memory memory;
            memory.Base = base;
            memory.Displacement = displacement;
            return memory;
        }

        /// <summary>构造 [base + index * scale + displacement]。</summary>
        /// <param name="base">基址寄存器。</param>
        /// <param name="index">变址寄存器（不能是 Rsp）。</param>
        /// <param name="scale">比例（1 / 2 / 4 / 8）。</param>
        /// <param name="displacement">位移。</param>
        /// <returns>内存操作数。</returns>
        [[nodiscard]] static X64Memory Indexed(X64Register base, X64Register index,
                                               UInt8 scale = 1,
                                               Int32 displacement = 0) noexcept
        {
            X64Memory memory;
            memory.Base = base;
            memory.Index = index;
            memory.HasIndex = true;
            memory.Scale = scale;
            memory.Displacement = displacement;
            return memory;
        }
    };

    /// <summary>
    /// x86-64 机器码发射器：直接向内部字节缓冲写入指令，支持标签与重定位。
    /// </summary>
    /// <remarks>
    /// 使用流程：CreateLabel 建立目标标签，按需发射指令，BindLabel 绑定当前
    /// 偏移并回填所有已发射跳转；最终检查 Failed() 与 HasUnboundLabels()，
    /// 再交给 JitCode::FromAssembler 复制到可执行内存。
    /// </remarks>
    class X64Assembler final
    {
    public:
        /// <summary>构造空的发射器。</summary>
        X64Assembler() = default;

        /// <summary>已生成的机器码字节序列。</summary>
        /// <returns>字节向量引用。</returns>
        [[nodiscard]] const std::vector<UInt8>& Code() const noexcept
        {
            return code_;
        }

        /// <summary>机器码起始地址。</summary>
        /// <returns>字节指针；空时指向内部空缓冲。</returns>
        [[nodiscard]] const UInt8* Data() const noexcept
        {
            return code_.data();
        }

        /// <summary>已生成的字节数。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            return code_.size();
        }

        /// <summary>是否发生过编码错误（非法寄存器、溢出、非法操作数等）。</summary>
        /// <returns>出错时为 true。</returns>
        [[nodiscard]] bool Failed() const noexcept
        {
            return failed_;
        }

        /// <summary>是否仍有未绑定或已失效的标签引用。</summary>
        /// <returns>存在未解析标签时为 true。</returns>
        [[nodiscard]] bool HasUnboundLabels() const noexcept
        {
            for (Int32 offset : labels_)
            {
                if (offset < 0)
                {
                    return true;
                }
            }
            return !fixups_.empty();
        }

        /// <summary>预留字节容量。</summary>
        /// <param name="bytes">期望容量。</param>
        void Reserve(SizeType bytes)
        {
            code_.reserve(bytes);
        }

        /// <summary>清空代码、标签与错误状态。</summary>
        void Clear() noexcept
        {
            code_.clear();
            fixups_.clear();
            labels_.clear();
            failed_ = false;
        }

        /// <summary>创建一个新标签（初始未绑定）。</summary>
        /// <returns>标签编号。</returns>
        [[nodiscard]] SizeType CreateLabel()
        {
            labels_.push_back(-1);
            return labels_.size() - 1;
        }

        /// <summary>把标签绑定到当前代码偏移，并回填此前发出的跳转。</summary>
        /// <param name="label">CreateLabel 返回的编号。</param>
        /// <returns>成功时为 true；重复绑定、越界或位移溢出返回 false。</returns>
        [[nodiscard]] bool BindLabel(SizeType label)
        {
            if (label >= labels_.size() || labels_[label] >= 0)
            {
                failed_ = true;
                return false;
            }
            if (code_.size() > 0x7FFFFFFFu)
            {
                failed_ = true;
                return false;
            }
            labels_[label] = static_cast<Int32>(code_.size());
            bool ok = true;
            for (SizeType index = 0; index < fixups_.size();)
            {
                if (fixups_[index].Label == label)
                {
                    const Int64 target = static_cast<Int64>(labels_[label]);
                    const Int64 next = static_cast<Int64>(fixups_[index].DisplacementOffset) + 4;
                    const Int64 relative = target - next;
                    if (relative < -2147483648LL || relative > 2147483647LL ||
                        !Patch32(fixups_[index].DisplacementOffset,
                                 static_cast<UInt32>(static_cast<Int32>(relative))))
                    {
                        failed_ = true;
                        ok = false;
                    }
                    fixups_.erase(fixups_.begin() + static_cast<std::ptrdiff_t>(index));
                    continue;
                }
                ++index;
            }
            return ok;
        }

        /// <summary>判断标签是否已绑定。</summary>
        /// <param name="label">标签编号。</param>
        /// <returns>已绑定时为 true。</returns>
        [[nodiscard]] bool IsLabelBound(SizeType label) const noexcept
        {
            return label < labels_.size() && labels_[label] >= 0;
        }

        /// <summary>寄存器到寄存器传送（MOV）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Mov(X64Register destination, X64Register source,
                 X64Width width = X64Width::Qword)
        {
            if (!IsValidRegister(destination) || !IsValidRegister(source))
            {
                Fail();
                return;
            }
            const bool byte = width == X64Width::Byte;
            EmitLegacyPrefix(width);
            EmitRex(width == X64Width::Qword, IsHigh(source), false, IsHigh(destination),
                    byte && (NeedsByteRex(destination) || NeedsByteRex(source)));
            Emit8(byte ? 0x88 : 0x89);
            EmitModRmReg(Low3(source), destination);
        }

        /// <summary>从内存装载到寄存器（MOV r, r/m）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">内存操作数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Mov(X64Register destination, const X64Memory& source,
                 X64Width width = X64Width::Qword)
        {
            if (!IsValidRegister(destination))
            {
                Fail();
                return;
            }
            const UInt8 opcode = width == X64Width::Byte ? 0x8A : 0x8B;
            EmitMemoryInstruction(&opcode, 1, Low3(destination), IsHigh(destination),
                                  width == X64Width::Byte && NeedsByteRex(destination),
                                  source, width);
        }

        /// <summary>把寄存器写入内存（MOV r/m, r）。</summary>
        /// <param name="destination">内存操作数。</param>
        /// <param name="source">源寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Mov(const X64Memory& destination, X64Register source,
                 X64Width width = X64Width::Qword)
        {
            if (!IsValidRegister(source))
            {
                Fail();
                return;
            }
            const UInt8 opcode = width == X64Width::Byte ? 0x88 : 0x89;
            EmitMemoryInstruction(&opcode, 1, Low3(source), IsHigh(source),
                                  width == X64Width::Byte && NeedsByteRex(source),
                                  destination, width);
        }

        /// <summary>把有符号立即数装入寄存器（MOV r, imm）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="immediate">立即数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        /// <remarks>64 位宽度优先使用符号扩展的 imm32（7 字节），超出范围改用 imm64。</remarks>
        void MovImm(X64Register destination, Int64 immediate,
                    X64Width width = X64Width::Qword)
        {
            if (!IsValidRegister(destination))
            {
                Fail();
                return;
            }
            switch (width)
            {
                case X64Width::Byte:
                    if (!FitsImm8Raw(immediate)) { Fail(); return; }
                    EmitRex(false, false, false, IsHigh(destination), NeedsByteRex(destination));
                    Emit8(static_cast<UInt8>(0xB0 + Low3(destination)));
                    Emit8(static_cast<UInt8>(immediate & 0xFF));
                    return;
                case X64Width::Word:
                    if (!FitsImm16Raw(immediate)) { Fail(); return; }
                    EmitLegacyPrefix(width);
                    EmitRex(false, false, false, IsHigh(destination), false);
                    Emit8(static_cast<UInt8>(0xB8 + Low3(destination)));
                    Emit16(static_cast<UInt16>(immediate & 0xFFFF));
                    return;
                case X64Width::Dword:
                    if (!FitsImm32Raw(immediate)) { Fail(); return; }
                    EmitRex(false, false, false, IsHigh(destination), false);
                    Emit8(static_cast<UInt8>(0xB8 + Low3(destination)));
                    Emit32(static_cast<UInt32>(immediate));
                    return;
                case X64Width::Qword:
                    if (FitsInt32(immediate))
                    {
                        EmitRex(true, false, false, IsHigh(destination), false);
                        Emit8(0xC7);
                        EmitModRmReg(0, destination);
                        Emit32(static_cast<UInt32>(static_cast<Int32>(immediate)));
                    }
                    else
                    {
                        EmitRex(true, false, false, IsHigh(destination), false);
                        Emit8(static_cast<UInt8>(0xB8 + Low3(destination)));
                        Emit64(static_cast<UInt64>(immediate));
                    }
                    return;
                default:
                    Fail();
                    return;
            }
        }

        /// <summary>把完整的 64 位立即数装入寄存器（REX.W + B8+rd + imm64）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="immediate">64 位无符号立即数。</param>
        void MovImm64(X64Register destination, UInt64 immediate)
        {
            if (!IsValidRegister(destination))
            {
                Fail();
                return;
            }
            EmitRex(true, false, false, IsHigh(destination), false);
            Emit8(static_cast<UInt8>(0xB8 + Low3(destination)));
            Emit64(immediate);
        }

        /// <summary>把立即数写入内存（MOV r/m, imm）。</summary>
        /// <param name="destination">内存操作数。</param>
        /// <param name="immediate">立即数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void MovImm(const X64Memory& destination, Int64 immediate,
                    X64Width width = X64Width::Qword)
        {
            switch (width)
            {
                case X64Width::Byte:
                    if (!FitsImm8Raw(immediate)) { Fail(); return; }
                    break;
                case X64Width::Word:
                    if (!FitsImm16Raw(immediate)) { Fail(); return; }
                    break;
                case X64Width::Dword:
                    if (!FitsImm32Raw(immediate)) { Fail(); return; }
                    break;
                case X64Width::Qword:
                    if (!FitsInt32(immediate)) { Fail(); return; }
                    break;
                default:
                    Fail();
                    return;
            }
            const UInt8 opcode = width == X64Width::Byte ? 0xC6 : 0xC7;
            EmitMemoryInstruction(&opcode, 1, 0, false, false, destination, width);
            switch (width)
            {
                case X64Width::Byte:
                    Emit8(static_cast<UInt8>(immediate & 0xFF));
                    break;
                case X64Width::Word:
                    Emit16(static_cast<UInt16>(immediate & 0xFFFF));
                    break;
                case X64Width::Dword:
                case X64Width::Qword:
                default:
                    Emit32(static_cast<UInt32>(immediate));
                    break;
            }
        }

        /// <summary>加法：dest += src。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Add(X64Register destination, X64Register source,
                 X64Width width = X64Width::Qword)
        {
            EmitAluRegister(0x00, destination, source, width);
        }

        /// <summary>减法：dest -= src。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Sub(X64Register destination, X64Register source,
                 X64Width width = X64Width::Qword)
        {
            EmitAluRegister(0x28, destination, source, width);
        }

        /// <summary>按位与：dest &amp;= src。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void And(X64Register destination, X64Register source,
                 X64Width width = X64Width::Qword)
        {
            EmitAluRegister(0x20, destination, source, width);
        }

        /// <summary>按位或：dest |= src。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Or(X64Register destination, X64Register source,
                X64Width width = X64Width::Qword)
        {
            EmitAluRegister(0x08, destination, source, width);
        }

        /// <summary>按位异或：dest ^= src。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Xor(X64Register destination, X64Register source,
                 X64Width width = X64Width::Qword)
        {
            EmitAluRegister(0x30, destination, source, width);
        }

        /// <summary>比较：按 dest - src 设置标志位。</summary>
        /// <param name="destination">被比较寄存器。</param>
        /// <param name="source">比较基准寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Cmp(X64Register destination, X64Register source,
                 X64Width width = X64Width::Qword)
        {
            EmitAluRegister(0x38, destination, source, width);
        }

        /// <summary>从内存取操作数做加法：dest += source。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Add(X64Register destination, const X64Memory& source,
                 X64Width width = X64Width::Qword)
        {
            EmitAluRegisterMemory(0x00, destination, source, width);
        }

        /// <summary>从内存取操作数做减法：dest -= source。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Sub(X64Register destination, const X64Memory& source,
                 X64Width width = X64Width::Qword)
        {
            EmitAluRegisterMemory(0x28, destination, source, width);
        }

        /// <summary>从内存取操作数做按位与：dest &amp;= source。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void And(X64Register destination, const X64Memory& source,
                 X64Width width = X64Width::Qword)
        {
            EmitAluRegisterMemory(0x20, destination, source, width);
        }

        /// <summary>从内存取操作数做按位或：dest |= source。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Or(X64Register destination, const X64Memory& source,
                X64Width width = X64Width::Qword)
        {
            EmitAluRegisterMemory(0x08, destination, source, width);
        }

        /// <summary>从内存取操作数做按位异或：dest ^= source。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Xor(X64Register destination, const X64Memory& source,
                 X64Width width = X64Width::Qword)
        {
            EmitAluRegisterMemory(0x30, destination, source, width);
        }

        /// <summary>把内存操作数与寄存器比较：按 dest - source 设置标志位。</summary>
        /// <param name="destination">被比较寄存器。</param>
        /// <param name="source">比较基准内存操作数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Cmp(X64Register destination, const X64Memory& source,
                 X64Width width = X64Width::Qword)
        {
            EmitAluRegisterMemory(0x38, destination, source, width);
        }

        /// <summary>加立即数：dest += immediate。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="immediate">立即数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void AddImm(X64Register destination, Int64 immediate,
                    X64Width width = X64Width::Qword)
        {
            EmitAluImmediate(0, destination, immediate, width);
        }

        /// <summary>减立即数：dest -= immediate。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="immediate">立即数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void SubImm(X64Register destination, Int64 immediate,
                    X64Width width = X64Width::Qword)
        {
            EmitAluImmediate(5, destination, immediate, width);
        }

        /// <summary>按位与立即数：dest &amp;= immediate。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="immediate">立即数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void AndImm(X64Register destination, Int64 immediate,
                    X64Width width = X64Width::Qword)
        {
            EmitAluImmediate(4, destination, immediate, width);
        }

        /// <summary>按位或立即数：dest |= immediate。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="immediate">立即数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void OrImm(X64Register destination, Int64 immediate,
                   X64Width width = X64Width::Qword)
        {
            EmitAluImmediate(1, destination, immediate, width);
        }

        /// <summary>按位异或立即数：dest ^= immediate。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="immediate">立即数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void XorImm(X64Register destination, Int64 immediate,
                    X64Width width = X64Width::Qword)
        {
            EmitAluImmediate(6, destination, immediate, width);
        }

        /// <summary>比较立即数：按 dest - immediate 设置标志位。</summary>
        /// <param name="destination">被比较寄存器。</param>
        /// <param name="immediate">比较基准立即数。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void CmpImm(X64Register destination, Int64 immediate,
                    X64Width width = X64Width::Qword)
        {
            EmitAluImmediate(7, destination, immediate, width);
        }

        /// <summary>位测试：按 dest &amp; src 设置标志位。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">测试掩码寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Test(X64Register destination, X64Register source,
                  X64Width width = X64Width::Qword)
        {
            if (!IsValidRegister(destination) || !IsValidRegister(source))
            {
                Fail();
                return;
            }
            const bool byte = width == X64Width::Byte;
            EmitLegacyPrefix(width);
            EmitRex(width == X64Width::Qword, IsHigh(source), false, IsHigh(destination),
                    byte && (NeedsByteRex(destination) || NeedsByteRex(source)));
            Emit8(byte ? 0x84 : 0x85);
            EmitModRmReg(Low3(source), destination);
        }

        /// <summary>位测试立即数：按 dest &amp; immediate 设置标志位。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="immediate">测试掩码。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void TestImm(X64Register destination, Int64 immediate,
                     X64Width width = X64Width::Qword)
        {
            if (!IsValidRegister(destination) || !FitsImmediateForTest(immediate, width))
            {
                Fail();
                return;
            }
            const bool byte = width == X64Width::Byte;
            EmitLegacyPrefix(width);
            EmitRex(width == X64Width::Qword, false, false, IsHigh(destination),
                    byte && NeedsByteRex(destination));
            Emit8(byte ? 0xF6 : 0xF7);
            EmitModRmReg(0, destination);
            EmitWidthImmediate(immediate, width);
        }

        /// <summary>有符号乘法：dest *= src（低半部分）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        /// <param name="width">操作宽度（16/32/64），默认 64 位。</param>
        void Imul(X64Register destination, X64Register source,
                  X64Width width = X64Width::Qword)
        {
            if (!IsValidRegister(destination) || !IsValidRegister(source) ||
                width == X64Width::Byte)
            {
                Fail();
                return;
            }
            EmitLegacyPrefix(width);
            EmitRex(width == X64Width::Qword, IsHigh(destination), false, IsHigh(source),
                    false);
            Emit8(0x0F);
            Emit8(0xAF);
            EmitModRmReg(Low3(destination), source);
        }

        /// <summary>乘立即数：dest = src * immediate。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        /// <param name="immediate">乘数。</param>
        /// <param name="width">操作宽度（16/32/64），默认 64 位。</param>
        void ImulImm(X64Register destination, X64Register source, Int64 immediate,
                     X64Width width = X64Width::Qword)
        {
            if (!IsValidRegister(destination) || !IsValidRegister(source) ||
                width == X64Width::Byte || !FitsImmediateForAlu(immediate, width))
            {
                Fail();
                return;
            }
            EmitLegacyPrefix(width);
            EmitRex(width == X64Width::Qword, IsHigh(destination), false, IsHigh(source),
                    false);
            Emit8(0x69);
            EmitModRmReg(Low3(destination), source);
            switch (width)
            {
                case X64Width::Word:
                    Emit16(static_cast<UInt16>(immediate & 0xFFFF));
                    break;
                default:
                    Emit32(static_cast<UInt32>(immediate));
                    break;
            }
        }

        /// <summary>取负：dest = -dest。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Neg(X64Register destination, X64Width width = X64Width::Qword)
        {
            EmitUnaryF7(3, destination, width);
        }

        /// <summary>按位取反：dest = ~dest。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Not(X64Register destination, X64Width width = X64Width::Qword)
        {
            EmitUnaryF7(2, destination, width);
        }

        /// <summary>自增：dest += 1。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Inc(X64Register destination, X64Width width = X64Width::Qword)
        {
            EmitUnaryFF(0, destination, width);
        }

        /// <summary>自减：dest -= 1。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Dec(X64Register destination, X64Width width = X64Width::Qword)
        {
            EmitUnaryFF(1, destination, width);
        }

        /// <summary>无符号除法（DIV r/m8|16|32|64）：RDX:RAX 除以 source，商在 RAX、余数在 RDX。</summary>
        /// <param name="source">除数寄存器。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Div(X64Register source, X64Width width = X64Width::Qword)
        {
            if (!IsValidRegister(source) || width == X64Width::Byte)
            {
                Fail();
                return;
            }
            EmitLegacyPrefix(width);
            EmitRex(width == X64Width::Qword, false, false, IsHigh(source), false);
            Emit8(0xF7);
            EmitModRmReg(6, source);
        }

        /// <summary>移位 / 循环移位（立即数计数）。</summary>
        /// <param name="shift">移位种类。</param>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="count">移位位数（0 不发射任何字节，超过 63 取低 6 位语义由硬件决定）。</param>
        /// <param name="width">操作宽度，默认 64 位。</param>
        void Shift(X64Shift shift, X64Register destination, UInt8 count,
                   X64Width width = X64Width::Qword)
        {
            if (!IsValidRegister(destination))
            {
                Fail();
                return;
            }
            if (count == 0)
            {
                return;
            }
            const bool byte = width == X64Width::Byte;
            EmitLegacyPrefix(width);
            EmitRex(width == X64Width::Qword, false, false, IsHigh(destination),
                    byte && NeedsByteRex(destination));
            if (count == 1)
            {
                Emit8(byte ? 0xD0 : 0xD1);
                EmitModRmReg(static_cast<UInt8>(shift), destination);
            }
            else
            {
                Emit8(byte ? 0xC0 : 0xC1);
                EmitModRmReg(static_cast<UInt8>(shift), destination);
                Emit8(count);
            }
        }

        /// <summary>取有效地址：dest = source 的地址（LEA）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">内存操作数。</param>
        /// <param name="width">地址宽度（32 或 64），默认 64 位。</param>
        void Lea(X64Register destination, const X64Memory& source,
                 X64Width width = X64Width::Qword)
        {
            if (!IsValidRegister(destination) ||
                (width != X64Width::Dword && width != X64Width::Qword))
            {
                Fail();
                return;
            }
            const UInt8 opcode = 0x8D;
            EmitMemoryInstruction(&opcode, 1, Low3(destination), IsHigh(destination), false,
                                  source, width);
        }

        /// <summary>压栈（64 位）。</summary>
        /// <param name="reg">寄存器。</param>
        void Push(X64Register reg)
        {
            if (!IsValidRegister(reg))
            {
                Fail();
                return;
            }
            if (IsHigh(reg))
            {
                Emit8(0x41);
            }
            Emit8(static_cast<UInt8>(0x50 + Low3(reg)));
        }

        /// <summary>出栈（64 位）。</summary>
        /// <param name="reg">寄存器。</param>
        void Pop(X64Register reg)
        {
            if (!IsValidRegister(reg))
            {
                Fail();
                return;
            }
            if (IsHigh(reg))
            {
                Emit8(0x41);
            }
            Emit8(static_cast<UInt8>(0x58 + Low3(reg)));
        }

        /// <summary>间接调用寄存器指向的地址（CALL r64）。</summary>
        /// <param name="target">目标寄存器。</param>
        void Call(X64Register target)
        {
            if (!IsValidRegister(target))
            {
                Fail();
                return;
            }
            EmitRex(false, false, false, IsHigh(target), false);
            Emit8(0xFF);
            Emit8(static_cast<UInt8>(0xC0 | (2 << 3) | Low3(target)));
        }

        /// <summary>间接跳转寄存器指向的地址（JMP r64）。</summary>
        /// <param name="target">目标寄存器。</param>
        void Jmp(X64Register target)
        {
            if (!IsValidRegister(target))
            {
                Fail();
                return;
            }
            EmitRex(false, false, false, IsHigh(target), false);
            Emit8(0xFF);
            Emit8(static_cast<UInt8>(0xC0 | (4 << 3) | Low3(target)));
        }

        /// <summary>调用任意绝对地址：MOV R11, target; CALL R11。</summary>
        /// <param name="target">目标函数地址。</param>
        /// <remarks>R11 被用作暂存，调用方不应让 R11 承载跨调用的活跃值。</remarks>
        void CallAbsolute(const void* target)
        {
            if (target == nullptr)
            {
                Fail();
                return;
            }
            MovImm64(X64Register::R11,
                     static_cast<UInt64>(reinterpret_cast<NativeUnsignedInteger>(target)));
            Call(X64Register::R11);
        }

        /// <summary>跳转到任意绝对地址：MOV R11, target; JMP R11。</summary>
        /// <param name="target">目标地址。</param>
        /// <remarks>R11 被用作暂存。</remarks>
        void JumpAbsolute(const void* target)
        {
            if (target == nullptr)
            {
                Fail();
                return;
            }
            MovImm64(X64Register::R11,
                     static_cast<UInt64>(reinterpret_cast<NativeUnsignedInteger>(target)));
            Jmp(X64Register::R11);
        }

        /// <summary>标量双精度传送：XMM 到 XMM（MOVSD）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        void Movsd(X64XmmRegister destination, X64XmmRegister source)
        {
            if (!IsValidXmm(destination) || !IsValidXmm(source))
            {
                Fail();
                return;
            }
            EmitXmmRegReg(0xF2, 0x10, destination, source);
        }

        /// <summary>从内存装载标量双精度到 XMM（MOVSD xmm, m64）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">内存操作数（8 字节双精度）。</param>
        void Movsd(X64XmmRegister destination, const X64Memory& source)
        {
            if (!IsValidXmm(destination))
            {
                Fail();
                return;
            }
            EmitXmmMemory(0xF2, 0x10, destination, source);
        }

        /// <summary>把 XMM 中的标量双精度写入内存（MOVSD m64, xmm）。</summary>
        /// <param name="destination">内存操作数（8 字节双精度）。</param>
        /// <param name="source">源寄存器。</param>
        void Movsd(const X64Memory& destination, X64XmmRegister source)
        {
            if (!IsValidXmm(source))
            {
                Fail();
                return;
            }
            EmitXmmMemory(0xF2, 0x11, source, destination);
        }

        /// <summary>标量双精度加法：dest += source（ADDSD）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        void Addsd(X64XmmRegister destination, X64XmmRegister source)
        {
            EmitXmmArithmetic(0x58, destination, source);
        }

        /// <summary>标量双精度减法：dest -= source（SUBSD）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        void Subsd(X64XmmRegister destination, X64XmmRegister source)
        {
            EmitXmmArithmetic(0x5C, destination, source);
        }

        /// <summary>标量双精度乘法：dest *= source（MULSD）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        void Mulsd(X64XmmRegister destination, X64XmmRegister source)
        {
            EmitXmmArithmetic(0x59, destination, source);
        }

        /// <summary>标量双精度除法：dest /= source（DIVSD）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        void Divsd(X64XmmRegister destination, X64XmmRegister source)
        {
            EmitXmmArithmetic(0x5E, destination, source);
        }

        /// <summary>标量双精度无序比较并设置标志位（UCOMISD left, right）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <remarks>
        /// 结果按 left - right 设置 ZF/PF/CF：小于时 CF=1，相等时 ZF=1，
        /// 任一操作数为 NaN 时 ZF=PF=CF=1（unordered）。条件跳转请结合
        /// Parity 判断 NaN，或使用 JIT 比较辅助逻辑。
        /// </remarks>
        void Ucomisd(X64XmmRegister left, X64XmmRegister right)
        {
            if (!IsValidXmm(left) || !IsValidXmm(right))
            {
                Fail();
                return;
            }
            EmitXmmRegReg(0x66, 0x2E, left, right);
        }

        /// <summary>标量双精度按位异或（XORPD）：常用于取反符号位或清零。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        void Xorpd(X64XmmRegister destination, X64XmmRegister source)
        {
            if (!IsValidXmm(destination) || !IsValidXmm(source))
            {
                Fail();
                return;
            }
            EmitXmmRegReg(0x66, 0x57, destination, source);
        }

        /// <summary>标量双精度按向零取整截断为 64 位整数（CVTTSD2SI r64, xmm）。</summary>
        /// <param name="destination">目标通用寄存器。</param>
        /// <param name="source">源 XMM 寄存器。</param>
        void Cvttsd2si(X64Register destination, X64XmmRegister source)
        {
            if (!IsValidRegister(destination) || !IsValidXmm(source))
            {
                Fail();
                return;
            }
            Emit8(0xF2);
            EmitRex(true, IsHigh(destination), false, IsHighXmm(source), false);
            Emit8(0x0F);
            Emit8(0x2C);
            Emit8(static_cast<UInt8>(0xC0 | (Low3(destination) << 3) | Low3Xmm(source)));
        }

        /// <summary>64 位整数转换为标量双精度（CVTSI2SD xmm, r64）。</summary>
        /// <param name="destination">目标 XMM 寄存器。</param>
        /// <param name="source">源通用寄存器。</param>
        void Cvtsi2sd(X64XmmRegister destination, X64Register source)
        {
            if (!IsValidXmm(destination) || !IsValidRegister(source))
            {
                Fail();
                return;
            }
            Emit8(0xF2);
            EmitRex(true, IsHighXmm(destination), false, IsHigh(source), false);
            Emit8(0x0F);
            Emit8(0x2A);
            Emit8(static_cast<UInt8>(0xC0 | (Low3Xmm(destination) << 3) | Low3(source)));
        }

        /// <summary>标量双精度加法（SSE2 内存源）：dest += m64。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数。</param>
        void Addsd(X64XmmRegister destination, const X64Memory& source)
        {
            EmitXmmMemoryArithmetic(0x58, destination, source);
        }

        /// <summary>标量双精度减法（SSE2 内存源）：dest -= m64。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数。</param>
        void Subsd(X64XmmRegister destination, const X64Memory& source)
        {
            EmitXmmMemoryArithmetic(0x5C, destination, source);
        }

        /// <summary>标量双精度乘法（SSE2 内存源）：dest *= m64。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数。</param>
        void Mulsd(X64XmmRegister destination, const X64Memory& source)
        {
            EmitXmmMemoryArithmetic(0x59, destination, source);
        }

        /// <summary>标量双精度除法（SSE2 内存源）：dest /= m64。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数。</param>
        void Divsd(X64XmmRegister destination, const X64Memory& source)
        {
            EmitXmmMemoryArithmetic(0x5E, destination, source);
        }

        /// <summary>标量双精度比较（SSE2 内存源）：UCOMISD left, m64。</summary>
        /// <param name="left">左操作数寄存器。</param>
        /// <param name="right">右操作数内存。</param>
        void Ucomisd(X64XmmRegister left, const X64Memory& right)
        {
            if (!IsValidXmm(left))
            {
                Fail();
                return;
            }
            EmitXmmMemory(0x66, 0x2E, left, right);
        }

        /// <summary>按位异或（SSE2 m128 源）：用于符号位翻转（低 64 位有效）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数（16 字节可读）。</param>
        void Xorpd(X64XmmRegister destination, const X64Memory& source)
        {
            if (!IsValidXmm(destination))
            {
                Fail();
                return;
            }
            EmitXmmMemory(0x66, 0x57, destination, source);
        }

        // ---- AVX / AVX2 VEX 编码（3 操作数标量双精度，运行期检测通过后使用） ----

        /// <summary>AVX 标量双精度装载：VEX.LIG.F2.0F 10 /r（vmovsd xmm, m64）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数。</param>
        void Vmovsd(X64XmmRegister destination, const X64Memory& source)
        {
            if (!IsValidXmm(destination))
            {
                Fail();
                return;
            }
            EmitVexMemory(3, destination, X64XmmRegister::Xmm0, 0x10, source);
        }

        /// <summary>AVX 标量双精度写回：VEX.LIG.F2.0F 11 /r（vmovsd m64, xmm）。</summary>
        /// <param name="destination">目标内存操作数。</param>
        /// <param name="source">源寄存器。</param>
        void Vmovsd(const X64Memory& destination, X64XmmRegister source)
        {
            if (!IsValidXmm(source))
            {
                Fail();
                return;
            }
            EmitVexMemory(3, source, X64XmmRegister::Xmm0, 0x11, destination);
        }

        /// <summary>AVX 寄存器复制：VEX.128.66.0F 28 /r（vmovapd xmm, xmm）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        void Vmovapd(X64XmmRegister destination, X64XmmRegister source)
        {
            if (!IsValidXmm(destination) || !IsValidXmm(source))
            {
                Fail();
                return;
            }
            EmitVexRegReg(1, destination, X64XmmRegister::Xmm0, source, 0x28);
        }

        /// <summary>AVX 标量双精度加法：dest = src1 + src2（vaddsd）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source1">第一源寄存器。</param>
        /// <param name="source2">第二源寄存器。</param>
        void Vaddsd(X64XmmRegister destination, X64XmmRegister source1, X64XmmRegister source2)
        {
            EmitVexArithmeticReg(0x58, destination, source1, source2);
        }

        /// <summary>AVX 标量双精度加法（内存源）：dest = src1 + m64。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source1">第一源寄存器。</param>
        /// <param name="source2">第二源内存操作数。</param>
        void Vaddsd(X64XmmRegister destination, X64XmmRegister source1, const X64Memory& source2)
        {
            EmitVexArithmeticMem(0x58, destination, source1, source2);
        }

        /// <summary>AVX 标量双精度减法：dest = src1 - src2（vsubsd）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source1">第一源寄存器。</param>
        /// <param name="source2">第二源寄存器。</param>
        void Vsubsd(X64XmmRegister destination, X64XmmRegister source1, X64XmmRegister source2)
        {
            EmitVexArithmeticReg(0x5C, destination, source1, source2);
        }

        /// <summary>AVX 标量双精度减法（内存源）：dest = src1 - m64。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source1">第一源寄存器。</param>
        /// <param name="source2">第二源内存操作数。</param>
        void Vsubsd(X64XmmRegister destination, X64XmmRegister source1, const X64Memory& source2)
        {
            EmitVexArithmeticMem(0x5C, destination, source1, source2);
        }

        /// <summary>AVX 标量双精度乘法：dest = src1 * src2（vmulsd）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source1">第一源寄存器。</param>
        /// <param name="source2">第二源寄存器。</param>
        void Vmulsd(X64XmmRegister destination, X64XmmRegister source1, X64XmmRegister source2)
        {
            EmitVexArithmeticReg(0x59, destination, source1, source2);
        }

        /// <summary>AVX 标量双精度乘法（内存源）：dest = src1 * m64。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source1">第一源寄存器。</param>
        /// <param name="source2">第二源内存操作数。</param>
        void Vmulsd(X64XmmRegister destination, X64XmmRegister source1, const X64Memory& source2)
        {
            EmitVexArithmeticMem(0x59, destination, source1, source2);
        }

        /// <summary>AVX 标量双精度除法：dest = src1 / src2（vdivsd）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source1">第一源寄存器。</param>
        /// <param name="source2">第二源寄存器。</param>
        void Vdivsd(X64XmmRegister destination, X64XmmRegister source1, X64XmmRegister source2)
        {
            EmitVexArithmeticReg(0x5E, destination, source1, source2);
        }

        /// <summary>AVX 标量双精度除法（内存源）：dest = src1 / m64。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source1">第一源寄存器。</param>
        /// <param name="source2">第二源内存操作数。</param>
        void Vdivsd(X64XmmRegister destination, X64XmmRegister source1, const X64Memory& source2)
        {
            EmitVexArithmeticMem(0x5E, destination, source1, source2);
        }

        /// <summary>AVX 标量双精度无序比较：VUCOMISD left, right。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        void Vucomisd(X64XmmRegister left, X64XmmRegister right)
        {
            if (!IsValidXmm(left) || !IsValidXmm(right))
            {
                Fail();
                return;
            }
            EmitVexRegReg(1, left, X64XmmRegister::Xmm0, right, 0x2E);
        }

        /// <summary>AVX 标量双精度无序比较（内存源）：VUCOMISD left, m64。</summary>
        /// <param name="left">左操作数寄存器。</param>
        /// <param name="right">右操作数内存。</param>
        void Vucomisd(X64XmmRegister left, const X64Memory& right)
        {
            if (!IsValidXmm(left))
            {
                Fail();
                return;
            }
            EmitVexMemory(1, left, X64XmmRegister::Xmm0, 0x2E, right);
        }

        /// <summary>AVX 128 位按位异或：dest = src1 ^ src2（vxorpd）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source1">第一源寄存器。</param>
        /// <param name="source2">第二源寄存器。</param>
        void Vxorpd(X64XmmRegister destination, X64XmmRegister source1, X64XmmRegister source2)
        {
            if (!IsValidXmm(destination) || !IsValidXmm(source1) || !IsValidXmm(source2))
            {
                Fail();
                return;
            }
            EmitVexRegReg(1, destination, source1, source2, 0x57);
        }

        /// <summary>AVX 128 位按位异或（内存源）：dest = src1 ^ m128（符号位翻转）。</summary>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source1">第一源寄存器。</param>
        /// <param name="source2">第二源内存操作数（16 字节可读）。</param>
        void Vxorpd(X64XmmRegister destination, X64XmmRegister source1, const X64Memory& source2)
        {
            if (!IsValidXmm(destination) || !IsValidXmm(source1))
            {
                Fail();
                return;
            }
            EmitVexMemory(1, destination, source1, 0x57, source2);
        }

        /// <summary>返回（RET）。</summary>
        void Ret()
        {
            Emit8(0xC3);
        }

        /// <summary>单字节空操作（NOP）。</summary>
        void Nop()
        {
            Emit8(0x90);
        }

        /// <summary>调试断点（INT3）。</summary>
        void Trap()
        {
            Emit8(0xCC);
        }

        /// <summary>无条件跳转到标签（rel32）。</summary>
        /// <param name="label">目标标签。</param>
        void Jump(SizeType label)
        {
            Emit8(0xE9);
            EmitJumpDisplacement(label);
        }

        /// <summary>条件跳转到标签（rel32）。</summary>
        /// <param name="condition">条件码。</param>
        /// <param name="label">目标标签。</param>
        void JumpIf(X64Condition condition, SizeType label)
        {
            if (static_cast<UInt8>(condition) > 0x0F)
            {
                Fail();
                return;
            }
            Emit8(0x0F);
            Emit8(static_cast<UInt8>(0x80 + static_cast<UInt8>(condition)));
            EmitJumpDisplacement(label);
        }

    private:
        /// <summary>待回填的 rel32 跳转。</summary>
        struct Fixup final
        {
            /// <summary>rel32 字段在代码缓冲中的偏移。</summary>
            SizeType DisplacementOffset = 0;
            /// <summary>目标标签编号。</summary>
            SizeType Label = 0;
        };

        /// <summary>机器码字节缓冲。</summary>
        std::vector<UInt8> code_;
        /// <summary>尚未解析的前向跳转。</summary>
        std::vector<Fixup> fixups_;
        /// <summary>标签偏移（-1 表示尚未绑定）。</summary>
        std::vector<Int32> labels_;
        /// <summary>是否发生编码错误。</summary>
        bool failed_ = false;

        /// <summary>记录一次编码错误（后续指令不再写出）。</summary>
        void Fail() noexcept
        {
            failed_ = true;
        }

        /// <summary>检查寄存器编号是否在 0..15。</summary>
        /// <param name="reg">寄存器。</param>
        /// <returns>合法时为 true。</returns>
        [[nodiscard]] static bool IsValidRegister(X64Register reg) noexcept
        {
            return static_cast<UInt8>(reg) < 16u;
        }

        /// <summary>取寄存器编号低 3 位。</summary>
        /// <param name="reg">寄存器。</param>
        /// <returns>低 3 位。</returns>
        [[nodiscard]] static UInt8 Low3(X64Register reg) noexcept
        {
            return static_cast<UInt8>(static_cast<UInt8>(reg) & 7u);
        }

        /// <summary>判断是否需要 REX.B / REX.R 高位扩展。</summary>
        /// <param name="reg">寄存器。</param>
        /// <returns>编号大于等于 8 时为 true。</returns>
        [[nodiscard]] static bool IsHigh(X64Register reg) noexcept
        {
            return static_cast<UInt8>(reg) >= 8u;
        }

        /// <summary>8 位操作是否必须带 REX 前缀（spl/bpl/sil/dil 与 ah..bh 的区分）。</summary>
        /// <param name="reg">寄存器。</param>
        /// <returns>编号 4..7 时为 true。</returns>
        [[nodiscard]] static bool NeedsByteRex(X64Register reg) noexcept
        {
            const UInt8 value = static_cast<UInt8>(reg);
            return value >= 4u && value <= 7u;
        }

        /// <summary>判断有符号值是否落在 8 位有符号范围内。</summary>
        /// <param name="value">值。</param>
        /// <returns>落在 [-128, 127] 时为 true。</returns>
        [[nodiscard]] static bool FitsInt8(Int64 value) noexcept
        {
            return value >= -128 && value <= 127;
        }

        /// <summary>判断值是否可无损编码为 8 位立即数。</summary>
        /// <param name="value">值。</param>
        /// <returns>落在 [-128, 255] 时为 true。</returns>
        [[nodiscard]] static bool FitsImm8Raw(Int64 value) noexcept
        {
            return value >= -128 && value <= 255;
        }

        /// <summary>判断值是否可无损编码为 16 位立即数。</summary>
        /// <param name="value">值。</param>
        /// <returns>落在 [-32768, 65535] 时为 true。</returns>
        [[nodiscard]] static bool FitsImm16Raw(Int64 value) noexcept
        {
            return value >= -32768 && value <= 65535;
        }

        /// <summary>判断有符号值是否落在 32 位有符号范围内。</summary>
        /// <param name="value">值。</param>
        /// <returns>落在 [-2147483648, 2147483647] 时为 true。</returns>
        [[nodiscard]] static bool FitsInt32(Int64 value) noexcept
        {
            return value >= -2147483648LL && value <= 2147483647LL;
        }

        /// <summary>判断值是否可无损编码为 32 位立即数。</summary>
        /// <param name="value">值。</param>
        /// <returns>落在 [-2147483648, 4294967295] 时为 true。</returns>
        [[nodiscard]] static bool FitsImm32Raw(Int64 value) noexcept
        {
            return value >= -2147483648LL && value <= 4294967295LL;
        }

        /// <summary>判断 ALU 立即数在指定宽度下是否可编码。</summary>
        /// <param name="value">值。</param>
        /// <param name="width">操作宽度。</param>
        /// <returns>可编码时为 true。</returns>
        [[nodiscard]] static bool FitsImmediateForAlu(Int64 value, X64Width width) noexcept
        {
            switch (width)
            {
                case X64Width::Byte:  return FitsImm8Raw(value);
                case X64Width::Word:  return FitsImm16Raw(value);
                case X64Width::Dword: return FitsImm32Raw(value);
                case X64Width::Qword: return FitsInt32(value);
                default:              return false;
            }
        }

        /// <summary>判断 TEST 立即数在指定宽度下是否可编码。</summary>
        /// <param name="value">值。</param>
        /// <param name="width">操作宽度。</param>
        /// <returns>可编码时为 true。</returns>
        [[nodiscard]] static bool FitsImmediateForTest(Int64 value, X64Width width) noexcept
        {
            return FitsImmediateForAlu(value, width);
        }

        /// <summary>写出 8 位字节。</summary>
        /// <param name="value">字节值。</param>
        void Emit8(UInt8 value)
        {
            code_.push_back(value);
        }

        /// <summary>按小端写出 16 位值。</summary>
        /// <param name="value">值。</param>
        void Emit16(UInt16 value)
        {
            Emit8(static_cast<UInt8>(value & 0xFF));
            Emit8(static_cast<UInt8>((value >> 8) & 0xFF));
        }

        /// <summary>按小端写出 32 位值。</summary>
        /// <param name="value">值。</param>
        void Emit32(UInt32 value)
        {
            Emit8(static_cast<UInt8>(value & 0xFF));
            Emit8(static_cast<UInt8>((value >> 8) & 0xFF));
            Emit8(static_cast<UInt8>((value >> 16) & 0xFF));
            Emit8(static_cast<UInt8>((value >> 24) & 0xFF));
        }

        /// <summary>按小端写出 64 位值。</summary>
        /// <param name="value">值。</param>
        void Emit64(UInt64 value)
        {
            Emit32(static_cast<UInt32>(value & 0xFFFFFFFFu));
            Emit32(static_cast<UInt32>((value >> 32) & 0xFFFFFFFFu));
        }

        /// <summary>写出 0x66 操作数宽度前缀（仅 Word）。</summary>
        /// <param name="width">操作宽度。</param>
        void EmitLegacyPrefix(X64Width width)
        {
            if (width == X64Width::Word)
            {
                Emit8(0x66);
            }
        }

        /// <summary>按需写出 REX 前缀。</summary>
        /// <param name="w">是否置 REX.W。</param>
        /// <param name="r">是否置 REX.R。</param>
        /// <param name="x">是否置 REX.X。</param>
        /// <param name="b">是否置 REX.B。</param>
        /// <param name="force">强制写出 0x40（8 位低字节寄存器需要）。</param>
        void EmitRex(bool w, bool r, bool x, bool b, bool force)
        {
            if (!w && !r && !x && !b && !force)
            {
                return;
            }
            UInt8 rex = 0x40;
            if (w) { rex |= 0x08; }
            if (r) { rex |= 0x04; }
            if (x) { rex |= 0x02; }
            if (b) { rex |= 0x01; }
            Emit8(rex);
        }

        /// <summary>写出 mod=11 的 ModRM 字节。</summary>
        /// <param name="regField">ModRM.reg 字段（3 位）。</param>
        /// <param name="rm">目标寄存器。</param>
        void EmitModRmReg(UInt8 regField, X64Register rm)
        {
            Emit8(static_cast<UInt8>(0xC0 | ((regField & 7u) << 3) | Low3(rm)));
        }

        /// <summary>检查并规范化内存操作数。</summary>
        /// <param name="memory">内存操作数。</param>
        /// <param name="xBit">输出：是否需要 REX.X。</param>
        /// <param name="bBit">输出：是否需要 REX.B。</param>
        /// <returns>合法时为 true。</returns>
        [[nodiscard]] static bool PrepareMemory(const X64Memory& memory, bool& xBit,
                                                bool& bBit) noexcept
        {
            if (!IsValidRegister(memory.Base))
            {
                return false;
            }
            if (memory.HasIndex)
            {
                if (!IsValidRegister(memory.Index) || memory.Index == X64Register::Rsp)
                {
                    return false;
                }
                if (memory.Scale != 1 && memory.Scale != 2 && memory.Scale != 4 &&
                    memory.Scale != 8)
                {
                    return false;
                }
            }
            xBit = memory.HasIndex && IsHigh(memory.Index);
            bBit = IsHigh(memory.Base);
            return true;
        }

        /// <summary>写出 ModRM + 可选 SIB + 位移。</summary>
        /// <param name="regField">ModRM.reg 字段（3 位）。</param>
        /// <param name="memory">内存操作数。</param>
        void EmitModRmMemory(UInt8 regField, const X64Memory& memory)
        {
            const UInt8 baseLow = Low3(memory.Base);
            const bool needSib = memory.HasIndex || baseLow == 4u;
            const UInt8 rm = needSib ? 4u : baseLow;
            UInt8 mod = 0;
            if (memory.Displacement == 0 && baseLow != 5u)
            {
                mod = 0;
            }
            else if (memory.Displacement >= -128 && memory.Displacement <= 127)
            {
                mod = 1;
            }
            else
            {
                mod = 2;
            }
            Emit8(static_cast<UInt8>((mod << 6) | ((regField & 7u) << 3) | rm));
            if (needSib)
            {
                UInt8 scaleBits = 0;
                if (memory.HasIndex)
                {
                    switch (memory.Scale)
                    {
                        case 2: scaleBits = 1; break;
                        case 4: scaleBits = 2; break;
                        case 8: scaleBits = 3; break;
                        default: scaleBits = 0; break;
                    }
                }
                const UInt8 indexField =
                    memory.HasIndex ? Low3(memory.Index) : static_cast<UInt8>(4u);
                Emit8(static_cast<UInt8>((scaleBits << 6) | (indexField << 3) | baseLow));
            }
            if (mod == 1)
            {
                Emit8(static_cast<UInt8>(static_cast<Int8>(memory.Displacement)));
            }
            else if (mod == 2)
            {
                Emit32(static_cast<UInt32>(memory.Displacement));
            }
        }

        /// <summary>检查 XMM 寄存器编号是否在 0..15。</summary>
        /// <param name="reg">寄存器。</param>
        /// <returns>合法时为 true。</returns>
        [[nodiscard]] static bool IsValidXmm(X64XmmRegister reg) noexcept
        {
            return static_cast<UInt8>(reg) < 16u;
        }

        /// <summary>取 XMM 寄存器编号低 3 位。</summary>
        /// <param name="reg">寄存器。</param>
        /// <returns>低 3 位。</returns>
        [[nodiscard]] static UInt8 Low3Xmm(X64XmmRegister reg) noexcept
        {
            return static_cast<UInt8>(static_cast<UInt8>(reg) & 7u);
        }

        /// <summary>判断 XMM 寄存器是否需要 REX 高位扩展。</summary>
        /// <param name="reg">寄存器。</param>
        /// <returns>编号大于等于 8 时为 true。</returns>
        [[nodiscard]] static bool IsHighXmm(X64XmmRegister reg) noexcept
        {
            return static_cast<UInt8>(reg) >= 8u;
        }

        /// <summary>发射 XMM 寄存器-寄存器指令：前缀 + REX + 0F opcode + ModRM。</summary>
        /// <param name="prefix">强制前缀（F2 / 66）。</param>
        /// <param name="opcode">0F 后的操作码字节。</param>
        /// <param name="reg">ModRM.reg 字段寄存器。</param>
        /// <param name="rm">ModRM.rm 字段寄存器。</param>
        void EmitXmmRegReg(UInt8 prefix, UInt8 opcode, X64XmmRegister reg, X64XmmRegister rm)
        {
            Emit8(prefix);
            EmitRex(false, IsHighXmm(reg), false, IsHighXmm(rm), false);
            Emit8(0x0F);
            Emit8(opcode);
            Emit8(static_cast<UInt8>(0xC0 | (Low3Xmm(reg) << 3) | Low3Xmm(rm)));
        }

        /// <summary>发射 XMM 与内存操作数的指令：前缀 + REX + 0F opcode + ModRM/SIB/位移。</summary>
        /// <param name="prefix">强制前缀（F2 / 66）。</param>
        /// <param name="opcode">0F 后的操作码字节。</param>
        /// <param name="reg">ModRM.reg 字段寄存器。</param>
        /// <param name="memory">内存操作数。</param>
        void EmitXmmMemory(UInt8 prefix, UInt8 opcode, X64XmmRegister reg,
                           const X64Memory& memory)
        {
            bool xBit = false;
            bool bBit = false;
            if (!PrepareMemory(memory, xBit, bBit))
            {
                Fail();
                return;
            }
            Emit8(prefix);
            EmitRex(false, IsHighXmm(reg), xBit, bBit, false);
            Emit8(0x0F);
            Emit8(opcode);
            EmitModRmMemory(Low3Xmm(reg), memory);
        }

        /// <summary>发射标量双精度算术指令（F2 0F opcode /r）。</summary>
        /// <param name="opcode">算术操作码。</param>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        void EmitXmmArithmetic(UInt8 opcode, X64XmmRegister destination,
                               X64XmmRegister source)
        {
            if (!IsValidXmm(destination) || !IsValidXmm(source))
            {
                Fail();
                return;
            }
            EmitXmmRegReg(0xF2, opcode, destination, source);
        }

        /// <summary>发射 SSE 标量双精度算术（内存源）。</summary>
        /// <param name="opcode">算术操作码。</param>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数。</param>
        void EmitXmmMemoryArithmetic(UInt8 opcode, X64XmmRegister destination,
                                     const X64Memory& source)
        {
            if (!IsValidXmm(destination))
            {
                Fail();
                return;
            }
            EmitXmmMemory(0xF2, opcode, destination, source);
        }

        /// <summary>发射 3 字节 VEX 前缀（map=0F）。</summary>
        /// <param name="pp">强制前缀：1=66，3=F2。</param>
        /// <param name="regHigh">ModRM.reg 寄存器是否使用高位（Xmm8..15）。</param>
        /// <param name="xBit">SIB.index 是否使用高位。</param>
        /// <param name="bBit">rm（寄存器或基址）是否使用高位。</param>
        /// <param name="vvvv">VEX.vvvv 逻辑源寄存器（编码时取反；保留位传 Xmm0 得编码 1111）。</param>
        /// <param name="opcode">0F 后的操作码。</param>
        void EmitVex3(UInt8 pp, bool regHigh, bool xBit, bool bBit,
                      X64XmmRegister vvvv, UInt8 opcode)
        {
            const UInt8 byte1 = static_cast<UInt8>((regHigh ? 0u : 0x80u) |
                                                   (xBit ? 0u : 0x40u) |
                                                   (bBit ? 0u : 0x20u) | 0x01u);
            const UInt8 invertedSource =
                static_cast<UInt8>((~static_cast<UInt8>(vvvv)) & 0x0Fu);
            const UInt8 byte2 = static_cast<UInt8>((invertedSource << 3) | (pp & 0x03u));
            Emit8(0xC4);
            Emit8(byte1);
            Emit8(byte2);
            Emit8(opcode);
        }

        /// <summary>发射 VEX 寄存器-寄存器指令。</summary>
        /// <param name="pp">强制前缀：1=66，3=F2。</param>
        /// <param name="reg">ModRM.reg 字段寄存器。</param>
        /// <param name="vvvv">VEX.vvvv 源寄存器（保留位传 Xmm0）。</param>
        /// <param name="rm">ModRM.rm 字段寄存器。</param>
        /// <param name="opcode">0F 后的操作码。</param>
        void EmitVexRegReg(UInt8 pp, X64XmmRegister reg, X64XmmRegister vvvv,
                           X64XmmRegister rm, UInt8 opcode)
        {
            if (!IsValidXmm(reg) || !IsValidXmm(vvvv) || !IsValidXmm(rm))
            {
                Fail();
                return;
            }
            EmitVex3(pp, IsHighXmm(reg), false, IsHighXmm(rm), vvvv, opcode);
            Emit8(static_cast<UInt8>(0xC0 | (Low3Xmm(reg) << 3) | Low3Xmm(rm)));
        }

        /// <summary>发射 VEX 寄存器-内存指令。</summary>
        /// <param name="pp">强制前缀：1=66，3=F2。</param>
        /// <param name="reg">ModRM.reg 字段寄存器。</param>
        /// <param name="vvvv">VEX.vvvv 源寄存器（保留位传 Xmm0）。</param>
        /// <param name="opcode">0F 后的操作码。</param>
        /// <param name="memory">内存操作数。</param>
        void EmitVexMemory(UInt8 pp, X64XmmRegister reg, X64XmmRegister vvvv,
                           UInt8 opcode, const X64Memory& memory)
        {
            bool xBit = false;
            bool bBit = false;
            if (!IsValidXmm(reg) || !IsValidXmm(vvvv) || !PrepareMemory(memory, xBit, bBit))
            {
                Fail();
                return;
            }
            EmitVex3(pp, IsHighXmm(reg), xBit, bBit, vvvv, opcode);
            EmitModRmMemory(Low3Xmm(reg), memory);
        }

        /// <summary>发射 VEX 3 操作数标量双精度算术（寄存器源）。</summary>
        /// <param name="opcode">算术操作码。</param>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source1">第一源寄存器。</param>
        /// <param name="source2">第二源寄存器。</param>
        void EmitVexArithmeticReg(UInt8 opcode, X64XmmRegister destination,
                                  X64XmmRegister source1, X64XmmRegister source2)
        {
            if (!IsValidXmm(destination) || !IsValidXmm(source1) || !IsValidXmm(source2))
            {
                Fail();
                return;
            }
            EmitVexRegReg(3, destination, source1, source2, opcode);
        }

        /// <summary>发射 VEX 3 操作数标量双精度算术（内存源）。</summary>
        /// <param name="opcode">算术操作码。</param>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source1">第一源寄存器。</param>
        /// <param name="source2">第二源内存操作数。</param>
        void EmitVexArithmeticMem(UInt8 opcode, X64XmmRegister destination,
                                  X64XmmRegister source1, const X64Memory& source2)
        {
            if (!IsValidXmm(destination) || !IsValidXmm(source1))
            {
                Fail();
                return;
            }
            EmitVexMemory(3, destination, source1, opcode, source2);
        }

        /// <summary>发射带内存操作数的完整指令（前缀 + REX + 操作码 + ModRM/SIB/位移）。</summary>
        /// <param name="opcodes">操作码字节序列。</param>
        /// <param name="opcodeCount">操作码字节数。</param>
        /// <param name="regField">ModRM.reg 字段（3 位）。</param>
        /// <param name="rexR">是否需要 REX.R。</param>
        /// <param name="forceByteRex">8 位寄存器是否需要强制 REX。</param>
        /// <param name="memory">内存操作数。</param>
        /// <param name="width">操作宽度。</param>
        void EmitMemoryInstruction(const UInt8* opcodes, SizeType opcodeCount, UInt8 regField,
                                   bool rexR, bool forceByteRex, const X64Memory& memory,
                                   X64Width width)
        {
            bool xBit = false;
            bool bBit = false;
            if (!PrepareMemory(memory, xBit, bBit))
            {
                Fail();
                return;
            }
            EmitLegacyPrefix(width);
            EmitRex(width == X64Width::Qword, rexR, xBit, bBit, forceByteRex);
            for (SizeType index = 0; index < opcodeCount; ++index)
            {
                Emit8(opcodes[index]);
            }
            EmitModRmMemory(regField, memory);
        }

        /// <summary>发射 ALU 寄存器-寄存器指令。</summary>
        /// <param name="opcodeBase">偶数字节基操作码（字节形式）。</param>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源寄存器。</param>
        /// <param name="width">操作宽度。</param>
        void EmitAluRegister(UInt8 opcodeBase, X64Register destination, X64Register source,
                             X64Width width)
        {
            if (!IsValidRegister(destination) || !IsValidRegister(source))
            {
                Fail();
                return;
            }
            const bool byte = width == X64Width::Byte;
            EmitLegacyPrefix(width);
            EmitRex(width == X64Width::Qword, IsHigh(source), false, IsHigh(destination),
                    byte && (NeedsByteRex(destination) || NeedsByteRex(source)));
            Emit8(static_cast<UInt8>(opcodeBase + (byte ? 0 : 1)));
            EmitModRmReg(Low3(source), destination);
        }

        /// <summary>发射 ALU 寄存器-内存指令（dest op= memory）。</summary>
        /// <param name="opcodeBase">偶数字节基操作码。</param>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="source">源内存操作数。</param>
        /// <param name="width">操作宽度。</param>
        void EmitAluRegisterMemory(UInt8 opcodeBase, X64Register destination,
                                   const X64Memory& source, X64Width width)
        {
            if (!IsValidRegister(destination))
            {
                Fail();
                return;
            }
            const bool byte = width == X64Width::Byte;
            const UInt8 opcode = static_cast<UInt8>(opcodeBase + (byte ? 2 : 3));
            EmitMemoryInstruction(&opcode, 1, Low3(destination), IsHigh(destination),
                                  byte && NeedsByteRex(destination), source, width);
        }

        /// <summary>按宽度写出立即数。</summary>
        /// <param name="immediate">立即数。</param>
        /// <param name="width">操作宽度。</param>
        void EmitWidthImmediate(Int64 immediate, X64Width width)
        {
            switch (width)
            {
                case X64Width::Byte:
                    Emit8(static_cast<UInt8>(immediate & 0xFF));
                    break;
                case X64Width::Word:
                    Emit16(static_cast<UInt16>(immediate & 0xFFFF));
                    break;
                case X64Width::Dword:
                case X64Width::Qword:
                default:
                    Emit32(static_cast<UInt32>(immediate));
                    break;
            }
        }

        /// <summary>发射 ALU 寄存器-立即数指令。</summary>
        /// <param name="digit">ModRM /digit 字段。</param>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="immediate">立即数。</param>
        /// <param name="width">操作宽度。</param>
        void EmitAluImmediate(UInt8 digit, X64Register destination, Int64 immediate,
                              X64Width width)
        {
            if (!IsValidRegister(destination) || !FitsImmediateForAlu(immediate, width))
            {
                Fail();
                return;
            }
            const bool byte = width == X64Width::Byte;
            const bool shortForm =
                !byte && FitsInt8(immediate) &&
                width != X64Width::Byte;
            EmitLegacyPrefix(width);
            EmitRex(width == X64Width::Qword, false, false, IsHigh(destination),
                    byte && NeedsByteRex(destination));
            if (byte)
            {
                Emit8(0x80);
                EmitModRmReg(digit, destination);
                Emit8(static_cast<UInt8>(immediate & 0xFF));
            }
            else if (shortForm)
            {
                Emit8(0x83);
                EmitModRmReg(digit, destination);
                Emit8(static_cast<UInt8>(static_cast<Int8>(immediate)));
            }
            else
            {
                Emit8(0x81);
                EmitModRmReg(digit, destination);
                EmitWidthImmediate(immediate, width);
            }
        }

        /// <summary>发射 F6/F7 一元指令（/2 NOT、/3 NEG）。</summary>
        /// <param name="digit">ModRM /digit 字段。</param>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="width">操作宽度。</param>
        void EmitUnaryF7(UInt8 digit, X64Register destination, X64Width width)
        {
            if (!IsValidRegister(destination))
            {
                Fail();
                return;
            }
            const bool byte = width == X64Width::Byte;
            EmitLegacyPrefix(width);
            EmitRex(width == X64Width::Qword, false, false, IsHigh(destination),
                    byte && NeedsByteRex(destination));
            Emit8(byte ? 0xF6 : 0xF7);
            EmitModRmReg(digit, destination);
        }

        /// <summary>发射 FE/FF 二元指令（/0 INC、/1 DEC）。</summary>
        /// <param name="digit">ModRM /digit 字段。</param>
        /// <param name="destination">目标寄存器。</param>
        /// <param name="width">操作宽度。</param>
        void EmitUnaryFF(UInt8 digit, X64Register destination, X64Width width)
        {
            if (!IsValidRegister(destination))
            {
                Fail();
                return;
            }
            const bool byte = width == X64Width::Byte;
            EmitLegacyPrefix(width);
            EmitRex(width == X64Width::Qword, false, false, IsHigh(destination),
                    byte && NeedsByteRex(destination));
            Emit8(byte ? 0xFE : 0xFF);
            EmitModRmReg(digit, destination);
        }

        /// <summary>回写 32 位小端值到已发射的位移槽。</summary>
        /// <param name="offset">槽偏移。</param>
        /// <param name="value">值。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool Patch32(SizeType offset, UInt32 value) noexcept
        {
            if (offset > code_.size() || code_.size() - offset < 4)
            {
                return false;
            }
            code_[offset] = static_cast<UInt8>(value & 0xFF);
            code_[offset + 1] = static_cast<UInt8>((value >> 8) & 0xFF);
            code_[offset + 2] = static_cast<UInt8>((value >> 16) & 0xFF);
            code_[offset + 3] = static_cast<UInt8>((value >> 24) & 0xFF);
            return true;
        }

        /// <summary>发射 rel32 占位并登记标签重定位。</summary>
        /// <param name="label">目标标签。</param>
        void EmitJumpDisplacement(SizeType label)
        {
            if (label >= labels_.size())
            {
                Fail();
                return;
            }
            const SizeType offset = code_.size();
            Emit32(0);
            if (labels_[label] >= 0)
            {
                const Int64 relative = static_cast<Int64>(labels_[label]) -
                                       static_cast<Int64>(offset + 4);
                if (relative < -2147483648LL || relative > 2147483647LL ||
                    !Patch32(offset, static_cast<UInt32>(static_cast<Int32>(relative))))
                {
                    Fail();
                }
                return;
            }
            fixups_.push_back(Fixup{offset, label});
        }
    };

    /// <summary>x86-64 调用约定的平台常量与参数寄存器映射。</summary>
    /// <remarks>
    /// Windows x64：前 4 个整数参数在 RCX / RDX / R8 / R9，调用前需预留
    /// 32 字节影子空间，调用点 RSP 必须 16 字节对齐。
    /// System V AMD64：前 6 个整数参数在 RDI / RSI / RDX / RCX / R8 / R9，
    /// 无影子空间，调用点 RSP 同样必须 16 字节对齐。
    /// </remarks>
    class X64Abi final
    {
    public:
        /// <summary>静态门面，禁止实例化。</summary>
        X64Abi() = delete;

#if defined(_WIN32)
        /// <summary>通过寄存器传递的整数参数个数（Windows x64 为 4）。</summary>
        static constexpr Int32 ArgumentRegisterCount = 4;
        /// <summary>调用前必须预留的影子空间字节数（Windows x64 为 32）。</summary>
        static constexpr Int32 ShadowSpaceBytes = 32;
#else
        /// <summary>通过寄存器传递的整数参数个数（System V 为 6）。</summary>
        static constexpr Int32 ArgumentRegisterCount = 6;
        /// <summary>调用前必须预留的影子空间字节数（System V 为 0）。</summary>
        static constexpr Int32 ShadowSpaceBytes = 0;
#endif
        /// <summary>调用点要求的栈对齐字节数。</summary>
        static constexpr Int32 StackAlignment = 16;

        /// <summary>查询第 n 个整数参数寄存器。</summary>
        /// <param name="index">参数下标（从 0 开始）。</param>
        /// <returns>参数寄存器；越界时返回 Rax（调用方不应依赖越界结果）。</returns>
        [[nodiscard]] static X64Register ArgumentRegister(Int32 index) noexcept
        {
#if defined(_WIN32)
            switch (index)
            {
                case 0: return X64Register::Rcx;
                case 1: return X64Register::Rdx;
                case 2: return X64Register::R8;
                case 3: return X64Register::R9;
                default: return X64Register::Rax;
            }
#else
            switch (index)
            {
                case 0: return X64Register::Rdi;
                case 1: return X64Register::Rsi;
                case 2: return X64Register::Rdx;
                case 3: return X64Register::Rcx;
                case 4: return X64Register::R8;
                case 5: return X64Register::R9;
                default: return X64Register::Rax;
            }
#endif
        }
    };
}  // namespace ASL::Scripting
