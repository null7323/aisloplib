# -*- coding: utf-8 -*-
"""第 147 轮独立 oracle：RV32IM 参考解释器 + 随机测试程序生成器。

与 C++ 实现完全独立：本文件按 RISC-V 规范从零实现编码/解码/执行，
只共享"输入程序"（由本文件编码）与"最终状态"（由本文件计算）。

输出：tests/Round147Vectors.h
"""

from __future__ import annotations

import random

MASK = 0xFFFFFFFF
BASE = 0x1000          # 程序装载地址
STACK = 0x8000         # 数据区
MAX_STEPS = 4000

# 陷阱原因（与 C++ 枚举逐值对应）
TRAP_NONE = 0
TRAP_ECALL = 1
TRAP_BREAK = 2
TRAP_STEP = 3
TRAP_ILLEGAL = 4
TRAP_MISALIGNED = 5


def u32(value: int) -> int:
    return value & MASK


def s32(value: int) -> int:
    value &= MASK
    return value - (1 << 32) if value & 0x80000000 else value


def sext(value: int, bits: int) -> int:
    value &= (1 << bits) - 1
    return value - (1 << bits) if value & (1 << (bits - 1)) else value


# ---------------------------------------------------------------------------
# 编码器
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
def slli(rd, rs1, sh): return enc_i(sh & 0x1F, rs1, 1, rd, 0x13)
def srli(rd, rs1, sh): return enc_i(sh & 0x1F, rs1, 5, rd, 0x13)
def srai(rd, rs1, sh): return enc_i(0x400 | (sh & 0x1F), rs1, 5, rd, 0x13)
def add(rd, a, b): return enc_r(0x00, b, a, 0, rd, 0x33)
def sub(rd, a, b): return enc_r(0x20, b, a, 0, rd, 0x33)
def sll(rd, a, b): return enc_r(0x00, b, a, 1, rd, 0x33)
def slt(rd, a, b): return enc_r(0x00, b, a, 2, rd, 0x33)
def sltu(rd, a, b): return enc_r(0x00, b, a, 3, rd, 0x33)
def xor(rd, a, b): return enc_r(0x00, b, a, 4, rd, 0x33)
def srl(rd, a, b): return enc_r(0x00, b, a, 5, rd, 0x33)
def sra(rd, a, b): return enc_r(0x20, b, a, 5, rd, 0x33)
def or_(rd, a, b): return enc_r(0x00, b, a, 6, rd, 0x33)
def and_(rd, a, b): return enc_r(0x00, b, a, 7, rd, 0x33)
def mul(rd, a, b): return enc_r(0x01, b, a, 0, rd, 0x33)
def mulh(rd, a, b): return enc_r(0x01, b, a, 1, rd, 0x33)
def mulhsu(rd, a, b): return enc_r(0x01, b, a, 2, rd, 0x33)
def mulhu(rd, a, b): return enc_r(0x01, b, a, 3, rd, 0x33)
def div(rd, a, b): return enc_r(0x01, b, a, 4, rd, 0x33)
def divu(rd, a, b): return enc_r(0x01, b, a, 5, rd, 0x33)
def rem(rd, a, b): return enc_r(0x01, b, a, 6, rd, 0x33)
def remu(rd, a, b): return enc_r(0x01, b, a, 7, rd, 0x33)
ECALL = 0x00000073
EBREAK = 0x00100073
FENCE = 0x0FF0000F


# ---------------------------------------------------------------------------
# 参考模拟器
# ---------------------------------------------------------------------------

