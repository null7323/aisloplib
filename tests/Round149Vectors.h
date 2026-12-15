// 由 tools/round149_oracle.py 生成，请勿手改。
// 真值来源：Python 独立汇编器 + 第 147 轮 Python 参考解释器 + ELF32 构造器。
// 重新生成：python tools/round149_oracle.py
#pragma once

namespace ASL::Test
{
    struct Rv32AsmCase final
    {
        const char* Name;
        const char* Source;
        const char* ExpectedError;
        int ExpectedErrorLine;
        int WordCount;
        unsigned int Words[48];
    };

    struct Rv32AsmMemoryWord final
    {
        unsigned int Address;
        unsigned int Value;
    };

    struct Rv32AsmProgramCase final
    {
        const char* Name;
        const char* Source;
        int MaxSteps;
        unsigned int InitialRegisters[32];
        int InitialMemoryCount;
        Rv32AsmMemoryWord InitialMemory[8];
        int ExpectedReason;
        unsigned int ExpectedPc;
        unsigned long long ExpectedSteps;
        unsigned int ExpectedEcallNumber;
        unsigned int ExpectedRegisters[32];
        int ProbeCount;
        Rv32AsmMemoryWord Probes[8];
    };

    struct Rv32ElfWriteCase final
    {
        const char* Name;
        int WordCount;
        unsigned int Words[8];
        unsigned int LoadAddress;
        unsigned int Entry;
        int ExpectedSize;
        unsigned char Expected[160];
    };

