# -*- coding: utf-8 -*-
"""第 148 轮独立 oracle：RV32IM 反汇编参考实现 + ELF32 映像构造器。

与 C++ 实现完全独立：本文件按 RISC-V/ELF 规范从零实现解码与 ELF 布局，
只共享"输入指令字/文件字节"与"期望输出"。

输出：
  * tests/Round148Vectors.h —— 反汇编向量 + ELF 装载向量
"""

from __future__ import annotations

import random
import struct

MASK = 0xFFFFFFFF


def u32(value: int) -> int:
    return value & MASK


def sext(bits: int, width: int) -> int:
    bits &= (1 << width) - 1
    if bits & (1 << (width - 1)):
        return bits - (1 << width)
    return bits


# ---------------------------------------------------------------------------
# 指令编码器（与反汇编器互为逆向，供生成"合法输入"用）
# ---------------------------------------------------------------------------

def enc_r(funct7, rs2, rs1, funct3, rd, opcode):
    return u32(((funct7 & 0x7F) << 25) | ((rs2 & 0x1F) << 20) | ((rs1 & 0x1F) << 15)
               | ((funct3 & 7) << 12) | ((rd & 0x1F) << 7) | (opcode & 0x7F))


def enc_i(imm, rs1, funct3, rd, opcode):
    return u32(((imm & 0xFFF) << 20) | ((rs1 & 0x1F) << 15) | ((funct3 & 7) << 12)
               | ((rd & 0x1F) << 7) | (opcode & 0x7F))


def enc_s(imm, rs2, rs1, funct3, opcode):
    imm &= 0xFFF
    return u32((((imm >> 5) & 0x7F) << 25) | ((rs2 & 0x1F) << 20) | ((rs1 & 0x1F) << 15)
               | ((funct3 & 7) << 12) | ((imm & 0x1F) << 7) | (opcode & 0x7F))


def enc_b(imm, rs2, rs1, funct3, opcode):
    imm &= 0x1FFF
    return u32((((imm >> 12) & 1) << 31) | (((imm >> 5) & 0x3F) << 25) | ((rs2 & 0x1F) << 20)
               | ((rs1 & 0x1F) << 15) | ((funct3 & 7) << 12) | (((imm >> 1) & 0xF) << 8)
               | (((imm >> 11) & 1) << 7) | (opcode & 0x7F))


def enc_u(imm20, rd, opcode):
    return u32(((imm20 & 0xFFFFF) << 12) | ((rd & 0x1F) << 7) | (opcode & 0x7F))


def enc_j(imm, rd, opcode):
    imm &= 0x1FFFFF
    return u32((((imm >> 20) & 1) << 31) | (((imm >> 1) & 0x3FF) << 21)
               | (((imm >> 11) & 1) << 20) | (((imm >> 12) & 0xFF) << 12)
               | ((rd & 0x1F) << 7) | (opcode & 0x7F))


