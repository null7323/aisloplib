# -*- coding: utf-8 -*-
"""第 149 轮独立 oracle：RV32IM 文本汇编器参考实现 + ELF32 写出参考实现。

与 C++ 实现完全独立：本文件按 RISC-V/ELF 规范从零实现"源码 -> 指令字"的
两遍式解析（标签、伪指令、操作数形式、错误分类），并复用第 147 轮已提交的
Python 参考解释器执行汇编产物，得到执行后的寄存器/内存真值。

输出：
  * tests/Round149Vectors.h —— 汇编向量 + 程序执行向量 + ELF 写出字节向量
"""

from __future__ import annotations

import re

import round147_oracle as r147

MASK = 0xFFFFFFFF
BASE = 0x1000

MAX_LABEL_LENGTH = 63


class AsmError(Exception):
    def __init__(self, code: str, line: int):
        super().__init__(f"{code} @ line {line}")
        self.code = code
        self.line = line


# ---------------------------------------------------------------------------
# 词法与操作数
# ---------------------------------------------------------------------------

IDENT_RE = re.compile(r"\s*([A-Za-z_.$][A-Za-z0-9_.$]*)\s*:\s*")
IDENT_FULL_RE = re.compile(r"[A-Za-z_.$][A-Za-z0-9_.$]*")
NUMBER_RE = re.compile(r"([+-]?)(0[xX][0-9a-fA-F]+|0[bB][01]+|[0-9]+)")
XREG_RE = re.compile(r"[xX]([0-9]+)")
MEM_RE = re.compile(r"([^()]*)\(([^()]*)\)")

ABI = {
    "zero": 0, "ra": 1, "sp": 2, "gp": 3, "tp": 4,
    "t0": 5, "t1": 6, "t2": 7, "s0": 8, "s1": 9,
    "a0": 10, "a1": 11, "a2": 12, "a3": 13, "a4": 14, "a5": 15, "a6": 16, "a7": 17,
    "s2": 18, "s3": 19, "s4": 20, "s5": 21, "s6": 22, "s7": 23, "s8": 24, "s9": 25,
    "s10": 26, "s11": 27, "t3": 28, "t4": 29, "t5": 30, "t6": 31,
}


def strip_comment(line: str) -> str:
    index = len(line)
    for marker in ("#", ";", "//"):
        position = line.find(marker)
        if position != -1:
            index = min(index, position)
    return line[:index]


def split_labels(text: str):
    labels = []
    while True:
        match = IDENT_RE.match(text)
        if not match:
            break
        labels.append(match.group(1))
        text = text[match.end():]
    return labels, text.strip()


def parse_number(token: str, line: int) -> int:
    text = token.strip()
    match = NUMBER_RE.fullmatch(text)
    if not match:
        raise AsmError("BadOperand", line)
    sign, body = match.group(1), match.group(2)
    lowered = body[:2].lower()
    if lowered == "0x":
        value = int(body, 16)
    elif lowered == "0b":
        value = int(body, 2)
    else:
        value = int(body, 10)
    return -value if sign == "-" else value


def parse_register(token: str, line: int) -> int:
    text = token.strip()
    match = XREG_RE.fullmatch(text)
    if match:
        index = int(match.group(1))
        if index > 31:
            raise AsmError("InvalidRegister", line)
        return index
    name = text.lower()
    if name in ABI:
        return ABI[name]
    raise AsmError("InvalidRegister", line)


def is_register(token: str) -> bool:
    text = token.strip()
    match = XREG_RE.fullmatch(text)
    if match:
        return int(match.group(1)) <= 31
    return text.lower() in ABI


def is_memory(token: str) -> bool:
    return MEM_RE.fullmatch(token.strip()) is not None


def parse_memory(token: str, line: int):
    match = MEM_RE.fullmatch(token.strip())
    if not match:
        raise AsmError("BadOperand", line)
    offset_text = match.group(1).strip()
    offset = 0 if not offset_text else parse_number(offset_text, line)
    base = parse_register(match.group(2), line)
    return base, offset


def parse_target(token: str, line: int, labels, offset: int) -> int:
    text = token.strip()
    if NUMBER_RE.fullmatch(text):
        return parse_number(text, line)
    if not IDENT_FULL_RE.fullmatch(text):
        raise AsmError("BadOperand", line)
    if text not in labels:
        raise AsmError("UnknownLabel", line)
    return labels[text] - offset


