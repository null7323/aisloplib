#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32Host.h
//  RV32 宿主运行时（ECALL 系统调用最小实现）
//
//  定位
//  --------------------------------------------------------------------------
//  `Rv32Cpu` 只负责执行指令，遇到 ECALL 就停下并把调用号放在 a7 里交给宿主。
//  本文件补上"宿主"这一侧：把 `write` / `exit` / `brk` 三个调用做成确定性的
//  内存内服务，让测试程序可以真正"输出一点东西再退出"，而不是只能靠停机后
//  检查寄存器。
//
//  调用约定（a7 = 调用号）
//  --------------------------------------------------------------------------
//    * 1  write(fd=a0, buffer=a1, count=a2)
//         fd 只接受 1（stdout）与 2（stderr），二者写入同一个输出缓冲；
//         返回值写入 a0：实际写入字节数；fd 非法时为 0xFFFFFFFF。
//         输出缓冲满时**部分写入**并返回实际字节数（与 POSIX 短写一致）。
//    * 2  exit(code=a0)：置 `Exited`，不再改写寄存器、不推进 Pc；
//         调用方看到 `Exited` 后应停止执行，宿主循环里不应再次 Handle。
//    * 3  brk(address=a0)：a0 为 0 时返回当前堆顶；落在
//         `[HeapBase, HeapLimit]` 内时设置堆顶并返回新值；越界时不改变堆顶，
//         返回当前值（借用 Linux brk 的"失败即原值"约定）。
//    * 其它调用号：返回 0xFFFFFFFF 并报 `UnknownSyscall`，Pc 仍前进。
//
//  非 exit 调用处理完后把返回值写回 a0，并把 Pc 推过 ECALL（+4）；否则宿主
//  每次继续都会重新陷入同一条 ECALL。
//
//  边界
//  --------------------------------------------------------------------------
//  内存是 4 GiB 平坦模型，未映射地址读出 0，因此没有真正的段错误可报；
//  这里只拦截"地址 + 长度越过 2^32"这种算术上就不成立的请求。输出缓冲固定
//  4096 字节，不堆分配、不抛异常。
// ============================================================================

#include "../../Core/Types.h"
#include "Rv32Cpu.h"

namespace ASL::Emulation::RiscV
{
    /// <summary>宿主运行时错误码。</summary>
    enum class Rv32HostError : UInt8
    {
        /// <summary>调用处理成功。</summary>
        None = 0,
        /// <summary>当前 Pc 处不是 ECALL 指令。</summary>
        NotAtEcall,
        /// <summary>未知的系统调用号。</summary>
        UnknownSyscall,
        /// <summary>write 的文件描述符既不是 1 也不是 2。</summary>
        BadFileDescriptor,
        /// <summary>write 的地址加长度越过 2^32。</summary>
        BadPointer
    };

    /// <summary>一次 ECALL 的处理结果。</summary>
    struct Rv32HostResult final
    {
        /// <summary>错误码；成功为 None。</summary>
        Rv32HostError Error = Rv32HostError::None;
        /// <summary>写回 a0 的返回值（exit 时为退出码）。</summary>
        UInt32 ReturnValue = 0;
        /// <summary>本调用是否请求结束程序。</summary>
        bool Exited = false;
        /// <summary>exit 的退出码（仅在 Exited 为真时有意义）。</summary>
        UInt32 ExitCode = 0;
    };

    /// <summary>RV32 宿主运行时：ECALL 系统调用与输出缓冲。</summary>
    class Rv32Host final
    {
    public:
        /// <summary>write 的调用号。</summary>
        static constexpr UInt32 SyscallWrite = 1;
        /// <summary>exit 的调用号。</summary>
        static constexpr UInt32 SyscallExit = 2;
        /// <summary>brk 的调用号。</summary>
        static constexpr UInt32 SyscallBrk = 3;
        /// <summary>输出缓冲容量（字节）。</summary>
        static constexpr UInt32 MaxOutputBytes = 4096;
        /// <summary>堆区容量上限（字节）。</summary>
        static constexpr UInt32 MaxHeapBytes = 1u << 20;

        /// <summary>构造宿主运行时。</summary>
        /// <param name="heapBase">堆区起始地址；堆区间为 [heapBase, heapBase + 1 MiB]（到 2^32 封顶）。</param>
        explicit Rv32Host(UInt32 heapBase = 0x00010000u) noexcept
            : heapBase_(heapBase),
              heapLimit_(heapBase <= 0xFFFFFFFFu - MaxHeapBytes ? heapBase + MaxHeapBytes : 0xFFFFFFFFu),
              programBreak_(heapBase)
        {
        }

