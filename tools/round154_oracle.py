#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 154 轮独立 oracle：Rv32CodeBuilder（程序化代码构建器）。

策略
----
1. 从零实现一份 Python 构建器模型（标签 + 前向 fixup 链 + 粘滞错误），
   B/J 立即数拆位也独立手写，并用第 147 轮参考编码器做全域抽样对拍；
2. 另实现一份**朴素两遍**构建器（先定位后编码，无 fixup 链），
   对所有合法程序与模型逐字对拍 —— 两种算法互为独立实现；
3. 手工用例再交给第 149 轮的 Python 汇编器，比较“文本汇编”与
   “构建器发射”的机器码，验证标签/分支语义一致；
4. 可执行用例用第 147 轮参考解释器跑出期望退出码；
5. 隐藏模糊：500 段随机合法程序只做模型 vs 朴素两遍对拍，不写入向量。

生成 tests/Round154Vectors.h，运行方式：
    python tools/round154_oracle.py
"""

from __future__ import annotations

import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import round147_oracle as r147  # noqa: E402
import round149_oracle as r149  # noqa: E402

MASK = 0xFFFFFFFF

# 与 C++ 侧 Rv32CodeBuilderError 的数值一一对应。
ERR_NONE = 0
ERR_INSTRUCTION_OVERFLOW = 1
ERR_TOO_MANY_LABELS = 2
ERR_TOO_MANY_FIXUPS = 3
ERR_UNKNOWN_LABEL = 4
ERR_DUPLICATE_BIND = 5
ERR_OFFSET_OUT_OF_RANGE = 6
ERR_UNBOUND_LABEL = 7
ERR_INVALID_LABEL = 8

# 与 C++ 侧 Rv32BuilderOp.Op 的数值一一对应。
OP_EMIT = 0
OP_LABEL = 1
OP_BIND = 2
OP_JAL = 3
OP_BRANCH = 4
OP_J = 5
OP_FINALIZE = 6

# 容量档位（与 C++ 侧调度一致）。
PROFILES = {
    0: (256, 64, 256),   # 常规容量
    1: (8, 4, 4),        # 少量标签/fixup
    2: (4, 2, 2),        # 极小容量
}

MAX_STORED_OPS = 48
MAX_STORED_WORDS = 64


# ---------------------------------------------------------------------------
# 独立编码（B/J 立即数拆位手写，并与 r147 全域抽样对拍）
# ---------------------------------------------------------------------------

def encode_b(offset, rs2, rs1, funct3, opcode=0x63):
    imm = offset & 0x1FFF
    return ((((imm >> 12) & 1) << 31)
            | (((imm >> 5) & 0x3F) << 25)
            | ((rs2 & 31) << 20)
            | ((rs1 & 31) << 15)
            | ((funct3 & 7) << 12)
            | (((imm >> 1) & 0xF) << 8)
            | (((imm >> 11) & 1) << 7)
            | (opcode & 0x7F))


def encode_j(offset, rd, opcode=0x6F):
    imm = offset & 0x1FFFFF
    return ((((imm >> 20) & 1) << 31)
            | (((imm >> 1) & 0x3FF) << 21)
            | (((imm >> 11) & 1) << 20)
            | (((imm >> 12) & 0xFF) << 12)
            | ((rd & 31) << 7)
            | (opcode & 0x7F))


def check_encoders():
    checked = 0
    for offset in range(-4096, 4097, 2):
        assert encode_b(offset, 7, 3, 5) == r147.enc_b(offset, 7, 3, 5, 0x63), offset
        checked += 1
    for offset in (-1048576, -1048574, -65536, -4096, -2, 0, 2, 4, 4094, 65536, 1048574):
        assert encode_j(offset, 9) == r147.enc_j(offset, 9, 0x6F), offset
        assert encode_j(offset, 0) == r147.enc_j(offset, 0, 0x6F), offset
        checked += 2
    for _ in range(2000):
        offset = random.randrange(-4096, 4097) & ~1
        assert encode_b(offset, 11, 21, 6) == r147.enc_b(offset, 11, 21, 6, 0x63), offset
        checked += 1
    return checked


# ---------------------------------------------------------------------------
# 构建器模型（独立实现：立即回填 + 前向链）
# ---------------------------------------------------------------------------

class Builder:
    def __init__(self, instruction_capacity=256, label_capacity=64, fixup_capacity=256):
        self.instruction_capacity = instruction_capacity
        self.label_capacity = label_capacity
        self.fixup_capacity = fixup_capacity
        self.words = []
        self.error = ERR_NONE
        self.label_count = 0
        self.head = {}
        self.position = {}
        self.bound = {}
        self.used = {}
        self.fixups = []          # [word_index, label, kind, next]
        self.fixup_count = 0

    def _fail(self, code):
        if self.error == ERR_NONE:
            self.error = code
        return False

    def emit(self, word):
        if self.error != ERR_NONE:
            return False
        if len(self.words) >= self.instruction_capacity:
            return self._fail(ERR_INSTRUCTION_OVERFLOW)
        self.words.append(word & MASK)
        return True

    def create_label(self):
        if self.error != ERR_NONE:
            return 0
        if self.label_count >= self.label_capacity:
            self._fail(ERR_TOO_MANY_LABELS)
            return 0
        self.label_count += 1
        label = self.label_count
        self.head[label] = None
        self.position[label] = 0
        self.bound[label] = False
        self.used[label] = False
        return label

    def _validate(self, label):
        if label == 0:
            return self._fail(ERR_INVALID_LABEL)
        if label > self.label_count:
            return self._fail(ERR_UNKNOWN_LABEL)
        return True

    def bind(self, label):
        if self.error != ERR_NONE:
            return False
        if label == 0:
            return self._fail(ERR_INVALID_LABEL)
        if label > self.label_count:
            return self._fail(ERR_UNKNOWN_LABEL)
        if self.bound[label]:
            return self._fail(ERR_DUPLICATE_BIND)
        self.bound[label] = True
        self.position[label] = len(self.words)
        cursor = self.head[label]
        while cursor is not None:
            word_index, _, kind, next_index = self.fixups[cursor]
            if not self._patch(word_index, len(self.words), kind):
                return False
            cursor = next_index
        self.head[label] = None
        return True

    def _link(self, word_index, label, kind):
        self.used[label] = True
        if self.bound[label]:
            return self._patch(word_index, self.position[label], kind)
        if self.fixup_count >= self.fixup_capacity:
            return self._fail(ERR_TOO_MANY_FIXUPS)
        self.fixups.append([word_index, label, kind, self.head[label]])
        self.head[label] = self.fixup_count
        self.fixup_count += 1
        return True

    def _patch(self, word_index, target_index, kind):
        offset = (target_index - word_index) * 4
        word = self.words[word_index]
        if kind == 'B':
            if not (-4096 <= offset <= 4094):
                return self._fail(ERR_OFFSET_OUT_OF_RANGE)
            rs2 = (word >> 20) & 31
            rs1 = (word >> 15) & 31
            funct3 = (word >> 12) & 7
            self.words[word_index] = encode_b(offset, rs2, rs1, funct3)
            return True
        if not (-1048576 <= offset <= 1048574):
            return self._fail(ERR_OFFSET_OUT_OF_RANGE)
        rd = (word >> 7) & 31
        self.words[word_index] = encode_j(offset, rd)
        return True

    def emit_jal(self, rd, label):
        if self.error != ERR_NONE or not self._validate(label):
            return False
        if not self.emit(encode_j(0, rd)):
            return False
        return self._link(len(self.words) - 1, label, 'J')

    def emit_j(self, label):
        return self.emit_jal(0, label)

    def emit_branch(self, funct3, rs1, rs2, label):
        if self.error != ERR_NONE or not self._validate(label):
            return False
        if not self.emit(encode_b(0, rs2, rs1, funct3)):
            return False
        return self._link(len(self.words) - 1, label, 'B')

    def finalize(self):
        if self.error != ERR_NONE:
            return False
        for slot in range(1, self.label_count + 1):
            if self.used[slot] and not self.bound[slot]:
                return self._fail(ERR_UNBOUND_LABEL)
        return True


# ---------------------------------------------------------------------------
# 脚本解释：两侧执行同一份操作序列
# ---------------------------------------------------------------------------

def op_emit(word):
    return (OP_EMIT, word & MASK, 0, 0, 0)


def op_label():
    return (OP_LABEL, 0, 0, 0, 0)


def op_bind(label):
    return (OP_BIND, label, 0, 0, 0)


def op_jal(rd, label):
    return (OP_JAL, rd, label, 0, 0)


def op_j(label):
    return (OP_J, label, 0, 0, 0)


def op_branch(funct3, rs1, rs2, label):
    return (OP_BRANCH, funct3, rs1, rs2, label)


def op_finalize():
    return (OP_FINALIZE, 0, 0, 0, 0)


def replay(ops, profile=0):
    capacities = PROFILES[profile]
    builder = Builder(*capacities)
    for op in ops:
        kind = op[0]
        if kind == OP_EMIT:
            builder.emit(op[1])
        elif kind == OP_LABEL:
            builder.create_label()
        elif kind == OP_BIND:
            builder.bind(op[1])
        elif kind == OP_JAL:
            builder.emit_jal(op[1], op[2])
        elif kind == OP_J:
            builder.emit_j(op[1])
        elif kind == OP_BRANCH:
            builder.emit_branch(op[1], op[2], op[3], op[4])
        elif kind == OP_FINALIZE:
            builder.finalize()
        else:
            raise AssertionError('未知操作 %r' % (op,))
    return builder.words, builder.error


def naive_build(ops):
    """朴素两遍：第一遍定位标签，第二遍编码。仅在程序合法时调用。"""
    position = 0
    label_count = 0
    label_position = {}
    for op in ops:
        kind = op[0]
        if kind == OP_LABEL:
            label_count += 1
            label_position[label_count] = None
        elif kind == OP_BIND:
            assert op[1] in label_position, ('绑定未创建标签', op)
            label_position[op[1]] = position
        elif kind in (OP_EMIT, OP_JAL, OP_BRANCH, OP_J):
            position += 1

    words = []
    for op in ops:
        kind = op[0]
        if kind == OP_EMIT:
            words.append(op[1] & MASK)
        elif kind == OP_JAL:
            assert label_position[op[2]] is not None, ('未绑定标签', op)
            words.append(encode_j((label_position[op[2]] - len(words)) * 4, op[1]))
        elif kind == OP_J:
            assert label_position[op[1]] is not None, ('未绑定标签', op)
            words.append(encode_j((label_position[op[1]] - len(words)) * 4, 0))
        elif kind == OP_BRANCH:
            assert label_position[op[4]] is not None, ('未绑定标签', op)
            words.append(encode_b((label_position[op[4]] - len(words)) * 4,
                                  op[3], op[2], op[1]))
        elif kind in (OP_LABEL, OP_BIND, OP_FINALIZE):
            pass
        else:
            raise AssertionError('未知操作 %r' % (op,))
    return words


# ---------------------------------------------------------------------------
# 手工用例
# ---------------------------------------------------------------------------

def program_sum_loop():
    """1..10 求和：后向分支 + 已绑定标签立即回填。"""
    acc, counter, one = 5, 6, 7
    ops = [
        op_emit(r147.addi(acc, 0, 0)),
        op_emit(r147.addi(counter, 0, 10)),
        op_emit(r147.addi(one, 0, 1)),
        op_label(),
        op_bind(1),
        op_emit(r147.enc_r(0, counter, acc, 0, acc, 0x33)),      # add acc, acc, counter
        op_emit(r147.enc_r(0x20, one, counter, 0, counter, 0x33)),  # sub counter, counter, one
        op_branch(1, counter, 0, 1),                            # bne counter, x0, loop
        op_emit(r147.addi(10, acc, 0)),
        op_emit(r147.addi(17, 0, 2)),
        op_emit(r147.ECALL),
        op_finalize(),
    ]
    return ops


def program_forward_skip():
    """前向分支跳过一段计算，再统一退出。"""
    ops = [
        op_label(),
        op_emit(r147.addi(5, 0, 3)),
        op_branch(0, 0, 0, 1),                                  # beq x0, x0, end
        op_emit(r147.addi(5, 5, 100)),
        op_bind(1),
        op_emit(r147.addi(10, 5, 1)),
        op_emit(r147.addi(17, 0, 2)),
        op_emit(r147.ECALL),
        op_finalize(),
    ]
    return ops


def build_handwritten():
    cases = []

    def add(name, ops, profile=0, executable=False):
        cases.append({'name': name, 'ops': ops, 'profile': profile,
                      'executable': executable})

    # 1) 前向引用 + 已绑定立即回填 + 六种分支
    add('forward-beq', [
        op_label(),
        op_emit(r147.addi(5, 0, 1)),
        op_emit(r147.addi(6, 0, 2)),
        op_branch(0, 5, 6, 1),
        op_emit(r147.addi(7, 0, 3)),
        op_emit(r147.addi(8, 0, 4)),
        op_bind(1),
        op_emit(r147.addi(9, 0, 5)),
        op_finalize(),
    ])
    add('backward-bne', [
        op_label(),
        op_bind(1),
        op_emit(r147.addi(5, 0, 1)),
        op_emit(r147.addi(6, 0, 2)),
        op_branch(1, 5, 6, 1),
        op_finalize(),
    ])
    add('branch-to-self', [
        op_label(),
        op_bind(1),
        op_branch(0, 0, 0, 1),
        op_emit(r147.addi(5, 0, 1)),
        op_finalize(),
    ])
    add('branch-to-next', [
        op_emit(r147.addi(5, 0, 1)),
        op_branch(1, 5, 0, 1),
        op_bind(1),
        op_emit(r147.addi(6, 0, 2)),
        op_finalize(),
    ])
    add('six-branches-forward', [
        op_label(),
        op_branch(0, 5, 6, 1),
        op_branch(1, 5, 6, 1),
        op_branch(4, 5, 6, 1),
        op_branch(5, 5, 6, 1),
        op_branch(6, 5, 6, 1),
        op_branch(7, 5, 6, 1),
        op_bind(1),
        op_emit(r147.addi(10, 0, 7)),
        op_finalize(),
    ])
    add('jal-forward', [
        op_label(),
        op_jal(1, 1),
        op_emit(r147.addi(5, 0, 1)),
        op_bind(1),
        op_emit(r147.addi(10, 1, 0)),
        op_finalize(),
    ])
    add('jal-backward', [
        op_label(),
        op_bind(1),
        op_emit(r147.addi(5, 5, 1)),
        op_jal(1, 1),
        op_finalize(),
    ])
    add('j-forward', [
        op_label(),
        op_j(1),
        op_emit(r147.addi(5, 0, 1)),
        op_bind(1),
        op_emit(r147.addi(6, 0, 2)),
        op_finalize(),
    ])
    # 2) 同一位置连续绑定多个标签
    add('labels-same-position', [
        op_label(),
        op_label(),
        op_label(),
        op_emit(r147.addi(5, 0, 1)),
        op_bind(3),
        op_bind(1),
        op_bind(2),
        op_branch(1, 5, 0, 2),
        op_finalize(),
    ])
    # 3) 同一标签被多条指令引用（链长 5），最后统一绑定
    add('label-chain-five', [
        op_label(),
        op_branch(0, 1, 2, 1),
        op_emit(r147.addi(3, 0, 1)),
        op_branch(1, 1, 2, 1),
        op_emit(r147.addi(4, 0, 2)),
        op_branch(4, 1, 2, 1),
        op_emit(r147.addi(5, 0, 3)),
        op_branch(5, 1, 2, 1),
        op_emit(r147.addi(6, 0, 4)),
        op_jal(0, 1),
        op_bind(1),
        op_emit(r147.addi(7, 0, 5)),
        op_finalize(),
    ])
    # 4) 同一标签上 B 与 J 混合引用（回填必须按类型分别重编码）
    add('mixed-kinds-one-label', [
        op_label(),
        op_branch(5, 10, 11, 1),
        op_emit(r147.addi(12, 0, 1)),
        op_jal(1, 1),
        op_emit(r147.addi(13, 0, 2)),
        op_j(1),
        op_bind(1),
        op_emit(r147.addi(14, 0, 3)),
        op_finalize(),
    ])
    # 5) 已绑定标签的多次后向引用（不占 fixup 槽位）
    add('bound-label-many-refs', [
        op_label(),
        op_bind(1),
        op_emit(r147.addi(5, 0, 1)),
        op_branch(1, 5, 0, 1),
        op_branch(1, 5, 0, 1),
        op_jal(1, 1),
        op_finalize(),
    ])
    # 6) 引用完全未使用的标签：未引用即不必绑定
    add('unused-unbound-label', [
        op_label(),
        op_emit(r147.addi(5, 0, 1)),
        op_finalize(),
    ])
    add('empty-program', [
        op_finalize(),
    ])
    # 7) 标签绑定在代码末尾（目标等于 Count）
    add('label-at-end', [
        op_label(),
        op_branch(0, 5, 5, 1),
        op_emit(r147.addi(5, 0, 1)),
        op_bind(1),
        op_finalize(),
    ])

    # 8) 错误路径
    add('err-duplicate-bind', [
        op_label(),
        op_bind(1),
        op_bind(1),
        op_finalize(),
    ])
    add('err-unknown-label', [
        op_emit(r147.addi(5, 0, 1)),
        op_bind(1),
        op_finalize(),
    ])
    add('err-invalid-label', [
        op_label(),
        op_bind(0),
        op_finalize(),
    ])
    add('err-unbound-at-finalize', [
        op_label(),
        op_jal(1, 1),
        op_emit(r147.addi(5, 0, 1)),
        op_finalize(),
    ])
    add('err-branch-invalid-label', [
        op_emit(r147.addi(5, 0, 1)),
        op_branch(0, 5, 0, 0),
        op_finalize(),
    ])
    add('err-sticky-after-unknown', [
        op_label(),
        op_bind(2),
        op_emit(r147.addi(5, 0, 1)),
        op_label(),
        op_finalize(),
    ])
    add('err-instruction-overflow', [
        op_emit(r147.addi(5, 0, 1)),
        op_emit(r147.addi(5, 5, 1)),
        op_emit(r147.addi(5, 5, 1)),
        op_emit(r147.addi(5, 5, 1)),
        op_emit(r147.addi(5, 5, 1)),
        op_finalize(),
    ], profile=2)
    add('err-too-many-labels', [
        op_label(),
        op_label(),
        op_label(),
        op_emit(r147.addi(5, 0, 1)),
        op_finalize(),
    ], profile=2)
    add('err-too-many-fixups', [
        op_label(),
        op_label(),
        op_label(),
        op_branch(0, 1, 2, 1),
        op_branch(0, 1, 2, 2),
        op_branch(0, 1, 2, 3),
        op_branch(0, 1, 2, 1),
        op_branch(0, 1, 2, 2),
        op_bind(1),
        op_bind(2),
        op_bind(3),
        op_finalize(),
    ], profile=1)

    # 9) 可执行：后向循环求和（1..10 = 55）
    add('exec-sum-loop', program_sum_loop(), executable=True)
    # 10) 可执行：前向分支跳过
    add('exec-forward-skip', program_forward_skip(), executable=True)
    return cases


# ---------------------------------------------------------------------------
# 与文本汇编器对拍
# ---------------------------------------------------------------------------

def assembler_case(name, source, ops):
    code = r149.assemble(source)
    words, builder_error = replay(ops, 0)
    assert builder_error == ERR_NONE, (name, '构建器报错', builder_error)
    assert words == code, (name, '构建器与汇编器不一致', words, code)
    return {'name': name, 'ops': ops, 'profile': 0, 'executable': False}


def build_assembler_cases():
    cases = []

    source_loop = """
        addi x5, x0, 0
        addi x6, x0, 10
        addi x7, x0, 1
    loop:
        add x5, x5, x6
        sub x6, x6, x7
        bne x6, x0, loop
        addi x10, x5, 0
        addi x17, x0, 2
        ecall
    """
    ops_loop = [
        op_emit(r147.addi(5, 0, 0)),
        op_emit(r147.addi(6, 0, 10)),
        op_emit(r147.addi(7, 0, 1)),
        op_label(),
        op_bind(1),
        op_emit(r147.enc_r(0, 6, 5, 0, 5, 0x33)),
        op_emit(r147.enc_r(0x20, 7, 6, 0, 6, 0x33)),
        op_branch(1, 6, 0, 1),
        op_emit(r147.addi(10, 5, 0)),
        op_emit(r147.addi(17, 0, 2)),
        op_emit(r147.ECALL),
        op_finalize(),
    ]
    cases.append(assembler_case('asm-loop', source_loop, ops_loop))

    source_branches = """
        beq x1, x2, target
        bne x3, x4, target
        blt x5, x6, target
        bge x7, x8, target
        bltu x9, x10, target
        bgeu x11, x12, target
        jal x1, target
        jal x0, target
    target:
        addi x10, x0, 42
        addi x17, x0, 2
        ecall
    """
    ops_branches = [
        op_label(),
        op_branch(0, 1, 2, 1),
        op_branch(1, 3, 4, 1),
        op_branch(4, 5, 6, 1),
        op_branch(5, 7, 8, 1),
        op_branch(6, 9, 10, 1),
        op_branch(7, 11, 12, 1),
        op_jal(1, 1),
        op_j(1),
        op_bind(1),
        op_emit(r147.addi(10, 0, 42)),
        op_emit(r147.addi(17, 0, 2)),
        op_emit(r147.ECALL),
        op_finalize(),
    ]
    cases.append(assembler_case('asm-six-branches', source_branches, ops_branches))

    source_backward = """
    start:
        addi x5, x5, 1
        beq x5, x0, start
        jal x1, start
        addi x10, x5, 0
    """
    ops_backward = [
        op_label(),
        op_bind(1),
        op_emit(r147.addi(5, 5, 1)),
        op_branch(0, 5, 0, 1),
        op_jal(1, 1),
        op_emit(r147.addi(10, 5, 0)),
        op_finalize(),
    ]
    cases.append(assembler_case('asm-backward', source_backward, ops_backward))
    return cases


# ---------------------------------------------------------------------------
# 随机用例
# ---------------------------------------------------------------------------

def random_valid_program(rng, max_ops=MAX_STORED_OPS - 2):
    ops = []
    created = []
    bound = set()
    steps = rng.randint(3, max_ops - 4)
    for _ in range(steps):
        roll = rng.random()
        if len(created) < 4 and roll < 0.20:
            created.append(len(created) + 1)
            ops.append(op_label())
        elif len(created) > len(bound) and roll < 0.40:
            candidates = [label for label in created if label not in bound]
            label = rng.choice(candidates)
            bound.add(label)
            ops.append(op_bind(label))
        elif created and roll < 0.80:
            label = rng.choice(created)
            pick = rng.random()
            if pick < 0.5:
                ops.append(op_branch(rng.choice([0, 1, 4, 5, 6, 7]),
                                     rng.randrange(32), rng.randrange(32), label))
            elif pick < 0.8:
                ops.append(op_jal(rng.randrange(32), label))
            else:
                ops.append(op_j(label))
        else:
            if rng.random() < 0.5:
                ops.append(op_emit(r147.addi(rng.randrange(32), rng.randrange(32),
                                             rng.randint(-2048, 2047))))
            else:
                ops.append(op_emit(r147.lui(rng.randrange(32), rng.randrange(1 << 20))))
    for label in created:
        if label not in bound:
            bound.add(label)
            ops.append(op_bind(label))
    ops.append(op_finalize())
    return ops


def random_invalid_program(rng):
    kind = rng.randrange(5)
    if kind == 0:  # 重复绑定
        return [op_label(), op_bind(1), op_emit(r147.addi(5, 0, 1)),
                op_bind(1), op_finalize()]
    if kind == 1:  # 未知标签
        return [op_label(), op_bind(2), op_emit(r147.addi(5, 0, 1)), op_finalize()]
    if kind == 2:  # 无效标签
        return [op_label(), op_branch(0, 1, 2, 0), op_finalize()]
    if kind == 3:  # Finalize 时未绑定
        return [op_label(), op_jal(1, 1), op_emit(r147.addi(5, 0, 1)), op_finalize()]
    # 粘滞：先未知标签，再发一条
    return [op_label(), op_bind(3), op_j(1), op_bind(1), op_finalize()]


# ---------------------------------------------------------------------------
# 参考执行（可执行用例的退出码）
# ---------------------------------------------------------------------------

def execute(words):
    machine = r147.Machine()
    for index, word in enumerate(words):
        machine.write32(r147.BASE + index * 4, word)
    machine.pc = r147.BASE
    reason, pc, steps = machine.run(4000)
    assert reason == r147.TRAP_ECALL, ('未在预算内执行到 ECALL', reason, pc, steps)
    return machine.regs[10]


# ---------------------------------------------------------------------------
# 向量生成
# ---------------------------------------------------------------------------

def format_ops(ops):
    lines = []
    for op in ops:
        lines.append('{ %d, 0x%08Xu, %d, %d, %d }' % op)
    return '{\n            ' + ',\n            '.join(lines) + '\n        }'


def format_words(words):
    if not words:
        return '{  }'
    pieces = ['0x%08Xu' % word for word in words]
    lines = []
    for start in range(0, len(pieces), 6):
        lines.append(', '.join(pieces[start:start + 6]))
    if len(lines) == 1:
        return '{ ' + lines[0] + ' }'
    return '{\n            ' + ',\n            '.join(lines) + '\n        }'


def emit_vectors(cases, path):
    lines = []
    lines.append('// 由 tools/round154_oracle.py 生成，请勿手改。')
    lines.append('// 真值来源：独立 Python 构建器模型（前向 fixup 链）+ 朴素两遍实现，')
    lines.append('//           手工用例另与第 149 轮 Python 汇编器逐字对拍；')
    lines.append('//           可执行用例由第 147 轮参考解释器给出期望退出码。')
    lines.append('// 重新生成：python tools/round154_oracle.py')
    lines.append('#pragma once')
    lines.append('')
    lines.append('namespace ASL::Test')
    lines.append('{')
    lines.append('    struct Rv32BuilderOp final')
    lines.append('    {')
    lines.append('        unsigned int Op;')
    lines.append('        unsigned int A;')
    lines.append('        unsigned int B;')
    lines.append('        unsigned int C;')
    lines.append('        unsigned int D;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Rv32BuilderCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        int Profile;')
    lines.append('        int OpCount;')
    lines.append('        Rv32BuilderOp Ops[%d];' % MAX_STORED_OPS)
    lines.append('        int ExpectedCount;')
    lines.append('        unsigned int Expected[%d];' % MAX_STORED_WORDS)
    lines.append('        int ExpectedError;')
    lines.append('        int ExpectedExit;')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Rv32BuilderCase Rv32BuilderCases[] = {')
    for case in cases:
        ops = case['ops']
        words, error = replay(ops, case['profile'])
        assert len(words) <= MAX_STORED_WORDS, (case['name'], len(words))
        assert len(ops) <= MAX_STORED_OPS, (case['name'], len(ops))
        exit_code = -1
        if case['executable']:
            assert error == ERR_NONE, (case['name'], error)
            exit_code = execute(words)
        lines.append('        // %s' % case['name'])
        lines.append('        {')
        lines.append('            "%s", %d, %d,' % (case['name'], case['profile'], len(ops)))
        lines.append('            %s,' % format_ops(ops))
        lines.append('            %d,' % len(words))
        lines.append('            %s,' % format_words(words))
        lines.append('            %d, %d' % (error, exit_code))
        lines.append('        },')
    lines.append('    };')
    lines.append('}  // namespace ASL::Test')
    lines.append('')
    with open(path, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write('\n'.join(lines))
    print('[round154] 写入 %s：%d 用例' % (path, len(cases)))


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------

def main():
    checked = check_encoders()
    print('[round154] 编码器抽样对拍 %d 项通过' % checked)

    cases = build_handwritten() + build_assembler_cases()

    rng = random.Random(2154)
    for index in range(42):
        cases.append({'name': 'random-valid-%03d' % index,
                      'ops': random_valid_program(rng), 'profile': 0,
                      'executable': False})
    for index in range(8):
        cases.append({'name': 'random-invalid-%03d' % index,
                      'ops': random_invalid_program(rng), 'profile': 0,
                      'executable': False})

    # 模型 vs 朴素两遍：所有程序合法且容量充裕的用例必须逐字一致。
    compared = 0
    for case in cases:
        if case['profile'] != 0:
            continue
        words, error = replay(case['ops'], 0)
        if error == ERR_NONE and naive_applicable(case['ops']):
            assert words == naive_build(case['ops']), (case['name'], '模型与朴素实现不一致')
            compared += 1
    print('[round154] 模型与朴素两遍逐字对拍 %d 例通过' % compared)

    # 隐藏模糊：随机合法程序，模型 vs 朴素两遍。
    fuzz_rng = random.Random(9154)
    total_words = 0
    for index in range(500):
        ops = random_valid_program(fuzz_rng, max_ops=40)
        words, error = replay(ops, 0)
        assert error == ERR_NONE, ('fuzz-%03d' % index, error)
        assert words == naive_build(ops), ('fuzz-%03d' % index, '不一致')
        total_words += len(words)
    print('[round154] 隐藏模糊 500 例通过：合计 %d 条指令' % total_words)

    emit_vectors(cases, 'tests/Round154Vectors.h')


def naive_applicable(ops):
    """朴素两遍实现只对合法程序有定义：绑定唯一且被引用的标签都已绑定。"""
    created = 0
    bound = set()
    referenced = []
    for op in ops:
        kind = op[0]
        if kind == OP_LABEL:
            created += 1
        elif kind == OP_BIND:
            label = op[1]
            if label < 1 or label > created or label in bound:
                return False
            bound.add(label)
        elif kind == OP_JAL:
            referenced.append(op[2])
        elif kind == OP_J:
            referenced.append(op[1])
        elif kind == OP_BRANCH:
            referenced.append(op[4])
    return all(label in bound for label in referenced)


if __name__ == '__main__':
    main()
