// 由 tools/round150_oracle.py 生成，请勿手改。
// 真值来源：Python 独立 ECALL 宿主 + 调试停止判定 + 第 147 轮参考解释器。
// 重新生成：python tools/round150_oracle.py
#pragma once

namespace ASL::Test
{
    struct Rv32HostCase final
    {
        const char* Name;
        unsigned int Registers[4];
        int MemoryCount;
        Rv32AsmMemoryWord Memory[8];
        const char* ExpectedError;
        unsigned int ExpectedReturnValue;
        int ExpectedExited;
        unsigned int ExpectedExitCode;
        int ExpectedOutputLength;
        unsigned char ExpectedOutput[32];
        unsigned int ExpectedPc;
    };

    struct Rv32DebugCase final
    {
        const char* Name;
        const char* Source;
        int BreakpointCount;
        unsigned int Breakpoints[8];
        int Mode;
        unsigned int RunToAddress;
        unsigned long long MaxSteps;
        int ExpectedReason;
        unsigned int ExpectedPc;
        int ExpectedTrapReason;
        unsigned long long ExpectedSteps;
        unsigned int ExpectedRegisters[32];
    };

    inline constexpr Rv32HostCase Rv32HostCases[] = {
        // write-stdout
        {
            "write-stdout", { 0x00000001u, 0x00002000u, 0x00000005u, 0x00000001u },
            2, { { 0x00002000u, 0x6C6C6568u }, { 0x00002004u, 0x0000006Fu } },
            "None", 0x00000005u, 0, 0x00000000u,
            5, { 0x68, 0x65, 0x6C, 0x6C, 0x6F },
            0x00001004u
        },
        // write-stderr
        {
            "write-stderr", { 0x00000002u, 0x00002000u, 0x00000003u, 0x00000001u },
            1, { { 0x00002000u, 0x00727265u } },
            "None", 0x00000003u, 0, 0x00000000u,
            3, { 0x65, 0x72, 0x72 },
            0x00001004u
        },
        // write-empty
        {
            "write-empty", { 0x00000001u, 0x00002000u, 0x00000000u, 0x00000001u },
            0, {  },
            "None", 0x00000000u, 0, 0x00000000u,
            0, {  },
            0x00001004u
        },
        // write-bad-fd
        {
            "write-bad-fd", { 0x00000003u, 0x00002000u, 0x00000005u, 0x00000001u },
            2, { { 0x00002000u, 0x6C6C6568u }, { 0x00002004u, 0x0000006Fu } },
            "BadFileDescriptor", 0xFFFFFFFFu, 0, 0x00000000u,
            0, {  },
            0x00001004u
        },
        // write-oob
        {
            "write-oob", { 0x00000001u, 0xFFFFFFFEu, 0x00000004u, 0x00000001u },
            0, {  },
            "BadPointer", 0xFFFFFFFFu, 0, 0x00000000u,
            0, {  },
            0x00001004u
        },
        // write-full
        {
            "write-full", { 0x00000001u, 0x00002000u, 0x00001000u, 0x00000001u },
            0, {  },
            "None", 0x00001000u, 0, 0x00000000u,
            4096, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },
            0x00001004u
        },
        // brk-query
        {
            "brk-query", { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000003u },
            0, {  },
            "None", 0x00004000u, 0, 0x00000000u,
            0, {  },
            0x00001004u
        },
        // brk-grow
        {
            "brk-grow", { 0x00004800u, 0x00000000u, 0x00000000u, 0x00000003u },
            0, {  },
            "None", 0x00004800u, 0, 0x00000000u,
            0, {  },
            0x00001004u
        },
        // brk-below
        {
            "brk-below", { 0x00001000u, 0x00000000u, 0x00000000u, 0x00000003u },
            0, {  },
            "None", 0x00004000u, 0, 0x00000000u,
            0, {  },
            0x00001004u
        },
        // brk-above
        {
            "brk-above", { 0x00104004u, 0x00000000u, 0x00000000u, 0x00000003u },
            0, {  },
            "None", 0x00004000u, 0, 0x00000000u,
            0, {  },
            0x00001004u
        },
        // brk-max
        {
            "brk-max", { 0x00104000u, 0x00000000u, 0x00000000u, 0x00000003u },
            0, {  },
            "None", 0x00104000u, 0, 0x00000000u,
            0, {  },
            0x00001004u
        },
        // unknown-syscall
        {
            "unknown-syscall", { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000063u },
            0, {  },
            "UnknownSyscall", 0xFFFFFFFFu, 0, 0x00000000u,
            0, {  },
            0x00001004u
        },
        // exit-7
        {
            "exit-7", { 0x00000007u, 0x00000000u, 0x00000000u, 0x00000002u },
            0, {  },
            "None", 0x00000007u, 1, 0x00000007u,
            0, {  },
            0x00001000u
        },
    };

    inline constexpr Rv32DebugCase Rv32DebugCases[] = {
        // stop-at-third
        {
            "stop-at-third", "    addi a0, x0, 1\n    addi a0, a0, 1\n    addi a0, a0, 1\n    ecall",
            1, { 0x00001008u },
            0, 0x00000000u, 0ull,
            2, 0x00001008u, 0, 2ull,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000002u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            }
        },
        // start-at-breakpoint
        {
            "start-at-breakpoint", "    addi a0, x0, 1\n    addi a0, a0, 1\n    addi a0, a0, 1\n    ecall",
            1, { 0x00001000u },
            0, 0x00000000u, 0ull,
            1, 0x0000100Cu, 1, 3ull,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000003u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            }
        },
        // step-limit
        {
            "step-limit", "    addi a0, x0, 1\n    addi a0, a0, 1\n    addi a0, a0, 1\n    ecall",
            0, {  },
            0, 0x00000000u, 2ull,
            3, 0x00001008u, 0, 2ull,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000002u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            }
        },
        // runto
        {
            "runto", "    addi a0, x0, 1\n    addi a0, a0, 1\n    addi a0, a0, 1\n    ecall",
            0, {  },
            1, 0x00001008u, 0ull,
            2, 0x00001008u, 0, 2ull,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000002u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            }
        },
        // runto-start
        {
            "runto-start", "    addi a0, x0, 1\n    addi a0, a0, 1\n    addi a0, a0, 1\n    ecall",
            0, {  },
            1, 0x00001000u, 0ull,
            2, 0x00001000u, 0, 0ull,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            }
        },
        // loop-entry
        {
            "loop-entry", "    li t0, 4\n    li a0, 0\nloop:\n    addi a0, a0, 1\n    addi t0, t0, -1\n    bnez t0, loop\n    ecall",
            1, { 0x00001008u },
            0, 0x00000000u, 0ull,
            2, 0x00001008u, 0, 2ull,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000004u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            }
        },
        // two-breakpoints
        {
            "two-breakpoints", "    addi a0, x0, 1\n    addi a0, a0, 1\n    addi a0, a0, 1\n    ecall",
            2, { 0x00001004u, 0x00001008u },
            0, 0x00000000u, 0ull,
            2, 0x00001004u, 0, 1ull,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000001u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            }
        },
        // trap-wins
        {
            "trap-wins", "    ebreak",
            1, { 0x00001000u },
            0, 0x00000000u, 0ull,
            1, 0x00001000u, 2, 0ull,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            }
        },
    };
}  // namespace ASL::Test