    inline constexpr Rv32AsmCase Rv32AsmCases[] = {
        // empty
        {
            "empty", "",
            "None", 0, 0,
            { 0 }
        },
        // labels-only
        {
            "labels-only", "start:\nend:\n",
            "None", 0, 0,
            { 0 }
        },
        // nop-ret
        {
            "nop-ret", "nop\nret\n",
            "None", 0, 2,
            {
                0x00000013u, 0x00008067u
            }
        },
        // r-types
        {
            "r-types", "add a0, a1, a2\nsub a3, a4, a5\nsll a0, a1, a2\nslt a3, a4, a5\nsltu a0, a1, a2\nxor a3, a4, a5\nsrl a0, a1, a2\nsra a3, a4, a5\nor a0, a1, a2\nand a3, a4, a5\nmul a0, a1, a2\nmulh a3, a4, a5\nmulhsu a0, a1, a2\nmulhu a3, a4, a5\ndiv a0, a1, a2\ndivu a3, a4, a5\nrem a0, a1, a2\nremu a3, a4, a5",
            "None", 0, 18,
            {
                0x00C58533u, 0x40F706B3u, 0x00C59533u, 0x00F726B3u, 0x00C5B533u, 0x00F746B3u, 0x00C5D533u, 0x40F756B3u,
                0x00C5E533u, 0x00F776B3u, 0x02C58533u, 0x02F716B3u, 0x02C5A533u, 0x02F736B3u, 0x02C5C533u, 0x02F756B3u,
                0x02C5E533u, 0x02F776B3u
            }
        },
        // i-types
        {
            "i-types", "addi x1, x2, 2047\naddi x3, x4, -2048\nslti x5, x6, -1\nsltiu x7, x8, 1\nxori x9, x10, 0x7FF\nori x11, x12, -1024\nandi x13, x14, 0x0FF",
            "None", 0, 7,
            {
                0x7FF10093u, 0x80020193u, 0xFFF32293u, 0x00143393u, 0x7FF54493u, 0xC0066593u, 0x0FF77693u
            }
        },
        // shifts
        {
            "shifts", "slli x1, x2, 0\nslli x3, x4, 31\nsrli x5, x6, 17\nsrai x7, x8, 3",
            "None", 0, 4,
            {
                0x00011093u, 0x01F21193u, 0x01135293u, 0x40345393u
            }
        },
        // loads-stores
        {
            "loads-stores", "lb x1, 0(x2)\nlh x3, -2(sp)\nlw x4, 2047(x5)\nlbu x6, (x7)\nlhu x8, -2048(x9)\nsb x10, 4(x11)\nsh x12, -6(x13)\nsw x14, 0(x15)",
            "None", 0, 8,
            {
                0x00010083u, 0xFFE11183u, 0x7FF2A203u, 0x0003C303u, 0x8004D403u, 0x00A58223u, 0xFEC69D23u, 0x00E7A023u
            }
        },
        // branches
        {
            "branches", "start:\nbeq x1, x2, start\nbne x3, x4, done\nblt x5, x6, done\nbge x7, x8, done\nbltu x9, x10, done\nbgeu x11, x12, done\ndone:\nnop",
            "None", 0, 7,
            {
                0x00208063u, 0x00419A63u, 0x0062C863u, 0x0083D663u, 0x00A4E463u, 0x00C5F263u, 0x00000013u
            }
        },
        // jumps
        {
            "jumps", "top:\njal x1, top\njal ra, top\njal top\njalr x5, 8(x6)\njalr x7, x8, -4\njalr x9\njalr 0(x10)\njr x11\nret",
            "None", 0, 9,
            {
                0x000000EFu, 0xFFDFF0EFu, 0xFF9FF0EFu, 0x008302E7u, 0xFFC403E7u, 0x000480E7u, 0x000500E7u, 0x00058067u,
                0x00008067u
            }
        },
        // upper
        {
            "upper", "lui x1, 0\nlui x2, 0xFFFFF\nlui x3, -1\nauipc x4, 0x12345\nauipc x5, -524288",
            "None", 0, 5,
            {
                0x000000B7u, 0xFFFFF137u, 0xFFFFF1B7u, 0x12345217u, 0x80000297u
            }
        },
        // pseudo-alu
        {
            "pseudo-alu", "nop\nmv x1, x2\nnot x3, x4\nneg x5, x6\nseqz x7, x8\nsnez x9, x10\nsltz x11, x12\nsgtz x13, x14\nli x15, 2047\nli x16, -2048\nli x17, 0",
            "None", 0, 11,
            {
                0x00000013u, 0x00010093u, 0xFFF24193u, 0x406002B3u, 0x00143393u, 0x00A034B3u, 0x000625B3u, 0x00E026B3u,
                0x7FF00793u, 0x80000813u, 0x00000893u
            }
        },
        // pseudo-branch
        {
            "pseudo-branch", "top:\nbeqz x1, top\nbnez x2, top\nblez x3, top\nbgez x4, top\nbltz x5, top\nbgtz x6, top\nbgt x7, x8, top\nble x9, x10, top\nbgtu x11, x12, top\nbleu x13, x14, top\nj top",
            "None", 0, 11,
            {
                0x00008063u, 0xFE011EE3u, 0xFE305CE3u, 0xFE025AE3u, 0xFE02C8E3u, 0xFE6046E3u, 0xFE7444E3u, 0xFE9552E3u,
                0xFEB660E3u, 0xFCD77EE3u, 0xFD9FF06Fu
            }
        },
        // abi-comments
        {
            "abi-comments", "# 前导注释\naddi sp, sp, -16 ; 分配栈帧\nsw ra, 12(sp) // 保存返回地址\nADDI A0, X1, 0x10\nlw t0, 0x10(s0)\nnop # 尾随注释",
            "None", 0, 5,
            {
                0xFF010113u, 0x00112623u, 0x01008513u, 0x01042283u, 0x00000013u
            }
        },
        // inline-labels
        {
            "inline-labels", "a: b: c: nop\nd:\ne: addi x1, x2, 3\nf: g:",
            "None", 0, 2,
            {
                0x00000013u, 0x00310093u
            }
        },
        // system
        {
            "system", "fence\nfence.i\necall\nebreak\n",
            "None", 0, 4,
            {
                0x0FF0000Fu, 0x0000100Fu, 0x00000073u, 0x00100073u
            }
        },
        // numeric-target
        {
            "numeric-target", "l1:\nbeq x1, x2, 8\nj -4\njal x1, 12\njal 4\njalr x2, -8(x3)",
            "None", 0, 5,
            {
                0x00208463u, 0xFFDFF06Fu, 0x00C000EFu, 0x004000EFu, 0xFF818167u
            }
        },
        // flow
        {
            "flow", "        li t0, 3\nloop:\n        addi t0, t0, -1\n        bnez t0, loop\n        j end\nend:\n        ret",
            "None", 0, 5,
            {
                0x00300293u, 0xFFF28293u, 0xFE029EE3u, 0x0040006Fu, 0x00008067u
            }
        },
        // multi-label-same-offset
        {
            "multi-label-same-offset", "x:\ny:\nz:\naddi a0, x0, 1\nw:\nv:\n",
            "None", 0, 1,
            {
                0x00100513u
            }
        },
        // crlf
        {
            "crlf", "nop\r\naddi x1, x2, 3\r\n",
            "None", 0, 2,
            {
                0x00000013u, 0x00310093u
            }
        },
        // unknown-mnemonic
        {
            "unknown-mnemonic", "frobnicate x1, x2",
            "UnknownMnemonic", 1, 0,
            { 0 }
        },
        // missing-comma
        {
            "missing-comma", "addi x1 x2, 3",
            "BadOperand", 1, 0,
            { 0 }
        },
        // unclosed-memory
        {
            "unclosed-memory", "lw x1, 8(x2",
            "BadOperand", 1, 0,
            { 0 }
        },
        // no-paren-memory
        {
            "no-paren-memory", "lw x1, x2",
            "BadOperand", 1, 0,
            { 0 }
        },
        // invalid-register-number
        {
            "invalid-register-number", "addi x32, x1, 0",
            "InvalidRegister", 1, 0,
            { 0 }
        },
        // invalid-register-name
        {
            "invalid-register-name", "addi foo, x1, 0",
            "InvalidRegister", 1, 0,
            { 0 }
        },
        // empty-operand
        {
            "empty-operand", "beq x1, , 4",
            "InvalidRegister", 1, 0,
            { 0 }
        },
        // immediate-range-high
        {
            "immediate-range-high", "addi x1, x2, 4096",
            "ImmediateOutOfRange", 1, 0,
            { 0 }
        },
        // immediate-range-low
        {
            "immediate-range-low", "addi x1, x2, -2049",
            "ImmediateOutOfRange", 1, 0,
            { 0 }
        },
        // shift-range
        {
            "shift-range", "slli x1, x2, 32",
            "ImmediateOutOfRange", 1, 0,
            { 0 }
        },
        // li-range
        {
            "li-range", "li x1, 2048",
            "ImmediateOutOfRange", 1, 0,
            { 0 }
        },
        // upper-range
        {
            "upper-range", "lui x1, 1048576",
            "ImmediateOutOfRange", 1, 0,
            { 0 }
        },
        // unknown-label
        {
            "unknown-label", "j nowhere",
            "UnknownLabel", 1, 0,
            { 0 }
        },
        // duplicate-label
        {
            "duplicate-label", "a: nop\na: nop",
            "DuplicateLabel", 2, 0,
            { 0 }
        },
        // unaligned-target
        {
            "unaligned-target", "beq x1, x2, 3",
            "UnalignedTarget", 1, 0,
            { 0 }
        },
        // branch-range
        {
            "branch-range", "beq x1, x2, 8192",
            "OffsetOutOfRange", 1, 0,
            { 0 }
        },
        // jump-range
        {
            "jump-range", "jal x1, 2000000",
            "OffsetOutOfRange", 1, 0,
            { 0 }
        },
        // jalr-immediate-range
        {
            "jalr-immediate-range", "jalr x1, x2, 3000",
            "ImmediateOutOfRange", 1, 0,
            { 0 }
        },
        // jalr-memory-range
        {
            "jalr-memory-range", "jalr x1, 4000(x2)",
            "ImmediateOutOfRange", 1, 0,
            { 0 }
        },
        // store-missing-paren
        {
            "store-missing-paren", "sw x1, 4",
            "BadOperand", 1, 0,
            { 0 }
        },
        // trailing-junk
        {
            "trailing-junk", "nop 1",
            "BadOperand", 1, 0,
            { 0 }
        },
        // empty-hex
        {
            "empty-hex", "addi x1, x2, 0x",
            "BadOperand", 1, 0,
            { 0 }
        },
        // number-trailing-junk
        {
            "number-trailing-junk", "addi x1, x2, 12ab",
            "BadOperand", 1, 0,
            { 0 }
        },
        // label-too-long
        {
            "label-too-long", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa: nop",
            "LabelTooLong", 1, 0,
            { 0 }
        },
        // late-error
        {
            "late-error", "nop\naddi x1, x2, 3\nbogus",
            "UnknownMnemonic", 3, 0,
            { 0 }
        },
        // ret-with-operand
        {
            "ret-with-operand", "ret x1",
            "BadOperand", 1, 0,
            { 0 }
        },
        // fence-with-operand
        {
            "fence-with-operand", "fence x1",
            "BadOperand", 1, 0,
            { 0 }
        },
    };