        /// <summary>处理 Pc 处的一条 ECALL。</summary>
        /// <param name="cpu">执行该 ECALL 的 CPU；其 Pc 必须指向 ECALL。</param>
        /// <param name="result">输出：调用结果。</param>
        /// <returns>错误码；成功（含 exit）为 None。</returns>
        [[nodiscard]] Rv32HostError Handle(Rv32Cpu& cpu, Rv32HostResult& result) noexcept
        {
            result = Rv32HostResult{};
            if (cpu.Memory().Read32(cpu.Pc()) != 0x00000073u)
            {
                result.Error = Rv32HostError::NotAtEcall;
                return result.Error;
            }

            const UInt32 number = cpu.Reg(17);
            const UInt32 argument0 = cpu.Reg(10);
            const UInt32 argument1 = cpu.Reg(11);
            const UInt32 argument2 = cpu.Reg(12);

            switch (number)
            {
            case SyscallWrite:
            {
                if (argument0 != 1u && argument0 != 2u)
                {
                    result.Error = Rv32HostError::BadFileDescriptor;
                    result.ReturnValue = 0xFFFFFFFFu;
                    break;
                }
                if (static_cast<UInt64>(argument1) + static_cast<UInt64>(argument2) > 0x100000000ull)
                {
                    result.Error = Rv32HostError::BadPointer;
                    result.ReturnValue = 0xFFFFFFFFu;
                    break;
                }
                const SizeType room = static_cast<SizeType>(MaxOutputBytes) - outputLength_;
                const SizeType wanted = static_cast<SizeType>(argument2);
                const SizeType copied = wanted < room ? wanted : room;
                for (SizeType i = 0; i < copied; ++i)
                {
                    output_[outputLength_ + i] = cpu.Memory().Read8(argument1 + static_cast<UInt32>(i));
                }
                outputLength_ += copied;
                result.ReturnValue = static_cast<UInt32>(copied);
                break;
            }
            case SyscallExit:
                result.Exited = true;
                result.ExitCode = argument0;
                result.ReturnValue = argument0;
                return Rv32HostError::None;
            case SyscallBrk:
                if (argument0 == 0u)
                {
                    result.ReturnValue = programBreak_;
                }
                else if (argument0 >= heapBase_ && argument0 <= heapLimit_)
                {
                    programBreak_ = argument0;
                    result.ReturnValue = argument0;
                }
                else
                {
                    result.ReturnValue = programBreak_;
                }
                break;
            default:
                result.Error = Rv32HostError::UnknownSyscall;
                result.ReturnValue = 0xFFFFFFFFu;
                break;
            }

            cpu.SetReg(10, result.ReturnValue);
            cpu.SetPc(cpu.Pc() + 4u);
            return result.Error;
        }

        /// <summary>输出缓冲起始地址。</summary>
        /// <returns>输出字节指针（有效期为 OutputLength() 字节）。</returns>
        [[nodiscard]] const UInt8* Output() const noexcept { return output_; }

        /// <summary>已写入的输出字节数。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType OutputLength() const noexcept { return outputLength_; }

        /// <summary>清空输出缓冲。</summary>
        void ClearOutput() noexcept { outputLength_ = 0; }

        /// <summary>当前堆顶。</summary>
        /// <returns>程序断点地址。</returns>
        [[nodiscard]] UInt32 ProgramBreak() const noexcept { return programBreak_; }

        /// <summary>堆区起始地址。</summary>
        [[nodiscard]] UInt32 HeapBase() const noexcept { return heapBase_; }

        /// <summary>堆区上限地址（含）。</summary>
        [[nodiscard]] UInt32 HeapLimit() const noexcept { return heapLimit_; }

    private:
        /// <summary>堆区起始地址。</summary>
        UInt32 heapBase_ = 0;
        /// <summary>堆区上限地址。</summary>
        UInt32 heapLimit_ = 0;
        /// <summary>当前堆顶。</summary>
        UInt32 programBreak_ = 0;
        /// <summary>输出缓冲。</summary>
        UInt8 output_[MaxOutputBytes] = {};
        /// <summary>当前输出长度。</summary>
        SizeType outputLength_ = 0;
    };

    /// <summary>取宿主错误码的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="error">错误码。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32HostErrorName(Rv32HostError error) noexcept
    {
        switch (error)
        {
        case Rv32HostError::None: return "None";
        case Rv32HostError::NotAtEcall: return "NotAtEcall";
        case Rv32HostError::UnknownSyscall: return "UnknownSyscall";
        case Rv32HostError::BadFileDescriptor: return "BadFileDescriptor";
        default: return "BadPointer";
        }
    }
}  // namespace ASL::Emulation::RiscV