def check_imm12(value: int, line: int) -> int:
    if value < -2048 or value > 2047:
        raise AsmError("ImmediateOutOfRange", line)
    return value


def encode_branch(rs1: int, rs2: int, funct3: int, delta: int, line: int) -> int:
    if delta < -4096 or delta > 4094:
        raise AsmError("OffsetOutOfRange", line)
    if delta & 1:
        raise AsmError("UnalignedTarget", line)
    return r147.enc_b(delta, rs2, rs1, funct3, 0x63)


def encode_jump(rd: int, delta: int, line: int) -> int:
    if delta < -1048576 or delta > 1048574:
        raise AsmError("OffsetOutOfRange", line)
    if delta & 1:
        raise AsmError("UnalignedTarget", line)
    return r147.jal(rd, delta)


# 基础指令表：(形式, funct3, funct7, opcode)
SPECS = {
    "lui": ("upper", 0, 0, 0x37), "auipc": ("upper", 0, 0, 0x17),
    "jal": ("jump", 0, 0, 0x6F), "jalr": ("jalr", 0, 0, 0x67),
    "beq": ("branch", 0, 0, 0x63), "bne": ("branch", 1, 0, 0x63),
    "blt": ("branch", 4, 0, 0x63), "bge": ("branch", 5, 0, 0x63),
    "bltu": ("branch", 6, 0, 0x63), "bgeu": ("branch", 7, 0, 0x63),
    "lb": ("load", 0, 0, 0x03), "lh": ("load", 1, 0, 0x03), "lw": ("load", 2, 0, 0x03),
    "lbu": ("load", 4, 0, 0x03), "lhu": ("load", 5, 0, 0x03),
    "sb": ("store", 0, 0, 0x23), "sh": ("store", 1, 0, 0x23), "sw": ("store", 2, 0, 0x23),
    "addi": ("i", 0, 0, 0x13), "slti": ("i", 2, 0, 0x13), "sltiu": ("i", 3, 0, 0x13),
    "xori": ("i", 4, 0, 0x13), "ori": ("i", 6, 0, 0x13), "andi": ("i", 7, 0, 0x13),
    "slli": ("shift", 1, 0x00, 0x13), "srli": ("shift", 5, 0x00, 0x13),
    "srai": ("shift", 5, 0x20, 0x13),
    "add": ("r", 0, 0x00, 0x33), "sub": ("r", 0, 0x20, 0x33), "sll": ("r", 1, 0x00, 0x33),
    "slt": ("r", 2, 0x00, 0x33), "sltu": ("r", 3, 0x00, 0x33), "xor": ("r", 4, 0x00, 0x33),
    "srl": ("r", 5, 0x00, 0x33), "sra": ("r", 5, 0x20, 0x33), "or": ("r", 6, 0x00, 0x33),
    "and": ("r", 7, 0x00, 0x33), "mul": ("r", 0, 0x01, 0x33), "mulh": ("r", 1, 0x01, 0x33),
    "mulhsu": ("r", 2, 0x01, 0x33), "mulhu": ("r", 3, 0x01, 0x33),
    "div": ("r", 4, 0x01, 0x33), "divu": ("r", 5, 0x01, 0x33),
    "rem": ("r", 6, 0x01, 0x33), "remu": ("r", 7, 0x01, 0x33),
    "fence": ("fence", 0, 0, 0x0F), "fence.i": ("fence", 1, 0, 0x0F),
    "ecall": ("system", 0, 0, 0x73), "ebreak": ("system", 1, 0, 0x73),
}


def need(tokens, count, line):
    if len(tokens) != count:
        raise AsmError("BadOperand", line)