class Machine:
    def __init__(self):
        self.regs = [0] * 32
        self.pc = 0
        self.mem = {}
        self.steps = 0

    # --- 内存 ---
    def read8(self, address):
        return self.mem.get(address & MASK, 0)

    def read16(self, address):
        return self.read8(address) | (self.read8(address + 1) << 8)

    def read32(self, address):
        return (self.read8(address) | (self.read8(address + 1) << 8)
                | (self.read8(address + 2) << 16) | (self.read8(address + 3) << 24))

    def write8(self, address, value):
        self.mem[address & MASK] = value & 0xFF

    def write16(self, address, value):
        self.write8(address, value)
        self.write8(address + 1, value >> 8)

    def write32(self, address, value):
        for i in range(4):
            self.write8(address + i, value >> (8 * i))

    def set_reg(self, index, value):
        if index != 0:
            self.regs[index] = u32(value)

    # --- 执行 ---
    def step(self):
        """执行一条；返回 None 表示继续，否则返回 (reason, pc)。"""
        if self.pc & 3:
            return (TRAP_MISALIGNED, self.pc)
        insn = self.read32(self.pc)
        pc = self.pc
        opcode = insn & 0x7F
        rd = (insn >> 7) & 0x1F
        funct3 = (insn >> 12) & 7
        rs1 = (insn >> 15) & 0x1F
        rs2 = (insn >> 20) & 0x1F
        funct7 = insn >> 25
        nxt = u32(pc + 4)
        result = 0
        write = False

        def imm_i():
            return sext(insn >> 20, 12)

        if opcode == 0x37:  # LUI
            result, write = insn & 0xFFFFF000, True
        elif opcode == 0x17:  # AUIPC
            result, write = u32(pc + (insn & 0xFFFFF000)), True
        elif opcode == 0x6F:  # JAL
            bits = (((insn >> 31) & 1) << 20) | (((insn >> 12) & 0xFF) << 12) \
                   | (((insn >> 20) & 1) << 11) | (((insn >> 21) & 0x3FF) << 1)
            result, write = u32(pc + 4), True
            nxt = u32(pc + sext(bits, 21))
        elif opcode == 0x67:  # JALR
            if funct3 != 0:
                return (TRAP_ILLEGAL, pc)
            result, write = u32(pc + 4), True
            nxt = u32((self.regs[rs1] + imm_i()) & ~1)
        elif opcode == 0x63:  # BRANCH
            if funct3 in (2, 3):
                return (TRAP_ILLEGAL, pc)
            a, b = self.regs[rs1], self.regs[rs2]
            taken = {
                0: a == b,
                1: a != b,
                4: s32(a) < s32(b),
                5: s32(a) >= s32(b),
                6: a < b,
                7: a >= b,
            }[funct3]
            if taken:
                bits = (((insn >> 31) & 1) << 12) | (((insn >> 7) & 1) << 11) \
                       | (((insn >> 25) & 0x3F) << 5) | (((insn >> 8) & 0xF) << 1)
                nxt = u32(pc + sext(bits, 13))
        elif opcode == 0x03:  # LOAD
            if funct3 in (3, 6, 7):
                return (TRAP_ILLEGAL, pc)
            addr = u32(self.regs[rs1] + imm_i())
            if funct3 == 0:
                result = u32(sext(self.read8(addr), 8))
            elif funct3 == 1:
                result = u32(sext(self.read16(addr), 16))
            elif funct3 == 2:
                result = self.read32(addr)
            elif funct3 == 4:
                result = self.read8(addr)
            else:
                result = self.read16(addr)
            write = True
        elif opcode == 0x23:  # STORE
            if funct3 > 2:
                return (TRAP_ILLEGAL, pc)
            bits = ((insn >> 25) << 5) | ((insn >> 7) & 0x1F)
            addr = u32(self.regs[rs1] + sext(bits, 12))
            if funct3 == 0:
                self.write8(addr, self.regs[rs2])
            elif funct3 == 1:
                self.write16(addr, self.regs[rs2])
            else:
                self.write32(addr, self.regs[rs2])
        elif opcode == 0x13:  # OP-IMM
            imm = imm_i()
            sh = rs2
            if funct3 == 0:
                result = u32(self.regs[rs1] + imm)
            elif funct3 == 1:
                if funct7 != 0x00:
                    return (TRAP_ILLEGAL, pc)
                result = u32(self.regs[rs1] << sh)
            elif funct3 == 2:
                result = 1 if s32(self.regs[rs1]) < s32(imm) else 0
            elif funct3 == 3:
                # SLTIU 是**无符号**比较：立即数先符号扩展再按 32 位无符号解释
                result = 1 if self.regs[rs1] < (imm & MASK) else 0
            elif funct3 == 4:
                result = self.regs[rs1] ^ imm
            elif funct3 == 5:
                if funct7 == 0x00:
                    result = self.regs[rs1] >> sh
                elif funct7 == 0x20:
                    result = u32(s32(self.regs[rs1]) >> sh)
                else:
                    return (TRAP_ILLEGAL, pc)
            elif funct3 == 6:
                result = self.regs[rs1] | imm
            else:
                result = self.regs[rs1] & imm
            write = True
        elif opcode == 0x33:  # OP
            a, b = self.regs[rs1], self.regs[rs2]
            sh = b & 0x1F
            if funct7 == 0x00:
                table = {
                    0: lambda: u32(a + b),
                    1: lambda: u32(a << sh),
                    2: lambda: 1 if s32(a) < s32(b) else 0,
                    3: lambda: 1 if a < b else 0,
                    4: lambda: a ^ b,
                    5: lambda: a >> sh,
                    6: lambda: a | b,
                    7: lambda: a & b,
                }
                result = table[funct3]()
            elif funct7 == 0x20:
                if funct3 == 0:
                    result = u32(a - b)
                elif funct3 == 5:
                    result = u32(s32(a) >> sh)
                else:
                    return (TRAP_ILLEGAL, pc)
            elif funct7 == 0x01:
                if funct3 == 0:
                    result = u32(a * b)
                elif funct3 == 1:
                    result = u32((s32(a) * s32(b)) >> 32)
                elif funct3 == 2:
                    result = u32((s32(a) * b) >> 32)
                elif funct3 == 3:
                    result = u32((a * b) >> 32)
                elif funct3 == 4:
                    if b == 0:
                        result = MASK
                    elif a == 0x80000000 and b == MASK:
                        result = 0x80000000
                    else:
                        q = abs(s32(a)) // abs(s32(b))
                        result = u32(q if (s32(a) < 0) == (s32(b) < 0) else -q)
                elif funct3 == 5:
                    result = MASK if b == 0 else a // b
                elif funct3 == 6:
                    if b == 0:
                        result = a
                    elif a == 0x80000000 and b == MASK:
                        result = 0
                    else:
                        q = abs(s32(a)) // abs(s32(b))
                        q = q if (s32(a) < 0) == (s32(b) < 0) else -q
                        result = u32(s32(a) - q * s32(b))
                else:
                    result = a if b == 0 else a % b
            else:
                return (TRAP_ILLEGAL, pc)
            write = True
        elif opcode == 0x0F:  # FENCE
            if funct3 > 1:
                return (TRAP_ILLEGAL, pc)
        elif opcode == 0x73:  # SYSTEM
            if insn == ECALL:
                return (TRAP_ECALL, pc)
            if insn == EBREAK:
                return (TRAP_BREAK, pc)
            return (TRAP_ILLEGAL, pc)
        else:
            return (TRAP_ILLEGAL, pc)

        if write and rd != 0:
            self.regs[rd] = u32(result)
        self.pc = nxt
        self.steps += 1
        return None

    def run(self, max_steps):
        executed = 0
        while True:
            if executed >= max_steps:
                return (TRAP_STEP, self.pc, executed)
            trapped = self.step()
            if trapped is not None:
                reason, pc = trapped
                return (reason, pc, executed)
            executed += 1