def lui(rd, imm20): return enc_u(imm20, rd, 0x37)
def auipc(rd, imm20): return enc_u(imm20, rd, 0x17)
def jal(rd, off): return enc_j(off, rd, 0x6F)
def jalr(rd, rs1, off): return enc_i(off, rs1, 0, rd, 0x67)
def beq(a, b, off): return enc_b(off, b, a, 0, 0x63)
def bne(a, b, off): return enc_b(off, b, a, 1, 0x63)
def blt(a, b, off): return enc_b(off, b, a, 4, 0x63)
def bge(a, b, off): return enc_b(off, b, a, 5, 0x63)
def bltu(a, b, off): return enc_b(off, b, a, 6, 0x63)
def bgeu(a, b, off): return enc_b(off, b, a, 7, 0x63)
def lb(rd, rs1, off): return enc_i(off, rs1, 0, rd, 0x03)
def lh(rd, rs1, off): return enc_i(off, rs1, 1, rd, 0x03)
def lw(rd, rs1, off): return enc_i(off, rs1, 2, rd, 0x03)
def lbu(rd, rs1, off): return enc_i(off, rs1, 4, rd, 0x03)
def lhu(rd, rs1, off): return enc_i(off, rs1, 5, rd, 0x03)
def sb(rs2, rs1, off): return enc_s(off, rs2, rs1, 0, 0x23)
def sh(rs2, rs1, off): return enc_s(off, rs2, rs1, 1, 0x23)
def sw(rs2, rs1, off): return enc_s(off, rs2, rs1, 2, 0x23)
def addi(rd, rs1, imm): return enc_i(imm, rs1, 0, rd, 0x13)
def slti(rd, rs1, imm): return enc_i(imm, rs1, 2, rd, 0x13)
def sltiu(rd, rs1, imm): return enc_i(imm, rs1, 3, rd, 0x13)
def xori(rd, rs1, imm): return enc_i(imm, rs1, 4, rd, 0x13)
def ori(rd, rs1, imm): return enc_i(imm, rs1, 6, rd, 0x13)
def andi(rd, rs1, imm): return enc_i(imm, rs1, 7, rd, 0x13)
def slli(rd, rs1, sh): return enc_i(sh, rs1, 1, rd, 0x13)
def srli(rd, rs1, sh): return enc_i(sh, rs1, 5, rd, 0x13)
def srai(rd, rs1, sh): return enc_i((0x20 << 5) | sh, rs1, 5, rd, 0x13)
def add(rd, rs1, rs2): return enc_r(0x00, rs2, rs1, 0, rd, 0x33)
def sub(rd, rs1, rs2): return enc_r(0x20, rs2, rs1, 0, rd, 0x33)
def sll(rd, rs1, rs2): return enc_r(0x00, rs2, rs1, 1, rd, 0x33)
def slt(rd, rs1, rs2): return enc_r(0x00, rs2, rs1, 2, rd, 0x33)
def sltu(rd, rs1, rs2): return enc_r(0x00, rs2, rs1, 3, rd, 0x33)
def xor(rd, rs1, rs2): return enc_r(0x00, rs2, rs1, 4, rd, 0x33)
def srl(rd, rs1, rs2): return enc_r(0x00, rs2, rs1, 5, rd, 0x33)
def sra(rd, rs1, rs2): return enc_r(0x20, rs2, rs1, 5, rd, 0x33)
def or_(rd, rs1, rs2): return enc_r(0x00, rs2, rs1, 6, rd, 0x33)
def and_(rd, rs1, rs2): return enc_r(0x00, rs2, rs1, 7, rd, 0x33)
def mul(rd, rs1, rs2): return enc_r(0x01, rs2, rs1, 0, rd, 0x33)
def mulh(rd, rs1, rs2): return enc_r(0x01, rs2, rs1, 1, rd, 0x33)
def mulhsu(rd, rs1, rs2): return enc_r(0x01, rs2, rs1, 2, rd, 0x33)
def mulhu(rd, rs1, rs2): return enc_r(0x01, rs2, rs1, 3, rd, 0x33)
def div(rd, rs1, rs2): return enc_r(0x01, rs2, rs1, 4, rd, 0x33)
def divu(rd, rs1, rs2): return enc_r(0x01, rs2, rs1, 5, rd, 0x33)
def rem(rd, rs1, rs2): return enc_r(0x01, rs2, rs1, 6, rd, 0x33)
def remu(rd, rs1, rs2): return enc_r(0x01, rs2, rs1, 7, rd, 0x33)


ECALL = 0x00000073
EBREAK = 0x00100073
FENCE = 0x0FF0000F
FENCE_I = 0x0000100F


# ---------------------------------------------------------------------------
# 反汇编参考实现（与 C++ Disassemble 逐条对齐的合法性口径）
# ---------------------------------------------------------------------------

def imm_i(word: int) -> int:
    return u32(sext((word >> 20) & 0xFFF, 12))


def imm_s(word: int) -> int:
    return u32(sext(((word >> 25) << 5) | ((word >> 7) & 0x1F), 12))


def imm_b(word: int) -> int:
    bits = (((word >> 31) & 1) << 12) | (((word >> 7) & 1) << 11) \
        | (((word >> 25) & 0x3F) << 5) | (((word >> 8) & 0xF) << 1)
    return u32(sext(bits, 13))