def encode_instruction(mn: str, tokens, line: int, labels, offset: int) -> int:
    # ---- 伪指令 ----
    if mn == "nop":
        need(tokens, 0, line)
        return r147.addi(0, 0, 0)
    if mn == "ret":
        need(tokens, 0, line)
        return r147.jalr(0, 1, 0)
    if mn in ("mv", "not", "neg", "seqz", "snez", "sltz", "sgtz"):
        need(tokens, 2, line)
        rd = parse_register(tokens[0], line)
        rs = parse_register(tokens[1], line)
        if mn == "mv":
            return r147.addi(rd, rs, 0)
        if mn == "not":
            return r147.xori(rd, rs, 0xFFF)
        if mn == "neg":
            return r147.sub(rd, 0, rs)
        if mn == "seqz":
            return r147.sltiu(rd, rs, 1)
        if mn == "snez":
            return r147.sltu(rd, 0, rs)
        if mn == "sltz":
            return r147.slt(rd, rs, 0)
        return r147.slt(rd, 0, rs)
    if mn == "li":
        need(tokens, 2, line)
        rd = parse_register(tokens[0], line)
        immediate = check_imm12(parse_number(tokens[1], line), line)
        return r147.addi(rd, 0, immediate)
    if mn == "j":
        need(tokens, 1, line)
        delta = parse_target(tokens[0], line, labels, offset)
        return encode_jump(0, delta, line)
    if mn == "jr":
        need(tokens, 1, line)
        return r147.jalr(0, parse_register(tokens[0], line), 0)
    if mn in ("beqz", "bnez", "blez", "bgez", "bltz", "bgtz"):
        need(tokens, 2, line)
        rs = parse_register(tokens[0], line)
        delta = parse_target(tokens[1], line, labels, offset)
        if mn == "beqz":
            return encode_branch(rs, 0, 0, delta, line)
        if mn == "bnez":
            return encode_branch(rs, 0, 1, delta, line)
        if mn == "blez":
            return encode_branch(0, rs, 5, delta, line)
        if mn == "bgez":
            return encode_branch(rs, 0, 5, delta, line)
        if mn == "bltz":
            return encode_branch(rs, 0, 4, delta, line)
        return encode_branch(0, rs, 4, delta, line)
    if mn in ("bgt", "ble", "bgtu", "bleu"):
        need(tokens, 3, line)
        rs1 = parse_register(tokens[0], line)
        rs2 = parse_register(tokens[1], line)
        delta = parse_target(tokens[2], line, labels, offset)
        if mn == "bgt":
            return encode_branch(rs2, rs1, 4, delta, line)
        if mn == "ble":
            return encode_branch(rs2, rs1, 5, delta, line)
        if mn == "bgtu":
            return encode_branch(rs2, rs1, 6, delta, line)
        return encode_branch(rs2, rs1, 7, delta, line)

    if mn not in SPECS:
        raise AsmError("UnknownMnemonic", line)
    form, funct3, funct7, opcode = SPECS[mn]

    if form == "r":
        need(tokens, 3, line)
        rd = parse_register(tokens[0], line)
        rs1 = parse_register(tokens[1], line)
        rs2 = parse_register(tokens[2], line)
        return r147.enc_r(funct7, rs2, rs1, funct3, rd, opcode)
    if form == "i":
        need(tokens, 3, line)
        rd = parse_register(tokens[0], line)
        rs1 = parse_register(tokens[1], line)
        immediate = check_imm12(parse_number(tokens[2], line), line)
        return r147.enc_i(immediate, rs1, funct3, rd, opcode)
    if form == "shift":
        need(tokens, 3, line)
        rd = parse_register(tokens[0], line)
        rs1 = parse_register(tokens[1], line)
        shift = parse_number(tokens[2], line)
        if shift < 0 or shift > 31:
            raise AsmError("ImmediateOutOfRange", line)
        return r147.enc_i((funct7 << 5) | shift, rs1, funct3, rd, opcode)
    if form == "load":
        need(tokens, 2, line)
        rd = parse_register(tokens[0], line)
        base, offset = parse_memory(tokens[1], line)
        check_imm12(offset, line)
        return r147.enc_i(offset, base, funct3, rd, opcode)
    if form == "store":
        need(tokens, 2, line)
        rs2 = parse_register(tokens[0], line)
        base, offset = parse_memory(tokens[1], line)
        check_imm12(offset, line)
        return r147.enc_s(offset, rs2, base, funct3, opcode)
    if form == "branch":
        need(tokens, 3, line)
        rs1 = parse_register(tokens[0], line)
        rs2 = parse_register(tokens[1], line)
        delta = parse_target(tokens[2], line, labels, offset)
        return encode_branch(rs1, rs2, funct3, delta, line)
    if form == "upper":
        need(tokens, 2, line)
        rd = parse_register(tokens[0], line)
        immediate = parse_number(tokens[1], line)
        if immediate < -524288 or immediate > 1048575:
            raise AsmError("ImmediateOutOfRange", line)
        return r147.enc_u(immediate & 0xFFFFF, rd, opcode)
    if form == "jump":
        rd = 1
        if len(tokens) == 2 and is_register(tokens[0]):
            rd = parse_register(tokens[0], line)
            target = tokens[1]
        elif len(tokens) == 1:
            target = tokens[0]
        else:
            raise AsmError("BadOperand", line)
        delta = parse_target(target, line, labels, offset)
        return encode_jump(rd, delta, line)
    if form == "jalr":
        rd = 1
        if len(tokens) == 1:
            if is_memory(tokens[0]):
                base, offset = parse_memory(tokens[0], line)
                check_imm12(offset, line)
                return r147.jalr(1, base, offset)
            rs1 = parse_register(tokens[0], line)
            return r147.jalr(1, rs1, 0)
        if len(tokens) == 2:
            rd = parse_register(tokens[0], line)
            if not is_memory(tokens[1]):
                raise AsmError("BadOperand", line)
            base, offset = parse_memory(tokens[1], line)
            check_imm12(offset, line)
            return r147.jalr(rd, base, offset)
        if len(tokens) == 3:
            rd = parse_register(tokens[0], line)
            rs1 = parse_register(tokens[1], line)
            immediate = check_imm12(parse_number(tokens[2], line), line)
            return r147.jalr(rd, rs1, immediate)
        raise AsmError("BadOperand", line)
    if form == "fence":
        need(tokens, 0, line)
        return 0x0000100F if funct3 == 1 else 0x0FF0000F
    # system
    need(tokens, 0, line)
    return 0x00100073 if funct3 == 1 else 0x00000073