# ---------------------------------------------------------------------------
# 测试程序生成
# ---------------------------------------------------------------------------

EDGE_VALUES = [0, 1, 2, 3, 7, 31, 32, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF,
               0xFFFFFFFE, 0x55555555, 0xAAAAAAAA, 0x00010000, 0xFFFF0000]


def rand_value(rng):
    return rng.choice(EDGE_VALUES) if rng.random() < 0.55 else rng.getrandbits(32)


ALU_R = [add, sub, sll, slt, sltu, xor, srl, sra, or_, and_]
ALU_I = [addi, xori, ori, andi]


def gen_alu(rng, count):
    out = []
    for _ in range(count):
        kind = rng.random()
        rd = rng.randint(1, 31)
        rs1 = rng.randint(0, 31)
        rs2 = rng.randint(0, 31)
        if kind < 0.45:
            out.append(rng.choice(ALU_R)(rd, rs1, rs2))
        elif kind < 0.70:
            out.append(rng.choice(ALU_I)(rd, rs1, rng.randint(-2048, 2047)))
        elif kind < 0.78:
            out.append(slti(rd, rs1, rng.randint(-2048, 2047)))
        elif kind < 0.86:
            out.append(sltiu(rd, rs1, rng.randint(-2048, 2047)))
        elif kind < 0.94:
            out.append(rng.choice([slli, srli, srai])(rd, rs1, rng.randint(0, 31)))
        elif kind < 0.97:
            out.append(lui(rd, rng.getrandbits(20)))
        else:
            out.append(auipc(rd, rng.getrandbits(20)))
    out.append(ECALL)
    return out