def imm_j(word: int) -> int:
    bits = (((word >> 31) & 1) << 20) | (((word >> 12) & 0xFF) << 12) \
        | (((word >> 20) & 1) << 11) | (((word >> 21) & 0x3FF) << 1)
    return u32(sext(bits, 21))


def decode_word(word: int):
    """返回 (legal, name, rd, rs1, rs2, immediate)。"""
    word = u32(word)
    opcode = word & 0x7F
    rd = (word >> 7) & 0x1F
    funct3 = (word >> 12) & 7
    rs1 = (word >> 15) & 0x1F
    rs2 = (word >> 20) & 0x1F
    funct7 = (word >> 25) & 0x7F
    legal = False
    name = "ILLEGAL"
    immediate = 0

    if opcode == 0x37:
        legal, name, immediate = True, "LUI", word & 0xFFFFF000
    elif opcode == 0x17:
        legal, name, immediate = True, "AUIPC", word & 0xFFFFF000
    elif opcode == 0x6F:
        legal, name, immediate = True, "JAL", imm_j(word)
    elif opcode == 0x67:
        if funct3 == 0:
            legal, name, immediate = True, "JALR", imm_i(word)
    elif opcode == 0x63:
        table = {0: "BEQ", 1: "BNE", 4: "BLT", 5: "BGE", 6: "BLTU", 7: "BGEU"}
        if funct3 in table:
            legal, name, immediate = True, table[funct3], imm_b(word)
    elif opcode == 0x03:
        table = {0: "LB", 1: "LH", 2: "LW", 4: "LBU", 5: "LHU"}
        if funct3 in table:
            legal, name, immediate = True, table[funct3], imm_i(word)
    elif opcode == 0x23:
        table = {0: "SB", 1: "SH", 2: "SW"}
        if funct3 in table:
            legal, name, immediate = True, table[funct3], imm_s(word)
    elif opcode == 0x13:
        if funct3 == 0:
            legal, name, immediate = True, "ADDI", imm_i(word)
        elif funct3 == 1:
            if funct7 == 0:
                legal, name, immediate = True, "SLLI", rs2
        elif funct3 == 2:
            legal, name, immediate = True, "SLTI", imm_i(word)
        elif funct3 == 3:
            legal, name, immediate = True, "SLTIU", imm_i(word)
        elif funct3 == 4:
            legal, name, immediate = True, "XORI", imm_i(word)
        elif funct3 == 5:
            if funct7 == 0x00:
                legal, name, immediate = True, "SRLI", rs2
            elif funct7 == 0x20:
                legal, name, immediate = True, "SRAI", rs2
        elif funct3 == 6:
            legal, name, immediate = True, "ORI", imm_i(word)
        else:
            legal, name, immediate = True, "ANDI", imm_i(word)
    elif opcode == 0x33:
        if funct7 == 0x01:
            table = {0: "MUL", 1: "MULH", 2: "MULHSU", 3: "MULHU",
                     4: "DIV", 5: "DIVU", 6: "REM", 7: "REMU"}
            legal, name = True, table[funct3]
        elif funct7 == 0x00:
            table = {0: "ADD", 1: "SLL", 2: "SLT", 3: "SLTU",
                     4: "XOR", 5: "SRL", 6: "OR", 7: "AND"}
            legal, name = True, table[funct3]
        elif funct7 == 0x20:
            if funct3 == 0:
                legal, name = True, "SUB"
            elif funct3 == 5:
                legal, name = True, "SRA"
    elif opcode == 0x0F:
        if funct3 == 0:
            legal, name = True, "FENCE"
        elif funct3 == 1:
            legal, name = True, "FENCE.I"
    elif opcode == 0x73:
        if word == ECALL:
            legal, name = True, "ECALL"
        elif word == EBREAK:
            legal, name = True, "EBREAK"

    return (1 if legal else 0, name, rd, rs1, rs2, u32(immediate))