def assemble(source: str):
    """两遍式汇编；成功返回指令字列表，失败抛 AsmError。"""
    lines = source.split("\n")
    labels = {}
    count = 0

    for line_number, raw in enumerate(lines, 1):
        names, rest = split_labels(strip_comment(raw))
        for name in names:
            if len(name) > MAX_LABEL_LENGTH:
                raise AsmError("LabelTooLong", line_number)
            if name in labels:
                raise AsmError("DuplicateLabel", line_number)
            labels[name] = count * 4
        if rest:
            count += 1

    words = []
    for line_number, raw in enumerate(lines, 1):
        _, rest = split_labels(strip_comment(raw))
        if not rest:
            continue
        parts = rest.split(None, 1)
        mnemonic = parts[0].lower()
        operands = parts[1] if len(parts) > 1 else ""
        tokens = [token.strip() for token in operands.split(",")] if operands.strip() else []
        words.append(encode_instruction(mnemonic, tokens, line_number, labels, len(words) * 4))
    return words


# ---------------------------------------------------------------------------
# 组装用例
# ---------------------------------------------------------------------------

SUCCESS_CASES = [
    ("empty", ""),
    ("labels-only", "start:\nend:\n"),
    ("nop-ret", "nop\nret\n"),
    ("r-types", "\n".join([
        "add a0, a1, a2", "sub a3, a4, a5", "sll a0, a1, a2", "slt a3, a4, a5",
        "sltu a0, a1, a2", "xor a3, a4, a5", "srl a0, a1, a2", "sra a3, a4, a5",
        "or a0, a1, a2", "and a3, a4, a5", "mul a0, a1, a2", "mulh a3, a4, a5",
        "mulhsu a0, a1, a2", "mulhu a3, a4, a5", "div a0, a1, a2", "divu a3, a4, a5",
        "rem a0, a1, a2", "remu a3, a4, a5"])),
    ("i-types", "\n".join([
        "addi x1, x2, 2047", "addi x3, x4, -2048", "slti x5, x6, -1", "sltiu x7, x8, 1",
        "xori x9, x10, 0x7FF", "ori x11, x12, -1024", "andi x13, x14, 0x0FF"])),
    ("shifts", "\n".join([
        "slli x1, x2, 0", "slli x3, x4, 31", "srli x5, x6, 17", "srai x7, x8, 3"])),
    ("loads-stores", "\n".join([
        "lb x1, 0(x2)", "lh x3, -2(sp)", "lw x4, 2047(x5)", "lbu x6, (x7)",
        "lhu x8, -2048(x9)", "sb x10, 4(x11)", "sh x12, -6(x13)", "sw x14, 0(x15)"])),
    ("branches", "\n".join([
        "start:", "beq x1, x2, start", "bne x3, x4, done", "blt x5, x6, done",
        "bge x7, x8, done", "bltu x9, x10, done", "bgeu x11, x12, done",
        "done:", "nop"])),
    ("jumps", "\n".join([
        "top:", "jal x1, top", "jal ra, top", "jal top", "jalr x5, 8(x6)",
        "jalr x7, x8, -4", "jalr x9", "jalr 0(x10)", "jr x11", "ret"])),
    ("upper", "\n".join([
        "lui x1, 0", "lui x2, 0xFFFFF", "lui x3, -1", "auipc x4, 0x12345",
        "auipc x5, -524288"])),
    ("pseudo-alu", "\n".join([
        "nop", "mv x1, x2", "not x3, x4", "neg x5, x6", "seqz x7, x8",
        "snez x9, x10", "sltz x11, x12", "sgtz x13, x14", "li x15, 2047",
        "li x16, -2048", "li x17, 0"])),
    ("pseudo-branch", "\n".join([
        "top:", "beqz x1, top", "bnez x2, top", "blez x3, top", "bgez x4, top",
        "bltz x5, top", "bgtz x6, top", "bgt x7, x8, top", "ble x9, x10, top",
        "bgtu x11, x12, top", "bleu x13, x14, top", "j top"])),
    ("abi-comments", "\n".join([
        "# 前导注释", "addi sp, sp, -16 ; 分配栈帧", "sw ra, 12(sp) // 保存返回地址",
        "ADDI A0, X1, 0x10", "lw t0, 0x10(s0)", "nop # 尾随注释"])),
    ("inline-labels", "\n".join([
        "a: b: c: nop", "d:", "e: addi x1, x2, 3", "f: g:"])),
    ("system", "fence\nfence.i\necall\nebreak\n"),
    ("numeric-target", "\n".join([
        "l1:", "beq x1, x2, 8", "j -4", "jal x1, 12", "jal 4", "jalr x2, -8(x3)"])),
    ("flow", "\n".join([
        "        li t0, 3", "loop:", "        addi t0, t0, -1", "        bnez t0, loop",
        "        j end", "end:", "        ret"])),
    ("multi-label-same-offset", "x:\ny:\nz:\naddi a0, x0, 1\nw:\nv:\n"),
    ("crlf", "nop\r\naddi x1, x2, 3\r\n"),
]

