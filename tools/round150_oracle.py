# -*- coding: utf-8 -*-
"""第 150 轮独立 oracle：RV32 宿主运行时（write/exit/brk）与断点调试语义。

Python 侧从零实现 ECALL 分派与 Continue/RunTo 的停止判定，执行真值复用
第 147 轮参考解释器，测试程序用第 149 轮 Python 汇编器生成。

输出：tests/Round150Vectors.h
"""

from __future__ import annotations

import round147_oracle as r147
import round149_oracle as r149

MASK = 0xFFFFFFFF
BASE = 0x1000
HEAP_BASE = 0x4000

MAX_OUTPUT = 4096
MAX_HEAP = 1 << 20

STOP_NONE = 0
STOP_TRAP = 1
STOP_BREAKPOINT = 2
STOP_STEPLIMIT = 3

ECALL = 0x00000073


def heap_limit(heap_base):
    return heap_base + MAX_HEAP if heap_base <= MASK - MAX_HEAP else MASK


def host_handle(machine, heap_base, output):
    """返回 (error, ret, exited, exitcode, pc)。machine.pc 指向 ECALL。"""
    if machine.read32(machine.pc) != ECALL:
        return ("NotAtEcall", 0, False, 0, machine.pc)

    a0 = machine.regs[10]
    a1 = machine.regs[11]
    a2 = machine.regs[12]
    a7 = machine.regs[17]
    pc = machine.pc
    limit = heap_limit(heap_base)
    error = "None"
    ret = 0
    exited = False
    exit_code = 0

    if a7 == 1:
        if a0 not in (1, 2):
            error = "BadFileDescriptor"
            ret = MASK
        elif a1 + a2 > 0x100000000:
            error = "BadPointer"
            ret = MASK
        else:
            room = MAX_OUTPUT - len(output)
            copied = min(a2, room)
            for index in range(copied):
                output.append(machine.read8((a1 + index) & MASK))
            ret = copied
            machine.regs[10] = ret
            machine.pc = pc + 4
            return (error, ret, exited, exit_code, machine.pc)
    elif a7 == 2:
        exited = True
        exit_code = a0
        ret = a0
        return (error, ret, exited, exit_code, pc)
    elif a7 == 3:
        if a0 == 0:
            ret = machine.program_break
        elif heap_base <= a0 <= limit:
            machine.program_break = a0
            ret = a0
        else:
            ret = machine.program_break
    else:
        error = "UnknownSyscall"
        ret = MASK

    machine.regs[10] = ret
    machine.pc = pc + 4
    return (error, ret, exited, exit_code, machine.pc)


def debug_continue(machine, breakpoints, max_steps):
    executed = 0
    while True:
        if max_steps and executed >= max_steps:
            return (STOP_STEPLIMIT, machine.pc, r147.TRAP_NONE, executed)
        trapped = machine.step()
        if trapped is not None:
            reason, pc = trapped
            return (STOP_TRAP, pc, reason, executed)
        executed += 1
        if machine.pc in breakpoints:
            return (STOP_BREAKPOINT, machine.pc, r147.TRAP_NONE, executed)


def debug_runto(machine, address, breakpoints, max_steps):
    executed = 0
    while True:
        if machine.pc == address:
            return (STOP_BREAKPOINT, address, r147.TRAP_NONE, executed)
        if max_steps and executed >= max_steps:
            return (STOP_STEPLIMIT, machine.pc, r147.TRAP_NONE, executed)
        trapped = machine.step()
        if trapped is not None:
            reason, pc = trapped
            return (STOP_TRAP, pc, reason, executed)
        executed += 1
        if machine.pc in breakpoints:
            return (STOP_BREAKPOINT, machine.pc, r147.TRAP_NONE, executed)


def word_memory(address, payload):
    words = []
    for start in range(0, len(payload), 4):
        chunk = payload[start:start + 4].ljust(4, b"\0")
        words.append((address + start, int.from_bytes(chunk, "little")))
    return words


# ---------------------------------------------------------------------------
# 宿主用例
# ---------------------------------------------------------------------------