def gen_muldiv(rng, count):
    out = []
    ops = [mul, mulh, mulhsu, mulhu, div, divu, rem, remu]
    for _ in range(count):
        rd = rng.randint(1, 31)
        rs1 = rng.randint(1, 8)          # 前 8 个寄存器放边界值
        rs2 = rng.randint(1, 8)
        out.append(rng.choice(ops)(rd, rs1, rs2))
        if rng.random() < 0.2:
            out.append(addi(rd, rd, rng.randint(-7, 7)))
    out.append(ECALL)
    return out


def gen_memory(rng, count):
    out = []
    bases = [3, 4, 5, 6]
    for base in bases:
        # STACK=0x8000 超出 addi 的 12 位立即数范围，必须用 LUI 建立高位
        out.append(lui(base, STACK >> 12))
        out.append(addi(base, base, (STACK & 0xFFF) + base * 64))
    for _ in range(count):
        kind = rng.random()
        rd = rng.randint(10, 31)
        rs2 = rng.choice([7, 8, 9])      # 值是随机初值，避免整片内存写成 0
        base = rng.choice(bases)
        off = rng.randint(-96, 96)
        if kind < 0.45:
            out.append(rng.choice([sb, sh, sw])(rs2, base, off))
            if rng.random() < 0.7:      # 立即回读同一地址，锁定读写一致性
                out.append(rng.choice([lb, lh, lw, lbu, lhu])(rd, base, off))
        elif kind < 0.85:
            out.append(rng.choice([lb, lh, lw, lbu, lhu])(rd, base, off))
        else:
            out.append(addi(rd, rd, rng.randint(-16, 16)))
    out.append(ECALL)
    return out


def gen_branch(rng, count):
    total = count + 1  # 最后一条是 ECALL
    out = []
    for i in range(count):
        kind = rng.random()
        rd = rng.randint(0, 31)
        rs1 = rng.randint(0, 31)
        rs2 = rng.randint(0, 31)
        remaining = total - 1 - i          # 可跳过的指令数（不含 ECALL 本身）
        if remaining <= 0:
            out.append(addi(rd, rs1, 1))
            continue
        if kind < 0.55:
            skip = rng.randint(0, remaining)
            op = rng.choice([beq, bne, blt, bge, bltu, bgeu])
            out.append(op(rs1, rs2, skip * 4))
        elif kind < 0.75:
            skip = rng.randint(0, remaining)
            out.append(jal(rng.choice([0, 0, rd]), skip * 4))
        else:
            out.append(rng.choice(ALU_R + ALU_I + [mul])(rd, rs1, rs2) if rng.random() < 0.3
                       else addi(rd, rs1, rng.randint(-2048, 2047)))
    out.append(ECALL)
    return out