ERROR_CASES = [
    ("unknown-mnemonic", "frobnicate x1, x2"),
    ("missing-comma", "addi x1 x2, 3"),
    ("unclosed-memory", "lw x1, 8(x2"),
    ("no-paren-memory", "lw x1, x2"),
    ("invalid-register-number", "addi x32, x1, 0"),
    ("invalid-register-name", "addi foo, x1, 0"),
    ("empty-operand", "beq x1, , 4"),
    ("immediate-range-high", "addi x1, x2, 4096"),
    ("immediate-range-low", "addi x1, x2, -2049"),
    ("shift-range", "slli x1, x2, 32"),
    ("li-range", "li x1, 2048"),
    ("upper-range", "lui x1, 1048576"),
    ("unknown-label", "j nowhere"),
    ("duplicate-label", "a: nop\na: nop"),
    ("unaligned-target", "beq x1, x2, 3"),
    ("branch-range", "beq x1, x2, 8192"),
    ("jump-range", "jal x1, 2000000"),
    ("jalr-immediate-range", "jalr x1, x2, 3000"),
    ("jalr-memory-range", "jalr x1, 4000(x2)"),
    ("store-missing-paren", "sw x1, 4"),
    ("trailing-junk", "nop 1"),
    ("empty-hex", "addi x1, x2, 0x"),
    ("number-trailing-junk", "addi x1, x2, 12ab"),
    ("label-too-long", ("a" * 64) + ": nop"),
    ("late-error", "nop\naddi x1, x2, 3\nbogus"),
    ("ret-with-operand", "ret x1"),
    ("fence-with-operand", "fence x1"),
]

# ---------------------------------------------------------------------------
# 执行用例
# ---------------------------------------------------------------------------