HOST_CASES = [
    {
        "name": "write-stdout", "regs": {10: 1, 11: 0x2000, 12: 5, 17: 1},
        "memory": word_memory(0x2000, b"hello"),
    },
    {
        "name": "write-stderr", "regs": {10: 2, 11: 0x2000, 12: 3, 17: 1},
        "memory": word_memory(0x2000, b"err"),
    },
    {
        "name": "write-empty", "regs": {10: 1, 11: 0x2000, 12: 0, 17: 1},
        "memory": [],
    },
    {
        "name": "write-bad-fd", "regs": {10: 3, 11: 0x2000, 12: 5, 17: 1},
        "memory": word_memory(0x2000, b"hello"),
    },
    {
        "name": "write-oob", "regs": {10: 1, 11: 0xFFFFFFFE, 12: 4, 17: 1},
        "memory": [],
    },
    {
        "name": "write-full", "regs": {10: 1, 11: 0x2000, 12: MAX_OUTPUT, 17: 1},
        "memory": [],
    },
    {
        "name": "brk-query", "regs": {10: 0, 11: 0, 12: 0, 17: 3},
        "memory": [],
    },
    {
        "name": "brk-grow", "regs": {10: 0x4800, 11: 0, 12: 0, 17: 3},
        "memory": [],
    },
    {
        "name": "brk-below", "regs": {10: 0x1000, 11: 0, 12: 0, 17: 3},
        "memory": [],
    },
    {
        "name": "brk-above", "regs": {10: HEAP_BASE + MAX_HEAP + 4, 11: 0, 12: 0, 17: 3},
        "memory": [],
    },
    {
        "name": "brk-max", "regs": {10: HEAP_BASE + MAX_HEAP, 11: 0, 12: 0, 17: 3},
        "memory": [],
    },
    {
        "name": "unknown-syscall", "regs": {10: 0, 11: 0, 12: 0, 17: 99},
        "memory": [],
    },
    {
        "name": "exit-7", "regs": {10: 7, 11: 0, 12: 0, 17: 2},
        "memory": [],
    },
]


def build_host_records():
    records = []
    for case in HOST_CASES:
        machine = r147.Machine()
        machine.pc = BASE
        machine.write32(BASE, ECALL)
        machine.program_break = HEAP_BASE
        for address, value in case["memory"]:
            machine.write32(address, value)
        for index, value in case["regs"].items():
            machine.regs[index] = value
        output = bytearray()
        error, ret, exited, exit_code, pc = host_handle(machine, HEAP_BASE, output)
        records.append({
            "name": case["name"],
            "regs": [case["regs"].get(10, 0), case["regs"].get(11, 0),
                     case["regs"].get(12, 0), case["regs"].get(17, 0)],
            "memory": case["memory"],
            "error": error,
            "ret": ret,
            "exited": 1 if exited else 0,
            "exit_code": exit_code,
            "output_length": len(output),
            "output": bytes(output[:32]),
            "pc": pc,
        })
    return records


# ---------------------------------------------------------------------------
# 调试器用例
# ---------------------------------------------------------------------------

DEBUG_CASES = [
    ("stop-at-third", "\n".join([
        "    addi a0, x0, 1",
        "    addi a0, a0, 1",
        "    addi a0, a0, 1",
        "    ecall",
    ]), [BASE + 8], 0, 0, 0),
    ("start-at-breakpoint", "\n".join([
        "    addi a0, x0, 1",
        "    addi a0, a0, 1",
        "    addi a0, a0, 1",
        "    ecall",
    ]), [BASE], 0, 0, 0),
    ("step-limit", "\n".join([
        "    addi a0, x0, 1",
        "    addi a0, a0, 1",
        "    addi a0, a0, 1",
        "    ecall",
    ]), [], 0, 0, 2),
    ("runto", "\n".join([
        "    addi a0, x0, 1",
        "    addi a0, a0, 1",
        "    addi a0, a0, 1",
        "    ecall",
    ]), [], 1, BASE + 8, 0),
    ("runto-start", "\n".join([
        "    addi a0, x0, 1",
        "    addi a0, a0, 1",
        "    addi a0, a0, 1",
        "    ecall",
    ]), [], 1, BASE, 0),
    ("loop-entry", "\n".join([
        "    li t0, 4",
        "    li a0, 0",
        "loop:",
        "    addi a0, a0, 1",
        "    addi t0, t0, -1",
        "    bnez t0, loop",
        "    ecall",
    ]), [BASE + 8], 0, 0, 0),
    ("two-breakpoints", "\n".join([
        "    addi a0, x0, 1",
        "    addi a0, a0, 1",
        "    addi a0, a0, 1",
        "    ecall",
    ]), [BASE + 4, BASE + 8], 0, 0, 0),
    ("trap-wins", "    ebreak", [BASE], 0, 0, 0),
]


def build_debug_records():
    records = []
    for name, source, breakpoints, mode, target, max_steps in DEBUG_CASES:
        words = r149.assemble(source)
        machine = r147.Machine()
        machine.pc = BASE
        for index, word in enumerate(words):
            machine.write32(BASE + index * 4, word)
        if mode == 0:
            reason, pc, trap_reason, steps = debug_continue(machine, set(breakpoints), max_steps)
        else:
            reason, pc, trap_reason, steps = debug_runto(machine, target, set(breakpoints), max_steps)
        records.append({
            "name": name, "source": source, "breakpoints": breakpoints, "mode": mode,
            "target": target, "max_steps": max_steps, "reason": reason, "pc": pc,
            "trap_reason": trap_reason, "steps": steps,
            "registers": [machine.regs[i] & MASK for i in range(32)],
        })
    return records