def gen_mixed(rng, count):
    out = []
    for _ in range(count):
        roll = rng.random()
        rd = rng.randint(1, 31)
        rs1 = rng.randint(0, 31)
        rs2 = rng.randint(0, 31)
        if roll < 0.30:
            out.append(rng.choice(ALU_R)(rd, rs1, rs2))
        elif roll < 0.42:
            out.append(rng.choice(ALU_I)(rd, rs1, rng.randint(-2048, 2047)))
        elif roll < 0.52:
            out.append(rng.choice([mul, mulh, mulhsu, mulhu, div, divu, rem, remu])(rd, rs1, rs2))
        elif roll < 0.62:
            out.append(rng.choice([lb, lh, lw, lbu, lhu])(rd, 3, rng.randint(-32, 255)))
        elif roll < 0.72:
            out.append(rng.choice([sb, sh, sw])(rs2, 4, rng.randint(-32, 255)))
        elif roll < 0.78:
            out.append(rng.choice([slli, srli, srai])(rd, rs1, rng.randint(0, 31)))
        elif roll < 0.84:
            out.append(lui(rd, rng.getrandbits(20)))
        elif roll < 0.90:
            out.append(auipc(rd, rng.getrandbits(20)))
        elif roll < 0.95:
            out.append(addi(rd, rs1, rng.randint(-2048, 2047)))
        else:
            out.append(add(rd, rs1, rs2))
    out.append(ECALL)
    return out


def initial_registers(rng, kind):
    regs = {}
    if kind == "muldiv":
        for index in range(1, 9):
            regs[index] = rng.choice(EDGE_VALUES)
    elif kind == "memory":
        regs[2] = STACK + 512
        for index in range(3, 7):
            regs[index] = STACK + index * 64
        for index in range(7, 10):
            regs[index] = rand_value(rng)
    count = rng.randint(4, 8)
    while len(regs) < count:
        index = rng.randint(1, 31)
        if index not in regs:
            regs[index] = rand_value(rng)
    return sorted(regs.items())


def build_program(instructions, start_pc, initial, max_steps=MAX_STEPS):
    machine = Machine()
    for offset, word in enumerate(instructions):
        machine.write32(start_pc + offset * 4, word)
    machine.pc = start_pc
    for index, value in initial:
        machine.set_reg(index, value)
    reason, pc, steps = machine.run(max_steps)
    memory_words = [(STACK + 64 * i, machine.read32(STACK + 64 * i)) for i in range(8)]
    return machine, reason, pc, steps, memory_words


def emit_case(name, instructions, initial, max_steps=MAX_STEPS):
    machine, reason, pc, steps, memory_words = build_program(
        instructions, BASE, initial, max_steps)
    return {
        "name": name,
        "start": BASE,
        "instructions": instructions,
        "initial": initial,
        "regs": machine.regs,
        "memory": memory_words,
        "reason": reason,
        "pc": pc,
        "max_steps": max_steps,
        "steps": steps,
        "ecall": machine.regs[17],
    }


def gen_cases():
    rng = random.Random(0x1475EED)
    cases = []
    for i in range(8):
        insns = gen_alu(rng, 48)
        cases.append(emit_case(f"alu{i}", insns, initial_registers(rng, "alu")))
    for i in range(8):
        insns = gen_muldiv(rng, 40)
        cases.append(emit_case(f"muldiv{i}", insns, initial_registers(rng, "muldiv")))
    for i in range(8):
        insns = gen_memory(rng, 24)
        cases.append(emit_case(f"memory{i}", insns, initial_registers(rng, "memory")))
    for i in range(8):
        insns = gen_branch(rng, 40)
        cases.append(emit_case(f"branch{i}", insns, initial_registers(rng, "branch")))
    for i in range(8):
        insns = gen_mixed(rng, 44)
        cases.append(emit_case(f"mixed{i}", insns, initial_registers(rng, "mixed")))

    # 定向陷阱用例
    cases.append(emit_case("illegal", [addi(1, 0, 1), 0xFFFFFFFF], [(1, 0)]))
    cases.append(emit_case("illegal-zero", [addi(1, 0, 1), 0x00000000], []))
    cases.append(emit_case("ebreak", [addi(1, 0, 5), EBREAK], []))
    cases.append(emit_case("ecall-number", [addi(17, 0, 93), ECALL], []))
    cases.append(emit_case("fence", [FENCE, 0x0000100F, addi(1, 0, 7), ECALL], []))
    cases.append(emit_case("jalr-misaligned",
                           [auipc(5, 0), addi(5, 5, 4), jalr(0, 5, 2)], []))
    cases.append(emit_case("step-limit", [jal(0, 0)], [], 1000))
    # 未对齐访存（本模拟器按字节支持，不是陷阱）
    cases.append(emit_case("unaligned-access",
                           [addi(5, 0, STACK + 3), addi(6, 0, 0x11223344),
                            sw(6, 5, 0), lw(7, 5, 0), lbu(8, 5, 1), lhu(9, 5, 1),
                            ECALL], []))
    return cases