PROGRAMS = [
    ("arith", "\n".join([
        "    li t0, 7",
        "    li t1, -3",
        "    add a0, t0, t1",
        "    sub a1, t0, t1",
        "    mul a2, t0, t1",
        "    div a3, t0, t1",
        "    rem a4, t0, t1",
        "    lui a5, 0x12345",
        "    slli a6, t0, 4",
        "    srai s0, t1, 1",
        "    slt s1, t1, t0",
        "    sltu s2, t1, t0",
        "    xori s3, t0, -1",
        "    addi a7, x0, 9",
        "    ecall",
    ]), 64, [], []),
    ("loop", "\n".join([
        "    li t0, 10",
        "    li a0, 0",
        "loop:",
        "    add a0, a0, t0",
        "    addi t0, t0, -1",
        "    bnez t0, loop",
        "    li a7, 1",
        "    ecall",
    ]), 128, [], []),
    ("call", "\n".join([
        "    li a0, 5",
        "    jal ra, double",
        "    li a7, 2",
        "    ecall",
        "double:",
        "    slli a0, a0, 1",
        "    ret",
    ]), 64, [], []),
    ("memory", "\n".join([
        "    lui t0, 0x2",
        "    li t1, 0x1FF",
        "    sb t1, 3(t0)",
        "    sh t1, 6(t0)",
        "    sw t1, 8(t0)",
        "    lb a0, 3(t0)",
        "    lbu a1, 3(t0)",
        "    lh a2, 6(t0)",
        "    lhu a3, 6(t0)",
        "    lw a4, 8(t0)",
        "    lw a5, 0(t0)",
        "    li a7, 3",
        "    ecall",
    ]), 64, [], [(0x2008, 0x000001FF), (0x2000, 0x00000000)]),
    ("branches", "\n".join([
        "    li t0, 0",
        "    li t1, 5",
        "    beqz t0, b1",
        "    li a0, 99",
        "b1:",
        "    bnez t1, b2",
        "    li a0, 98",
        "b2:",
        "    bltz t1, b3",
        "    li a1, 1",
        "b3:",
        "    bgez t1, b4",
        "    li a1, 2",
        "b4:",
        "    blez t0, b5",
        "    li a1, 3",
        "b5:",
        "    bgtz t1, b6",
        "    li a1, 4",
        "b6:",
        "    ble t0, t1, b7",
        "    li a1, 5",
        "b7:",
        "    bgt t1, t0, b8",
        "    li a1, 6",
        "b8:",
        "    bgeu t1, t0, b9",
        "    li a1, 7",
        "b9:",
        "    bltu t0, t1, b10",
        "    li a1, 8",
        "b10:",
        "    li a7, 4",
        "    ecall",
    ]), 128, [], []),
    ("pseudos", "\n".join([
        "    li t0, -5",
        "    li t1, 5",
        "    mv a0, t0",
        "    not a1, t0",
        "    neg a2, t0",
        "    seqz a3, x0",
        "    snez a4, t1",
        "    sltz a5, t0",
        "    sgtz a6, t1",
        "    j done",
        "    li a7, 77",
        "done:",
        "    li a7, 5",
        "    ecall",
    ]), 64, [], []),
    ("stack", "\n".join([
        "    addi sp, sp, -16",
        "    sw a0, 0(sp)",
        "    lw a1, 0(sp)",
        "    addi sp, sp, 16",
        "    li a7, 7",
        "    ecall",
    ]), 64, [(10, 0x12345678), (2, 0x8000)], [(0x7FF0, 0x12345678)]),
    ("numeric-target", "\n".join([
        "    li t0, 1",
        "    beq x0, x0, 8",
        "    li a0, 1",
        "    li a1, 2",
        "    j 8",
        "    li a2, 3",
        "    li a3, 4",
        "    jal 8",
        "    li a4, 5",
        "    li a5, 6",
        "    li a7, 6",
        "    ecall",
    ]), 64, [], []),
    ("fence-break", "\n".join([
        "    lui sp, 0x8",
        "    li t0, 0x234",
        "    sw t0, 0(sp)",
        "    fence",
        "    fence.i",
        "    addi t2, x0, 1",
        "    ebreak",
    ]), 32, [], []),
]


def run_program(source, max_steps, initial_registers, initial_memory):
    words = assemble(source)
    machine = r147.Machine()
    for index, value in initial_registers:
        machine.regs[index] = value & MASK
    machine.regs[0] = 0
    for address, value in initial_memory:
        machine.write32(address, value)
    machine.pc = BASE
    for index, word in enumerate(words):
        machine.write32(BASE + index * 4, word)
    reason, pc, steps = machine.run(max_steps)
    return words, machine, reason, pc, steps