# ---------------------------------------------------------------------------
# 输出
# ---------------------------------------------------------------------------

def cpp_string(text):
    out = []
    for ch in text:
        if ch == "\\":
            out.append("\\\\")
        elif ch == '"':
            out.append('\\"')
        elif ch == "\n":
            out.append("\\n")
        elif ch == "\r":
            out.append("\\r")
        elif ch == "\t":
            out.append("\\t")
        else:
            out.append(ch)
    return '"' + "".join(out) + '"'


def emit_u32(lines, values, indent="                "):
    chunks = []
    for start in range(0, len(values), 8):
        chunks.append(indent + ", ".join(f"0x{value:08X}u" for value in values[start:start + 8]))
    lines.append(",\n".join(chunks))


def main():
    hosts = build_host_records()
    debugs = build_debug_records()

    lines = []
    lines.append("// 由 tools/round150_oracle.py 生成，请勿手改。")
    lines.append("// 真值来源：Python 独立 ECALL 宿主 + 调试停止判定 + 第 147 轮参考解释器。")
    lines.append("// 重新生成：python tools/round150_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct Rv32HostCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Registers[4];")
    lines.append("        int MemoryCount;")
    lines.append("        Rv32AsmMemoryWord Memory[8];")
    lines.append("        const char* ExpectedError;")
    lines.append("        unsigned int ExpectedReturnValue;")
    lines.append("        int ExpectedExited;")
    lines.append("        unsigned int ExpectedExitCode;")
    lines.append("        int ExpectedOutputLength;")
    lines.append("        unsigned char ExpectedOutput[32];")
    lines.append("        unsigned int ExpectedPc;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Rv32DebugCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        const char* Source;")
    lines.append("        int BreakpointCount;")
    lines.append("        unsigned int Breakpoints[8];")
    lines.append("        int Mode;")
    lines.append("        unsigned int RunToAddress;")
    lines.append("        unsigned long long MaxSteps;")
    lines.append("        int ExpectedReason;")
    lines.append("        unsigned int ExpectedPc;")
    lines.append("        int ExpectedTrapReason;")
    lines.append("        unsigned long long ExpectedSteps;")
    lines.append("        unsigned int ExpectedRegisters[32];")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr Rv32HostCase Rv32HostCases[] = {")
    for case in hosts:
        memory = ", ".join(f"{{ 0x{address:08X}u, 0x{value:08X}u }}" for address, value in case["memory"])
        output = ", ".join(f"0x{value:02X}" for value in case["output"])
        lines.append("        // " + case["name"])
        lines.append("        {")
        lines.append("            " + cpp_string(case["name"]) + ", { " +
                     ", ".join(f"0x{value:08X}u" for value in case["regs"]) + " },")
        lines.append(f"            {len(case['memory'])}, {{ {memory} }},")
        lines.append(f"            {cpp_string(case['error'])}, 0x{case['ret']:08X}u, {case['exited']}, "
                     f"0x{case['exit_code']:08X}u,")
        lines.append(f"            {case['output_length']}, {{ {output} }},")
        lines.append(f"            0x{case['pc']:08X}u")
        lines.append("        },")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr Rv32DebugCase Rv32DebugCases[] = {")
    for case in debugs:
        breakpoints = ", ".join(f"0x{value:08X}u" for value in case["breakpoints"])
        lines.append("        // " + case["name"])
        lines.append("        {")
        lines.append(f"            {cpp_string(case['name'])}, {cpp_string(case['source'])},")
        lines.append(f"            {len(case['breakpoints'])}, {{ {breakpoints} }},")
        lines.append(f"            {case['mode']}, 0x{case['target']:08X}u, {case['max_steps']}ull,")
        lines.append(f"            {case['reason']}, 0x{case['pc']:08X}u, {case['trap_reason']}, {case['steps']}ull,")
        lines.append("            {")
        emit_u32(lines, case["registers"])
        lines.append("            }")
        lines.append("        },")
    lines.append("    };")
    lines.append("}  // namespace ASL::Test")
    lines.append("")

    with open("tests/Round150Vectors.h", "w", encoding="utf-8", newline="\n") as stream:
        stream.write("\n".join(lines))

    print(f"生成 {len(hosts)} 个宿主用例，{len(debugs)} 个调试用例")
    for case in hosts:
        print(f"  {case['name']:16s} error={case['error']:18s} ret=0x{case['ret']:08X} "
              f"out={case['output_length']} pc=0x{case['pc']:08X}")
    for case in debugs:
        print(f"  {case['name']:18s} reason={case['reason']} pc=0x{case['pc']:08X} "
              f"steps={case['steps']} trap={case['trap_reason']}")


if __name__ == "__main__":
    main()