def _rand_reg(rng): return rng.randrange(32)
def _rand_imm12(rng): return rng.randrange(-2048, 2048)
def _rand_off(rng, bits): return rng.randrange(-(1 << (bits - 1)), 1 << (bits - 1), 2)
def _rand_shift(rng): return rng.randrange(32)


LEGAL_ENCODERS = [
    lambda r: lui(_rand_reg(r), r.getrandbits(20)),
    lambda r: auipc(_rand_reg(r), r.getrandbits(20)),
    lambda r: jal(_rand_reg(r), _rand_off(r, 21)),
    lambda r: jalr(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: beq(_rand_reg(r), _rand_reg(r), _rand_off(r, 13)),
    lambda r: bne(_rand_reg(r), _rand_reg(r), _rand_off(r, 13)),
    lambda r: blt(_rand_reg(r), _rand_reg(r), _rand_off(r, 13)),
    lambda r: bge(_rand_reg(r), _rand_reg(r), _rand_off(r, 13)),
    lambda r: bltu(_rand_reg(r), _rand_reg(r), _rand_off(r, 13)),
    lambda r: bgeu(_rand_reg(r), _rand_reg(r), _rand_off(r, 13)),
    lambda r: lb(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: lh(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: lw(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: lbu(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: lhu(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: sb(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: sh(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: sw(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: addi(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: slti(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: sltiu(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: xori(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: ori(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: andi(_rand_reg(r), _rand_reg(r), _rand_imm12(r)),
    lambda r: slli(_rand_reg(r), _rand_reg(r), _rand_shift(r)),
    lambda r: srli(_rand_reg(r), _rand_reg(r), _rand_shift(r)),
    lambda r: srai(_rand_reg(r), _rand_reg(r), _rand_shift(r)),
    lambda r: add(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: sub(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: sll(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: slt(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: sltu(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: xor(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: srl(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: sra(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: or_(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: and_(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: mul(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: mulh(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: mulhsu(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: mulhu(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: div(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: divu(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: rem(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: remu(_rand_reg(r), _rand_reg(r), _rand_reg(r)),
    lambda r: FENCE,
    lambda r: FENCE_I,
]


def gen_decode_words():
    rng = random.Random(0x1485EED)
    words = []
    for encoder in LEGAL_ENCODERS:
        words.append(encoder(rng))
    for _ in range(500):
        words.append(LEGAL_ENCODERS[rng.randrange(len(LEGAL_ENCODERS))](rng))
    for _ in range(700):
        words.append(rng.getrandbits(32))

    targeted = [
        ECALL, EBREAK, FENCE, FENCE_I,
        enc_b(0, 1, 2, 2, 0x63), enc_b(0, 1, 2, 3, 0x63),
        enc_i(0, 1, 3, 2, 0x03), enc_i(0, 1, 6, 2, 0x03), enc_i(0, 1, 7, 2, 0x03),
        enc_s(0, 2, 1, 3, 0x23), enc_s(0, 2, 1, 7, 0x23),
        enc_r(0x20, 2, 1, 1, 3, 0x33),
        enc_r(0x02, 2, 1, 0, 3, 0x33),
        enc_i((0x20 << 5) | 3, 1, 1, 3, 0x13),
        enc_i((0x40 << 5) | 3, 1, 5, 3, 0x13),
        enc_i(0, 1, 1, 3, 0x67),
        enc_i(0, 1, 1, 3, 0x73),
        lui(1, 0), lui(31, 0xFFFFF),
        auipc(1, 0xFFFFF), auipc(17, 0x80000),
        addi(1, 2, -2048), addi(1, 2, 2047),
        sw(31, 30, -2048), lw(31, 30, 2047),
        srai(31, 30, 31), srli(1, 2, 0), slli(3, 4, 31),
        jal(31, -1048576), jal(1, 1048574),
        beq(31, 30, -4096), bgeu(1, 2, 4094),
    ]
    for opcode in range(128):
        targeted.append(opcode)
    targeted.append(0xFFFFFFFF)
    targeted.append(0x00000000)
    words.extend(targeted)
    return words


# ---------------------------------------------------------------------------
# ELF32 构造器
# ---------------------------------------------------------------------------

def _elf_header(entry, phoff, phnum, e_type=2, machine=243, elf_class=1,
                data_encoding=1, ident_version=1, version=1, ehsize=52,
                phentsize=32, magic=b"\x7fELF"):
    ident = bytearray(16)
    ident[0:4] = magic
    ident[4] = elf_class
    ident[5] = data_encoding
    ident[6] = ident_version
    body = struct.pack("<HHIIIIIHHHHHH", e_type, machine, version, entry, phoff,
                       0, 0, ehsize, phentsize, phnum, 40, 0, 0)
    return bytes(ident) + body


def _phdr(p_type, p_offset, p_vaddr, p_filesz, p_memsz, p_flags=5, p_align=4):
    return struct.pack("<IIIIIIII", p_type, p_offset, p_vaddr, p_vaddr,
                       p_filesz, p_memsz, p_flags, p_align)


def build_elf(segments, entry=0x1000, **hdr):
    count = len(segments)
    phentsize = hdr.get("phentsize", 32)
    cursor = 52 + count * 32
    phdrs = bytearray()
    payload = bytearray()
    parsed = []
    for segment in segments:
        data = segment.get("data", b"")
        memsz = segment.get("memsz", len(data))
        flags = segment.get("flags", 5)
        phdrs += _phdr(segment.get("type", 1), cursor, segment["vaddr"],
                       len(data), memsz, flags)
        if segment.get("type", 1) == 1:
            parsed.append({"vaddr": segment["vaddr"], "offset": cursor,
                           "filesz": len(data), "memsz": memsz, "flags": flags})
        payload += data
        cursor += len(data)
    header = _elf_header(entry=entry, phoff=hdr.get("phoff", 52),
                         phnum=hdr.get("phnum", count),
                         e_type=hdr.get("e_type", 2),
                         machine=hdr.get("machine", 243),
                         elf_class=hdr.get("elf_class", 1),
                         data_encoding=hdr.get("data_encoding", 1),
                         ident_version=hdr.get("ident_version", 1),
                         version=hdr.get("version", 1),
                         ehsize=hdr.get("ehsize", 52),
                         phentsize=phentsize,
                         magic=hdr.get("magic", b"\x7fELF"))
    return header + bytes(phdrs) + bytes(payload), parsed


def patch16(blob, offset, value):
    data = bytearray(blob)
    struct.pack_into("<H", data, offset, value)
    return bytes(data)


def patch32(blob, offset, value):
    data = bytearray(blob)
    struct.pack_into("<I", data, offset, value)
    return bytes(data)


def memory_probes(blob, parsed, limit=12):
    memory = {}
    for segment in parsed:
        for i in range(segment["filesz"]):
            memory[segment["vaddr"] + i] = blob[segment["offset"] + i]
        for i in range(segment["filesz"], segment["memsz"]):
            memory[segment["vaddr"] + i] = 0
    probes = []
    seen = set()

    def add(address):
        if len(probes) < limit and address not in seen:
            seen.add(address)
            probes.append((address, memory.get(address, 0)))

    for segment in parsed:
        if segment["memsz"] == 0:
            continue
        add(segment["vaddr"])
        add(segment["vaddr"] + segment["memsz"] - 1)
        if 0 < segment["filesz"] < segment["memsz"]:
            add(segment["vaddr"] + segment["filesz"])
    return probes


def success_case(name, blob, entry, parsed):
    return {"name": name, "data": blob, "error": "None", "entry": entry,
            "segments": parsed, "probes": memory_probes(blob, parsed)}


def error_case(name, blob, error):
    return {"name": name, "data": blob, "error": error, "entry": 0,
            "segments": [], "probes": []}


def gen_elf_cases():
    cases = []

    blob, parsed = build_elf(
        [{"vaddr": 0x10000, "data": bytes(range(16)), "flags": 5}], entry=0x10000)
    cases.append(success_case("single-load", blob, 0x10000, parsed))

    blob, parsed = build_elf(
        [{"vaddr": 0x1000, "data": bytes([0x13, 0x00, 0x00, 0x00, 0x73, 0x00, 0x00, 0x00]), "flags": 5},
         {"vaddr": 0x2000, "data": bytes([1, 2, 3, 4]), "flags": 6},
         {"vaddr": 0x3000, "data": bytes([0xAA, 0xBB]), "memsz": 8, "flags": 3}],
        entry=0x1000)
    cases.append(success_case("multi-with-bss", blob, 0x1000, parsed))

    blob, parsed = build_elf(
        [{"vaddr": 0x4000, "data": b"", "memsz": 16, "flags": 3}], entry=0x4000)
    cases.append(success_case("bss-only", blob, 0x4000, parsed))

    blob, parsed = build_elf(
        [{"vaddr": 0x8000, "data": bytes([0x37, 0x01, 0x02, 0x00]), "flags": 5}],
        entry=0x8000, e_type=3)
    cases.append(success_case("et-dyn", blob, 0x8000, parsed))

    blob, parsed = build_elf(
        [{"vaddr": 0x9000, "type": 4, "data": b"note", "memsz": 4},
         {"vaddr": 0xA000, "data": bytes([9, 8, 7]), "flags": 6}],
        entry=0xA000)
    cases.append(success_case("ignores-non-load", blob, 0xA000, parsed))

    blob, parsed = build_elf([], entry=0x1234, phnum=0, phentsize=0, phoff=0)
    cases.append(success_case("no-program-headers", blob, 0x1234, parsed))

    blob, parsed = build_elf(
        [{"vaddr": 0xB000, "data": b"", "memsz": 0, "flags": 4}], entry=0xB000)
    cases.append(success_case("zero-size-segment", blob, 0xB000, parsed))

    many = [{"vaddr": 0x10000 + i * 0x1000, "data": bytes([i]), "flags": 5}
            for i in range(16)]
    blob, parsed = build_elf(many, entry=0x10000)
    cases.append(success_case("sixteen-segments", blob, 0x10000, parsed))

    valid, _ = build_elf(
        [{"vaddr": 0x1000, "data": bytes(range(16)), "flags": 5}], entry=0x1000)

    cases.append(error_case("truncated-header", valid[:51], "BufferTooSmall"))
    cases.append(error_case("empty-buffer", b"", "BufferTooSmall"))

    bad = bytearray(valid)
    bad[0] = 0
    cases.append(error_case("bad-magic", bytes(bad), "BadMagic"))
    cases.append(error_case("not-elf32", _patch_byte(valid, 4, 2), "NotElf32"))
    cases.append(error_case("not-little-endian", _patch_byte(valid, 5, 2), "NotLittleEndian"))
    cases.append(error_case("bad-ident-version", _patch_byte(valid, 6, 0), "BadIdentVersion"))
    cases.append(error_case("bad-file-type", patch16(valid, 16, 1), "BadFileType"))
    cases.append(error_case("bad-machine", patch16(valid, 18, 40), "BadMachine"))
    cases.append(error_case("bad-version", patch32(valid, 20, 0), "BadVersion"))
    cases.append(error_case("bad-ehsize", patch16(valid, 40, 0), "BadHeaderSize"))
    cases.append(error_case("bad-phentsize", patch16(valid, 42, 16), "BadProgramHeaderSize"))
    cases.append(error_case("too-many-segments", patch16(valid, 44, 17), "TooManySegments"))
    cases.append(error_case("phdr-out-of-range", patch32(valid, 28, 0xFFFFFF00),
                            "ProgramHeaderTableOutOfRange"))

    overrun, _ = build_elf(
        [{"vaddr": 0x1000, "data": bytes(range(8)), "memsz": 4, "flags": 5}], entry=0x1000)
    cases.append(error_case("filesz-gt-memsz", overrun, "SegmentFileSizeExceedsMemory"))

    cases.append(error_case("segment-out-of-range", patch32(valid, 56, 0xFFF0),
                            "SegmentDataOutOfRange"))

    overflow, _ = build_elf(
        [{"vaddr": 0xFFFFFFF0, "data": bytes(range(8)), "memsz": 0x20, "flags": 5}],
        entry=0xFFFFFFF0)
    cases.append(error_case("vaddr-overflow", overflow, "SegmentAddressOverflow"))
    return cases


def _patch_byte(blob, offset, value):
    data = bytearray(blob)
    data[offset] = value
    return bytes(data)


# ---------------------------------------------------------------------------
# 输出
# ---------------------------------------------------------------------------

def emit_vector_strings(values):
    chunks = []
    for start in range(0, len(values), 16):
        chunk = ", ".join(f"0x{v:02X}" for v in values[start:start + 16])
        chunks.append("                " + chunk)
    return ",\n".join(chunks)


def main():
    decode_words = gen_decode_words()
    elf_cases = gen_elf_cases()

    lines = []
    lines.append("// 由 tools/round148_oracle.py 生成，请勿手改。")
    lines.append("// 真值来源：Python 独立 RV32IM 反汇编器 + ELF32 构造器。")
    lines.append("// 重新生成：python tools/round148_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct Rv32DecodeCase final")
    lines.append("    {")
    lines.append("        unsigned int Word;")
    lines.append("        int Legal;")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Rd;")
    lines.append("        unsigned int Rs1;")
    lines.append("        unsigned int Rs2;")
    lines.append("        unsigned int Immediate;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Rv32ElfSegmentCase final")
    lines.append("    {")
    lines.append("        unsigned int VirtualAddress;")
    lines.append("        unsigned int FileOffset;")
    lines.append("        unsigned int FileSize;")
    lines.append("        unsigned int MemorySize;")
    lines.append("        unsigned int Flags;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Rv32ElfProbe final")
    lines.append("    {")
    lines.append("        unsigned int Address;")
    lines.append("        unsigned int Value;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Rv32ElfCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        int DataSize;")
    lines.append("        unsigned char Data[1024];")
    lines.append("        const char* ExpectedError;")
    lines.append("        unsigned int ExpectedEntry;")
    lines.append("        int ExpectedSegmentCount;")
    lines.append("        Rv32ElfSegmentCase Segments[16];")
    lines.append("        int ProbeCount;")
    lines.append("        Rv32ElfProbe Probes[12];")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr Rv32DecodeCase Rv32DecodeCases[] = {")
    for word in decode_words:
        legal, name, rd, rs1, rs2, immediate = decode_word(word)
        lines.append(f"        {{ 0x{word:08X}u, {legal}, \"{name}\", {rd}, {rs1}, {rs2}, "
                     f"0x{immediate:08X}u }},")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr Rv32ElfCase Rv32ElfCases[] = {")
    for case in elf_cases:
        lines.append("        // " + case["name"])
        lines.append("        {")
        lines.append(f"            \"{case['name']}\", {len(case['data'])}, {{")
        if case["data"]:
            lines.append(emit_vector_strings(case["data"]))
        lines.append("            },")
        lines.append(f"            \"{case['error']}\", 0x{case['entry']:08X}u, "
                     f"{len(case['segments'])}, {{")
        for segment in case["segments"]:
            lines.append(f"                {{ 0x{segment['vaddr']:08X}u, 0x{segment['offset']:08X}u, "
                         f"{segment['filesz']}, {segment['memsz']}, {segment['flags']} }},")
        lines.append("            },")
        lines.append(f"            {len(case['probes'])}, {{")
        for address, value in case["probes"]:
            lines.append(f"                {{ 0x{address:08X}u, 0x{value:02X}u }},")
        lines.append("            },")
        lines.append("        },")
    lines.append("    };")
    lines.append("}  // namespace ASL::Test")
    lines.append("")

    with open("tests/Round148Vectors.h", "w", encoding="utf-8", newline="\n") as stream:
        stream.write("\n".join(lines))

    print(f"生成反汇编向量 {len(decode_words)} 条，ELF 用例 {len(elf_cases)} 个")
    for case in elf_cases:
        print(f"  {case['name']:24s} bytes={len(case['data']):4d} "
              f"error={case['error']:28s} segs={len(case['segments'])} "
              f"probes={len(case['probes'])}")


if __name__ == "__main__":
    main()