# ---------------------------------------------------------------------------
# ELF 写出参考
# ---------------------------------------------------------------------------

def put16(blob, offset, value):
    blob[offset] = value & 0xFF
    blob[offset + 1] = (value >> 8) & 0xFF


def put32(blob, offset, value):
    for index in range(4):
        blob[offset + index] = (value >> (8 * index)) & 0xFF


def build_executable(words, load_address, entry):
    data_offset = 52 + 32
    size = data_offset + len(words) * 4
    blob = bytearray(size)
    blob[0] = 0x7F
    blob[1] = ord("E")
    blob[2] = ord("L")
    blob[3] = ord("F")
    blob[4] = 1
    blob[5] = 1
    blob[6] = 1
    put16(blob, 16, 2)
    put16(blob, 18, 243)
    put32(blob, 20, 1)
    put32(blob, 24, entry)
    put32(blob, 28, 52)
    put16(blob, 40, 52)
    put16(blob, 42, 32)
    put16(blob, 44, 1)
    header = 52
    put32(blob, header + 0, 1)
    put32(blob, header + 4, data_offset)
    put32(blob, header + 8, load_address)
    put32(blob, header + 12, 0)
    put32(blob, header + 16, len(words) * 4)
    put32(blob, header + 20, len(words) * 4)
    put32(blob, header + 24, 5)
    put32(blob, header + 28, 4)
    for index, word in enumerate(words):
        put32(blob, data_offset + index * 4, word)
    return bytes(blob)


WRITER_CASES = [
    ("elf-one-word", [0x00000013], 0x1000, 0x1000),
    ("elf-three-words", [0x00100093, 0x00200113, 0x00208063], 0x8000, 0x8000),
    ("elf-eight-words", [0x00100093, 0x00200113, 0x00208063, 0x00000013,
                         0xFFF00093, 0x00A00113, 0x00B00193, 0x00000073], 0x2000, 0x2000),
]


# ---------------------------------------------------------------------------
# 输出
# ---------------------------------------------------------------------------

def cpp_string(text: str) -> str:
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


def emit_u32_array(lines, values, indent="                "):
    chunks = []
    for start in range(0, len(values), 8):
        chunk = ", ".join(f"0x{value:08X}u" for value in values[start:start + 8])
        chunks.append(indent + chunk)
    lines.append(",\n".join(chunks))