ANCHOR_ENCODINGS = [
    ("addi x1,x0,1", addi(1, 0, 1), 0x00100093),
    ("lui x2,0x12345", lui(2, 0x12345), 0x12345137),
    ("add x3,x1,x2", add(3, 1, 2), 0x002081B3),
    ("sw x3,8(x2)", sw(3, 2, 8), 0x00312423),
    ("jal x1,0", jal(1, 0), 0x000000EF),
    ("beq x1,x2,0", beq(1, 2, 0), 0x00208063),
    ("srai x1,x2,3", srai(1, 2, 3), 0x40315093),
    ("lw x5,-4(x6)", lw(5, 6, -4), 0xFFC32283),
]


def main():
    for name, encoded, expected in ANCHOR_ENCODINGS:
        if encoded != expected:
            raise SystemExit(f"编码锚点不一致: {name} got 0x{encoded:08X} want 0x{expected:08X}")

    cases = gen_cases()
    lines = []
    lines.append("// 由 tools/round147_oracle.py 生成，请勿手改。")
    lines.append("// 真值来源：Python 独立 RV32IM 参考解释器，与 C++ 实现完全独立。")
    lines.append("// 重新生成：python tools/round147_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct Rv32InitReg final { int Index; unsigned int Value; };")
    lines.append("    struct Rv32MemWord final { unsigned int Address; unsigned int Value; };")
    lines.append("    struct Rv32Case final")
    lines.append("    {")
    lines.append("        unsigned int StartPc;")
    lines.append("        int InstructionCount;")
    lines.append("        unsigned int Instructions[64];")
    lines.append("        int InitialCount;")
    lines.append("        Rv32InitReg Initial[8];")
    lines.append("        unsigned int ExpectedRegs[32];")
    lines.append("        int MemoryCount;")
    lines.append("        Rv32MemWord Memory[8];")
    lines.append("        int ExpectedReason;")
    lines.append("        unsigned int ExpectedPc;")
    lines.append("        unsigned long long MaxSteps;")
    lines.append("        unsigned int ExpectedEcallNumber;")
    lines.append("        unsigned long long ExpectedSteps;")
    lines.append("    };")
    lines.append("")
    lines.append("    inline constexpr Rv32Case Rv32Cases[] = {")
    for case in cases:
        insns = ", ".join(f"0x{word:08X}u" for word in case["instructions"])
        initial = ", ".join(f"{{ {index}, 0x{value:08X}u }}" for index, value in case["initial"])
        regs = ", ".join(f"0x{value:08X}u" for value in case["regs"])
        memory = ", ".join(f"{{ 0x{address:08X}u, 0x{value:08X}u }}" for address, value in case["memory"])
        lines.append("        // " + case["name"])
        lines.append("        {")
        lines.append(f"            0x{case['start']:08X}u, {len(case['instructions'])}, {{ {insns} }},")
        lines.append(f"            {len(case['initial'])}, {{ {initial} }},")
        lines.append(f"            {{ {regs} }},")
        lines.append(f"            {len(case['memory'])}, {{ {memory} }},")
        lines.append(f"            {case['reason']}, 0x{case['pc']:08X}u, "
                     f"{case['max_steps']}ull, 0x{case['ecall']:08X}u, {case['steps']}ull")
        lines.append("        },")
    lines.append("    };")
    lines.append("}  // namespace ASL::Test")
    lines.append("")

    with open("tests/Round147Vectors.h", "w", encoding="utf-8", newline="\n") as stream:
        stream.write("\n".join(lines))

    print(f"生成 {len(cases)} 个用例")
    for case in cases:
        print(f"  {case['name']:18s} insns={len(case['instructions']):3d} "
              f"reason={case['reason']} steps={case['steps']} pc=0x{case['pc']:08X}")


if __name__ == "__main__":
    main()