    inline constexpr Rv32AsmProgramCase Rv32AsmProgramCases[] = {
        // arith
        {
            "arith", "    li t0, 7\n    li t1, -3\n    add a0, t0, t1\n    sub a1, t0, t1\n    mul a2, t0, t1\n    div a3, t0, t1\n    rem a4, t0, t1\n    lui a5, 0x12345\n    slli a6, t0, 4\n    srai s0, t1, 1\n    slt s1, t1, t0\n    sltu s2, t1, t0\n    xori s3, t0, -1\n    addi a7, x0, 9\n    ecall", 64,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  },
            1, 0x00001038u, 14ull, 0x00000009u,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000007u, 0xFFFFFFFDu, 0x00000000u,
                0xFFFFFFFEu, 0x00000001u, 0x00000004u, 0x0000000Au, 0xFFFFFFEBu, 0xFFFFFFFEu, 0x00000001u, 0x12345000u,
                0x00000070u, 0x00000009u, 0x00000000u, 0xFFFFFFF8u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  }
        },
        // loop
        {
            "loop", "    li t0, 10\n    li a0, 0\nloop:\n    add a0, a0, t0\n    addi t0, t0, -1\n    bnez t0, loop\n    li a7, 1\n    ecall", 128,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  },
            1, 0x00001018u, 33ull, 0x00000001u,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000037u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000001u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  }
        },
        // call
        {
            "call", "    li a0, 5\n    jal ra, double\n    li a7, 2\n    ecall\ndouble:\n    slli a0, a0, 1\n    ret", 64,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  },
            1, 0x0000100Cu, 5ull, 0x00000002u,
            {
                0x00000000u, 0x00001008u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x0000000Au, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000002u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  }
        },
        // memory
        {
            "memory", "    lui t0, 0x2\n    li t1, 0x1FF\n    sb t1, 3(t0)\n    sh t1, 6(t0)\n    sw t1, 8(t0)\n    lb a0, 3(t0)\n    lbu a1, 3(t0)\n    lh a2, 6(t0)\n    lhu a3, 6(t0)\n    lw a4, 8(t0)\n    lw a5, 0(t0)\n    li a7, 3\n    ecall", 64,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            2, { { 0x00002008u, 0x000001FFu }, { 0x00002000u, 0x00000000u } },
            1, 0x00001030u, 12ull, 0x00000003u,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00002000u, 0x000001FFu, 0x00000000u,
                0x00000000u, 0x00000000u, 0xFFFFFFFFu, 0x000000FFu, 0x000001FFu, 0x000001FFu, 0x000001FFu, 0xFF000000u,
                0x00000000u, 0x00000003u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            2, { { 0x00002008u, 0x000001FFu }, { 0x00002000u, 0xFF000000u } }
        },
        // branches
        {
            "branches", "    li t0, 0\n    li t1, 5\n    beqz t0, b1\n    li a0, 99\nb1:\n    bnez t1, b2\n    li a0, 98\nb2:\n    bltz t1, b3\n    li a1, 1\nb3:\n    bgez t1, b4\n    li a1, 2\nb4:\n    blez t0, b5\n    li a1, 3\nb5:\n    bgtz t1, b6\n    li a1, 4\nb6:\n    ble t0, t1, b7\n    li a1, 5\nb7:\n    bgt t1, t0, b8\n    li a1, 6\nb8:\n    bgeu t1, t0, b9\n    li a1, 7\nb9:\n    bltu t0, t1, b10\n    li a1, 8\nb10:\n    li a7, 4\n    ecall", 128,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  },
            1, 0x0000105Cu, 14ull, 0x00000004u,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000005u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000001u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000004u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  }
        },
        // pseudos
        {
            "pseudos", "    li t0, -5\n    li t1, 5\n    mv a0, t0\n    not a1, t0\n    neg a2, t0\n    seqz a3, x0\n    snez a4, t1\n    sltz a5, t0\n    sgtz a6, t1\n    j done\n    li a7, 77\ndone:\n    li a7, 5\n    ecall", 64,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  },
            1, 0x00001030u, 11ull, 0x00000005u,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0xFFFFFFFBu, 0x00000005u, 0x00000000u,
                0x00000000u, 0x00000000u, 0xFFFFFFFBu, 0x00000004u, 0x00000005u, 0x00000001u, 0x00000001u, 0x00000001u,
                0x00000001u, 0x00000005u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  }
        },
        // stack
        {
            "stack", "    addi sp, sp, -16\n    sw a0, 0(sp)\n    lw a1, 0(sp)\n    addi sp, sp, 16\n    li a7, 7\n    ecall", 64,
            {
                0x00000000u, 0x00000000u, 0x00008000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x12345678u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            1, { { 0x00007FF0u, 0x12345678u } },
            1, 0x00001014u, 5ull, 0x00000007u,
            {
                0x00000000u, 0x00000000u, 0x00008000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x12345678u, 0x12345678u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000007u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            1, { { 0x00007FF0u, 0x12345678u } }
        },
        // numeric-target
        {
            "numeric-target", "    li t0, 1\n    beq x0, x0, 8\n    li a0, 1\n    li a1, 2\n    j 8\n    li a2, 3\n    li a3, 4\n    jal 8\n    li a4, 5\n    li a5, 6\n    li a7, 6\n    ecall", 64,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  },
            1, 0x0000102Cu, 8ull, 0x00000006u,
            {
                0x00000000u, 0x00001020u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000001u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000002u, 0x00000000u, 0x00000004u, 0x00000000u, 0x00000006u,
                0x00000000u, 0x00000006u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  }
        },
        // fence-break
        {
            "fence-break", "    lui sp, 0x8\n    li t0, 0x234\n    sw t0, 0(sp)\n    fence\n    fence.i\n    addi t2, x0, 1\n    ebreak", 32,
            {
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  },
            2, 0x00001018u, 6ull, 0x00000000u,
            {
                0x00000000u, 0x00000000u, 0x00008000u, 0x00000000u, 0x00000000u, 0x00000234u, 0x00000000u, 0x00000001u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
            },
            0, {  }
        },
    };

    inline constexpr Rv32ElfWriteCase Rv32ElfWriteCases[] = {
        // elf-one-word
        {
            "elf-one-word", 1, { 0x00000013u },
            0x00001000u, 0x00001000u, 88,
            {
                0x7F, 0x45, 0x4C, 0x46, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                0x02, 0x00, 0xF3, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x34, 0x00, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x34, 0x00, 0x20, 0x00, 0x01, 0x00, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x54, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00,
                0x04, 0x00, 0x00, 0x00, 0x13, 0x00, 0x00, 0x00
            }
        },
        // elf-three-words
        {
            "elf-three-words", 3, { 0x00100093u, 0x00200113u, 0x00208063u },
            0x00008000u, 0x00008000u, 96,
            {
                0x7F, 0x45, 0x4C, 0x46, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                0x02, 0x00, 0xF3, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x34, 0x00, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x34, 0x00, 0x20, 0x00, 0x01, 0x00, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x54, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x0C, 0x00, 0x00, 0x00, 0x0C, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00,
                0x04, 0x00, 0x00, 0x00, 0x93, 0x00, 0x10, 0x00, 0x13, 0x01, 0x20, 0x00, 0x63, 0x80, 0x20, 0x00
            }
        },
        // elf-eight-words
        {
            "elf-eight-words", 8, { 0x00100093u, 0x00200113u, 0x00208063u, 0x00000013u, 0xFFF00093u, 0x00A00113u, 0x00B00193u, 0x00000073u },
            0x00002000u, 0x00002000u, 116,
            {
                0x7F, 0x45, 0x4C, 0x46, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                0x02, 0x00, 0xF3, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x34, 0x00, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x34, 0x00, 0x20, 0x00, 0x01, 0x00, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x54, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00,
                0x04, 0x00, 0x00, 0x00, 0x93, 0x00, 0x10, 0x00, 0x13, 0x01, 0x20, 0x00, 0x63, 0x80, 0x20, 0x00,
                0x13, 0x00, 0x00, 0x00, 0x93, 0x00, 0xF0, 0xFF, 0x13, 0x01, 0xA0, 0x00, 0x93, 0x01, 0xB0, 0x00,
                0x73, 0x00, 0x00, 0x00
            }
        },
    };
}  // namespace ASL::Test