def main():
    asm_cases = []
    for name, source in SUCCESS_CASES:
        words = assemble(source)
        asm_cases.append({"name": name, "source": source, "error": "None", "line": 0, "words": words})
    for name, source in ERROR_CASES:
        try:
            assemble(source)
        except AsmError as error:
            asm_cases.append({"name": name, "source": source, "error": error.code,
                              "line": error.line, "words": []})
        else:
            raise SystemExit(f"错误用例未触发: {name}")

    programs = []
    for name, source, max_steps, initial_registers, initial_memory in PROGRAMS:
        words, machine, reason, pc, steps = run_program(source, max_steps, initial_registers, initial_memory)
        registers = [machine.regs[i] & MASK for i in range(32)]
        probes = [(address, machine.read32(address) & MASK) for address, _ in initial_memory]
        programs.append({
            "name": name, "source": source, "max_steps": max_steps, "words": words,
            "initial_registers": initial_registers, "initial_memory": initial_memory,
            "reason": reason, "pc": pc, "steps": steps, "ecall": machine.regs[17],
            "registers": registers, "probes": probes,
        })

    lines = []
    lines.append("// 由 tools/round149_oracle.py 生成，请勿手改。")
    lines.append("// 真值来源：Python 独立汇编器 + 第 147 轮 Python 参考解释器 + ELF32 构造器。")
    lines.append("// 重新生成：python tools/round149_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct Rv32AsmCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        const char* Source;")
    lines.append("        const char* ExpectedError;")
    lines.append("        int ExpectedErrorLine;")
    lines.append("        int WordCount;")
    lines.append("        unsigned int Words[48];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Rv32AsmMemoryWord final")
    lines.append("    {")
    lines.append("        unsigned int Address;")
    lines.append("        unsigned int Value;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Rv32AsmProgramCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        const char* Source;")
    lines.append("        int MaxSteps;")
    lines.append("        unsigned int InitialRegisters[32];")
    lines.append("        int InitialMemoryCount;")
    lines.append("        Rv32AsmMemoryWord InitialMemory[8];")
    lines.append("        int ExpectedReason;")
    lines.append("        unsigned int ExpectedPc;")
    lines.append("        unsigned long long ExpectedSteps;")
    lines.append("        unsigned int ExpectedEcallNumber;")
    lines.append("        unsigned int ExpectedRegisters[32];")
    lines.append("        int ProbeCount;")
    lines.append("        Rv32AsmMemoryWord Probes[8];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Rv32ElfWriteCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        int WordCount;")
    lines.append("        unsigned int Words[8];")
    lines.append("        unsigned int LoadAddress;")
    lines.append("        unsigned int Entry;")
    lines.append("        int ExpectedSize;")
    lines.append("        unsigned char Expected[160];")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr Rv32AsmCase Rv32AsmCases[] = {")
    for case in asm_cases:
        lines.append("        // " + case["name"])
        lines.append("        {")
        lines.append(f"            {cpp_string(case['name'])}, {cpp_string(case['source'])},")
        lines.append(f"            {cpp_string(case['error'])}, {case['line']}, {len(case['words'])},")
        if case["words"]:
            lines.append("            {")
            emit_u32_array(lines, case["words"])
            lines.append("            }")
        else:
            lines.append("            { 0 }")
        lines.append("        },")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr Rv32AsmProgramCase Rv32AsmProgramCases[] = {")
    for case in programs:
        initial_registers = [0] * 32
        for index, value in case["initial_registers"]:
            initial_registers[index] = value & MASK
        initial_memory = ", ".join(f"{{ 0x{address:08X}u, 0x{value:08X}u }}"
                                   for address, value in case["initial_memory"])
        probes = ", ".join(f"{{ 0x{address:08X}u, 0x{value:08X}u }}" for address, value in case["probes"])
        lines.append("        // " + case["name"])
        lines.append("        {")
        lines.append(f"            {cpp_string(case['name'])}, {cpp_string(case['source'])}, {case['max_steps']},")
        lines.append("            {")
        emit_u32_array(lines, initial_registers)
        lines.append("            },")
        lines.append(f"            {len(case['initial_memory'])}, {{ {initial_memory} }},")
        lines.append(f"            {case['reason']}, 0x{case['pc']:08X}u, {case['steps']}ull, "
                     f"0x{case['ecall']:08X}u,")
        lines.append("            {")
        emit_u32_array(lines, case["registers"])
        lines.append("            },")
        lines.append(f"            {len(case['probes'])}, {{ {probes} }}")
        lines.append("        },")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr Rv32ElfWriteCase Rv32ElfWriteCases[] = {")
    for name, words, load, entry in WRITER_CASES:
        blob = build_executable(words, load, entry)
        word_text = ", ".join(f"0x{word:08X}u" for word in words)
        byte_lines = []
        for start in range(0, len(blob), 16):
            byte_lines.append("                " + ", ".join(f"0x{value:02X}" for value in blob[start:start + 16]))
        lines.append("        // " + name)
        lines.append("        {")
        lines.append(f"            {cpp_string(name)}, {len(words)}, {{ {word_text} }},")
        lines.append(f"            0x{load:08X}u, 0x{entry:08X}u, {len(blob)},")
        lines.append("            {")
        lines.append(",\n".join(byte_lines))
        lines.append("            }")
        lines.append("        },")
    lines.append("    };")
    lines.append("}  // namespace ASL::Test")
    lines.append("")

    with open("tests/Round149Vectors.h", "w", encoding="utf-8", newline="\n") as stream:
        stream.write("\n".join(lines))

    total_words = sum(len(case["words"]) for case in asm_cases)
    print(f"生成 {len(asm_cases)} 个汇编用例（{total_words} 条指令），"
          f"{len(programs)} 个执行用例，{len(WRITER_CASES)} 个 ELF 写出用例")
    for case in programs:
        print(f"  {case['name']:14s} insns={len(case['words']):2d} reason={case['reason']} "
              f"steps={case['steps']:2d} pc=0x{case['pc']:08X} a0=0x{case['registers'][10]:08X}")


if __name__ == "__main__":
    main()
