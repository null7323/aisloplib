# -*- coding: utf-8 -*-
"""第 153 轮独立 oracle：RV32IM 机器码窥孔优化器。

与 C++ 实现相互独立：
  * 本文件的优化器用 Python 从零实现同一条规则流水线（位图用 set 表示），
    指令的编码/解码走第 147 轮参考编码器与独立写的位域解码；
  * 用第 152 轮的迷你语言编译器生成带真实控制流的程序（独立 Python 实现），
    再与手写规则锚点、随机直线段程序一起作为输入；
  * 语义等价不靠“再看一遍规则”，而是把原始与优化后的程序分别交给第 147 轮
    参考解释器执行，比较 32 个寄存器、输出游标与输出窗口。
  * 额外验证：优化结果是不动点（再优化一次不变）、条数不增、所有静态目标有效。

输出：tests/Round153Vectors.h
"""

from __future__ import annotations

import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import round147_oracle as r147  # noqa: E402
import round152_oracle as r152  # noqa: E402

MASK = 0xFFFFFFFF
MAX_INSTRUCTIONS = 16384
MAX_PASSES = 64
OUTPUT_BASE = 0x00020000
PROGRAM_BASE = 0x1000
MEMORY_WINDOW = 64
MAX_STORED_WORDS = 256
MAX_STORED_OUTPUTS = 32
MAX_STEPS = 200000

ERROR_CODES = {
    'None': 0,
    'InvalidArgument': 1,
    'TooManyInstructions': 2,
    'OutputTooSmall': 3,
    'TargetOutOfRange': 4,
    'UnalignedTarget': 5,
    'RelocationOverflow': 6,
}


class OptError(Exception):
    def __init__(self, code):
        super().__init__(code)
        self.code = code


# ---------------------------------------------------------------------------
# 位域解码（独立实现）
# ---------------------------------------------------------------------------

def opcode(word):
    return word & 0x7F


def rd(word):
    return (word >> 7) & 0x1F


def rs1(word):
    return (word >> 15) & 0x1F


def rs2(word):
    return (word >> 20) & 0x1F


def funct3(word):
    return (word >> 12) & 0x7


def sext12(bits):
    bits &= 0xFFF
    return bits - 0x1000 if bits & 0x800 else bits


def immediate_i(word):
    return sext12(word >> 20)


def immediate_b(word):
    bits = (((word >> 31) & 1) << 12) | (((word >> 25) & 0x3F) << 5) \
        | (((word >> 8) & 0xF) << 1) | (((word >> 7) & 1) << 11)
    return bits - 0x2000 if bits & 0x1000 else bits


def immediate_j(word):
    bits = (((word >> 31) & 1) << 20) | (((word >> 12) & 0xFF) << 12) \
        | (((word >> 20) & 1) << 11) | (((word >> 21) & 0x3FF) << 1)
    return bits - 0x200000 if bits & 0x100000 else bits


def fits_signed12(value):
    return value < 0x800 or value >= 0xFFFFF800


def is_noop(word):
    op = opcode(word)
    dest = rd(word)
    if op in (0x37, 0x17):
        return dest == 0
    if op == 0x13 and funct3(word) == 0:
        if dest == 0:
            return True
        return dest == rs1(word) and (word >> 20) == 0
    if op == 0x6F and dest == 0:
        return immediate_j(word) == 4
    return False


def written_register(word):
    op = opcode(word)
    if op in (0x37, 0x17):
        return rd(word)
    if op == 0x13 and funct3(word) == 0:
        return rd(word)
    return None


def reads_register(word, reg):
    return opcode(word) == 0x13 and rs1(word) == reg


def is_terminator(words, index, targets):
    word = words[index]
    if opcode(word) == 0x6F and rd(word) == 0 and immediate_j(word) != 4:
        return True
    if word == r147.ECALL:
        if index == 0 or index in targets:
            return False
        previous = words[index - 1]
        return (opcode(previous) == 0x13 and funct3(previous) == 0
                and rd(previous) == 17 and rs1(previous) == 0
                and immediate_i(previous) == 2)
    return False


# ---------------------------------------------------------------------------
# 独立优化器
# ---------------------------------------------------------------------------

def compute_targets(words):
    targets = set()
    for index, word in enumerate(words):
        op = opcode(word)
        if op == 0x6F:
            offset = immediate_j(word)
        elif op == 0x63:
            if funct3(word) in (2, 3):
                continue
            offset = immediate_b(word)
        else:
            continue
        if offset % 4 != 0:
            raise OptError('UnalignedTarget')
        target = index + offset // 4
        if target < 0 or target >= len(words):
            raise OptError('TargetOutOfRange')
        targets.add(target)
    return targets


def compact(words, keep):
    old_count = len(words)
    rank = [0] * (old_count + 1)
    for index in range(old_count):
        rank[index + 1] = rank[index] + (1 if keep[index] else 0)
    new_index = {}
    kept = 0
    for index in range(old_count):
        if keep[index]:
            new_index[index] = kept
            kept += 1

    result = []
    for index, word in enumerate(words):
        if not keep[index]:
            continue
        op = opcode(word)
        if op == 0x6F:
            target = index + immediate_j(word) // 4
            delta = (new_index[target] - new_index[index]) * 4
            if delta < -(1 << 20) or delta > (1 << 20) - 2:
                raise OptError('RelocationOverflow')
            word = r147.jal(rd(word), delta)
        elif op == 0x63 and funct3(word) not in (2, 3):
            target = index + immediate_b(word) // 4
            delta = (new_index[target] - new_index[index]) * 4
            if delta < -4096 or delta > 4094:
                raise OptError('RelocationOverflow')
            word = r147.enc_b(delta, rs2(word), rs1(word), funct3(word), 0x63)
        result.append(word & MASK)
    return result


def optimize(words, capacity=None):
    """返回 (优化后的指令列表, 统计字典)；失败抛 OptError。"""
    words = [word & MASK for word in words]
    if len(words) > MAX_INSTRUCTIONS:
        raise OptError('TooManyInstructions')
    if capacity is not None and capacity < len(words):
        raise OptError('OutputTooSmall')
    if not words:
        return [], {'merges': 0, 'passes': 0}

    targets = compute_targets(words)
    protected_end = -1
    for index, word in enumerate(words):
        if opcode(word) == 0x17:
            protected_end = index

    merges = 0
    passes = 0
    while passes < MAX_PASSES:
        passes += 1

        # 规则 1：ADDI 链合并
        keep = [True] * len(words)
        applied = 0
        index = 0
        while index + 1 < len(words):
            if index + 1 <= protected_end or (index + 1) in targets:
                index += 1
                continue
            first = words[index]
            second = words[index + 1]
            if (opcode(first) != 0x13 or funct3(first) != 0
                    or opcode(second) != 0x13 or funct3(second) != 0):
                index += 1
                continue
            dest = rd(first)
            if rd(second) != dest or rs1(second) != dest:
                index += 1
                continue
            source = rs1(first)
            if source != dest and source != 0:
                index += 1
                continue
            total = immediate_i(first) + immediate_i(second)
            if total < -2048 or total > 2047:
                index += 1
                continue
            words[index] = r147.addi(dest, source, total)
            keep[index + 1] = False
            applied += 1
            index += 2
        if applied:
            merges += applied
            words = compact(words, keep)
            targets = compute_targets(words)
            continue

        # 规则 2：LUI + ADDI 折叠
        keep = [True] * len(words)
        applied = 0
        index = 0
        while index + 1 < len(words):
            if index + 1 <= protected_end or (index + 1) in targets:
                index += 1
                continue
            first = words[index]
            second = words[index + 1]
            if opcode(first) != 0x37 or opcode(second) != 0x13 or funct3(second) != 0:
                index += 1
                continue
            dest = rd(first)
            if rd(second) != dest or rs1(second) != dest:
                index += 1
                continue
            value = ((first & 0xFFFFF000) + immediate_i(second)) & MASK
            if not fits_signed12(value):
                index += 1
                continue
            words[index] = r147.addi(dest, 0, value & 0xFFF)
            keep[index + 1] = False
            applied += 1
            index += 2
        if applied:
            merges += applied
            words = compact(words, keep)
            targets = compute_targets(words)
            continue

        # 规则 3：被覆盖的纯写入
        keep = [True] * len(words)
        applied = 0
        for index in range(len(words) - 1):
            if index <= protected_end or index in targets:
                continue
            first_dest = written_register(words[index])
            if first_dest is None or first_dest == 0:
                continue
            second_dest = written_register(words[index + 1])
            if second_dest is None or second_dest != first_dest:
                continue
            if reads_register(words[index + 1], first_dest):
                continue
            keep[index] = False
            applied += 1
        if applied:
            words = compact(words, keep)
            targets = compute_targets(words)
            continue

        # 规则 4：空操作
        keep = [True] * len(words)
        applied = 0
        for index, word in enumerate(words):
            if index <= protected_end or index in targets:
                continue
            if is_noop(word):
                keep[index] = False
                applied += 1
        if applied:
            words = compact(words, keep)
            targets = compute_targets(words)
            continue

        # 规则 5：死代码
        keep = [True] * len(words)
        applied = 0
        if not any(opcode(word) == 0x67 for word in words):
            dead = False
            for index, word in enumerate(words):
                if dead:
                    if index in targets:
                        dead = False
                    elif index > protected_end:
                        keep[index] = False
                        applied += 1
                        continue
                if is_terminator(words, index, targets):
                    dead = True
        if applied:
            words = compact(words, keep)
            targets = compute_targets(words)
            continue

        break

    return words, {'merges': merges, 'passes': passes}


# ---------------------------------------------------------------------------
# 参考执行与等价性
# ---------------------------------------------------------------------------

def execute(words):
    machine = r147.Machine()
    for index, word in enumerate(words):
        machine.write32(PROGRAM_BASE + index * 4, word)
    machine.pc = PROGRAM_BASE
    reason, pc, steps = machine.run(MAX_STEPS)
    return machine, reason, pc, steps


def output_words(machine):
    cursor = machine.regs[26]
    if cursor < OUTPUT_BASE:
        return 0, []
    count = (cursor - OUTPUT_BASE) // 4
    if count < 0 or count > MAX_STORED_OUTPUTS:
        raise AssertionError('输出条数异常：%d' % count)
    values = [machine.read32(OUTPUT_BASE + 4 * i) for i in range(count)]
    return count, values


def check_equivalence(name, original, optimized):
    before, reason_a, pc_a, steps_a = execute(original)
    after, reason_b, pc_b, steps_b = execute(optimized)
    assert reason_a == r147.TRAP_ECALL, (name, '原始程序未在预算内执行到 ECALL', reason_a, pc_a, steps_a)
    assert reason_b == r147.TRAP_ECALL, (name, '优化程序未在预算内执行到 ECALL', reason_b, pc_b, steps_b)
    assert before.regs == after.regs, (
        '%s 寄存器不一致：\n原始 %r\n优化 %r' % (name, before.regs, after.regs))
    count_before, outputs_before = output_words(before)
    count_after, outputs_after = output_words(after)
    assert count_before == count_after, (name, '输出条数不一致', count_before, count_after)
    assert outputs_before == outputs_after, (name, '输出序列不一致', outputs_before, outputs_after)
    for i in range(MEMORY_WINDOW):
        address = OUTPUT_BASE + 4 * i
        assert before.read32(address) == after.read32(address), (
            name, '输出窗口不一致', hex(address), hex(before.read32(address)), hex(after.read32(address)))
    return before, count_before, outputs_before


# ---------------------------------------------------------------------------
# 测试程序
# ---------------------------------------------------------------------------

def mini(name, source):
    words, error, line, column, names = r152.compile_program(source, 4096)
    assert error == 'None', (name, error, line, column)
    return name, words


def build_handwritten():
    ecall = r147.ECALL
    exit_setup = [r147.addi(17, 0, 2), ecall]
    cases = []

    cases.append(('nop-removed', [
        r147.addi(5, 5, 0),
        r147.addi(10, 0, 7),
    ] + exit_setup))

    cases.append(('jal4-removed', [
        r147.jal(0, 4),
        r147.addi(10, 0, 9),
    ] + exit_setup))

    cases.append(('addi-chain', [
        r147.addi(5, 0, 3),
        r147.addi(5, 5, 4),
        r147.addi(5, 5, 5),
        r147.addi(10, 5, 0),
    ] + exit_setup))

    cases.append(('addi-chain-overflow', [
        r147.addi(5, 10, 2000),
        r147.addi(5, 5, 2000),
        r147.addi(10, 5, 0),
    ] + exit_setup))

    cases.append(('lui0-addi', [
        r147.lui(5, 0),
        r147.addi(5, 5, 17),
        r147.addi(10, 5, 0),
    ] + exit_setup))

    cases.append(('lui-nonzero-addi-kept', [
        r147.lui(5, 6),
        r147.addi(5, 5, 7),
        r147.addi(10, 5, 0),
    ] + exit_setup))

    cases.append(('overwritten-lui', [
        r147.lui(5, 0x12345),
        r147.lui(5, 7),
        r147.addi(10, 5, 0),
    ] + exit_setup))

    cases.append(('overwritten-addi', [
        r147.addi(5, 0, 3),
        r147.addi(5, 0, 9),
        r147.addi(10, 5, 0),
    ] + exit_setup))

    cases.append(('dead-after-jal', [
        r147.jal(0, 12),
        r147.addi(5, 0, 1),
        r147.addi(5, 5, 2),
        r147.addi(10, 0, 3),
    ] + exit_setup))

    cases.append(('branch-target-preserved', [
        r147.addi(5, 0, 1),
        r147.beq(0, 0, 8),
        r147.addi(5, 5, 0),
        r147.addi(10, 0, 11),
    ] + exit_setup))

    cases.append(('exit-dead-epilogue', [
        r147.addi(10, 0, 4),
        r147.addi(17, 0, 2),
        ecall,
        r147.addi(10, 0, 99),
        r147.addi(17, 0, 2),
        ecall,
    ]))

    cases.append(('write-ecall-keeps-following', [
        r147.addi(10, 0, 5),
        r147.addi(17, 0, 1),
        ecall,
        r147.addi(10, 0, 9),
        r147.addi(17, 0, 2),
        ecall,
    ]))

    cases.append(('jalr-disables-dead-code', [
        r147.addi(10, 0, 6),
        r147.addi(17, 0, 2),
        ecall,
        r147.jalr(0, 0, 0),
        r147.addi(10, 0, 8),
    ]))

    cases.append(('memory-store', [
        r147.lui(26, OUTPUT_BASE >> 12),
        r147.addi(5, 0, 5),
        r147.addi(5, 5, 0),
        r147.sw(5, 26, 0),
        r147.addi(6, 5, 2),
        r147.addi(10, 6, 0),
    ] + exit_setup))

    cases.append(('auipc-prefix-protected', [
        r147.addi(5, 0, 1),
        r147.auipc(5, 0),
        r147.addi(5, 5, 3),
        r147.addi(10, 5, 0),
    ] + exit_setup))

    cases.append(('auipc-tail-optimized', [
        r147.auipc(5, 0),
        r147.addi(5, 5, 0),
        r147.addi(5, 5, 4),
        r147.addi(5, 5, 6),
        r147.addi(10, 5, 0),
    ] + exit_setup))

    return cases


def build_mini_cases():
    sources = [
        ('mini-empty', ''),
        ('mini-let-exit', 'let x = 1; exit(x);'),
        ('mini-arith-print', 'let a = 7; let b = 3; print(a * b + 1); exit(a - b);'),
        ('mini-assign-chain', 'let x = 5; let y = 2; x = x * y; y = x - 7; print(x); print(y); exit(x + y);'),
        ('mini-if-else-zero', 'let x = 5; if (x - 5) { print(1); } else { print(2); } exit(x);'),
        ('mini-if-else-nonzero', 'let x = 6; if (x - 5) { print(1); } else { print(2); } exit(x);'),
        ('mini-if-taken', 'let x = 1; if (x) { print(7); } exit(0);'),
        ('mini-if-skipped', 'let x = 0; if (x) { print(7); } exit(0);'),
        ('mini-while-countdown', 'let i = 5; while (i) { print(i); i = i - 1; } exit(i);'),
        ('mini-while-zero', 'let i = 0; while (i) { print(i); } exit(5);'),
        ('mini-while-nested', 'let i = 3; while (i) { let j = 2; while (j) { print(i * 10 + j); j = j - 1; } i = i - 1; } exit(i);'),
        ('mini-exit-in-loop', 'let i = 5; while (i) { if (i - 3) { i = i - 1; } else { exit(i * 2); } } exit(99);'),
        ('mini-wrap-minus-one', 'let x = 0 - 1; print(x); exit(x);'),
        ('mini-comments', '// start\nlet x = 3; // declare\nprint(x);\n// end\nexit(x);\n'),
        ('mini-block', '{ let t = 9; print(t); } exit(0);'),
        ('mini-nested-if', 'let x = 2; if (x) { if (x - 1) { print(1); } else { print(2); } } exit(0);'),
        ('mini-fallthrough', 'let x = 4; print(x);'),
        ('mini-empty-block', '{}'),
        ('mini-hex-shift-or', 'let x = 0x10; print(x << 4 | 1); exit(0);'),
        ('mini-divide-print', 'let a = 7; let b = 0; print(a / b); print(a % b); exit(0);'),
        ('mini-if-else-exit', 'let x = 1; if (x) { exit(1); } else { exit(2); }'),
        ('mini-eight-vars', 'let a = 1; let b = 2; let c = 3; let d = 4; let e = 5; let f = 6; let g = 7; let h = 8; exit(a + b + c + d + e + f + g + h);'),
        ('mini-precedence', 'print(1 + 2 * 3); exit(0);'),
        ('mini-big-constant', 'print(0x12345678); exit(0);'),
        ('mini-nested-blocks', '{{{ print(3); }}} exit(0);'),
        ('mini-skipped-let', 'if (0) { let z = 5; } exit(0);'),
        ('mini-while-print', 'let i = 3; while (i) { print(42); i = i - 1; }'),
        ('mini-loop-sum', 'let i = 0; let s = 0; while (i - 4) { s = s + i; i = i + 1; } print(s); exit(i);'),
    ]
    return [mini(name, source) for name, source in sources]


REGISTERS = [5, 6, 7]
IMMEDIATES = [0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 100, 255, 2047, -2048, -1, -2, -10]


def random_straight_program(rng):
    length = rng.randint(4, 40)
    words = []
    for _ in range(length):
        roll = rng.random()
        dest = rng.choice(REGISTERS)
        if roll < 0.12:
            words.append(r147.addi(0, rng.choice(REGISTERS), rng.randint(-2048, 2047)))
        elif roll < 0.18:
            words.append(r147.lui(0, rng.choice([0, 1, 0x800])))
        elif roll < 0.24:
            words.append(r147.jal(0, 4))
        elif roll < 0.62:
            source = dest if rng.random() < 0.8 else 0
            words.append(r147.addi(dest, source, rng.choice(IMMEDIATES)))
        elif roll < 0.82:
            words.append(r147.lui(dest, rng.choice([0, 0, 0, 1, 0xFFFFF, 0x12345, 0x800])))
        else:
            words.append(r147.addi(dest, 0, rng.randint(-2048, 2047)))
    words.append(r147.addi(10, rng.choice(REGISTERS), 0))
    words.append(r147.addi(17, 0, 2))
    words.append(r147.ECALL)
    return words


def random_control_program(rng):
    """只含前向分支/跳转的程序：保证必然终止，且覆盖偏移重定位。"""
    body = rng.randint(6, 30)
    words = []
    for index in range(body):
        roll = rng.random()
        remaining = body - 1 - index
        dest = rng.choice(REGISTERS)
        if remaining > 0 and roll < 0.18:
            offset = rng.randint(1, min(3, remaining)) * 4
            words.append(r147.beq(rng.choice(REGISTERS), rng.choice(REGISTERS + [0]), offset))
        elif remaining > 0 and roll < 0.24:
            offset = rng.randint(1, min(3, remaining)) * 4
            words.append(r147.jal(0, offset))
        elif roll < 0.38:
            words.append(r147.addi(dest, dest, rng.choice(IMMEDIATES)))
        elif roll < 0.56:
            words.append(r147.lui(dest, rng.choice([0, 0, 1, 0x800])))
        elif roll < 0.66:
            words.append(r147.addi(0, rng.choice(REGISTERS), rng.randint(-2048, 2047)))
        elif roll < 0.74:
            words.append(r147.jal(0, 4))
        else:
            source = 0 if rng.random() < 0.5 else dest
            words.append(r147.addi(dest, source, rng.choice(IMMEDIATES)))
    words.append(r147.addi(10, rng.choice(REGISTERS), 0))
    words.append(r147.addi(17, 0, 2))
    words.append(r147.ECALL)
    return words


def build_random_cases(seed=153, straight=60, control=20):
    rng = random.Random(seed)
    cases = []
    for case_index in range(straight):
        cases.append(('random-%02d' % case_index, random_straight_program(rng)))
    for case_index in range(control):
        cases.append(('control-%02d' % case_index, random_control_program(rng)))
    return cases


def build_error_cases():
    return [
        ('err-target-out-of-range', [r147.beq(0, 0, 100)], 'TargetOutOfRange'),
        ('err-unaligned-branch', [r147.beq(0, 0, 2)], 'UnalignedTarget'),
        ('err-jal-out-of-range', [r147.jal(0, 1 << 20)], 'TargetOutOfRange'),
        ('err-unaligned-jal', [r147.jal(0, 6)], 'UnalignedTarget'),
        ('err-jal-negative', [r147.jal(0, -8)], 'TargetOutOfRange'),
        ('err-branch-negative', [r147.beq(0, 0, -4)], 'TargetOutOfRange'),
    ]


# ---------------------------------------------------------------------------
# 向量生成
# ---------------------------------------------------------------------------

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


def emit_vectors(value_cases, error_cases, path):
    lines = []
    lines.append('// 由 tools/round153_oracle.py 生成，请勿手改。')
    lines.append('// 真值来源：独立 Python 优化器 + 第 147 轮参考解释器执行原始/优化程序，')
    lines.append('//           比较 32 个寄存器、输出游标与输出窗口。')
    lines.append('// 重新生成：python tools/round153_oracle.py')
    lines.append('#pragma once')
    lines.append('')
    lines.append('namespace ASL::Test')
    lines.append('{')
    lines.append('    struct Rv32PeepholeCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        int InputCount;')
    lines.append('        unsigned int Input[%d];' % MAX_STORED_WORDS)
    lines.append('        int ExpectedCount;')
    lines.append('        unsigned int Expected[%d];' % MAX_STORED_WORDS)
    lines.append('        int MergeCount;')
    lines.append('        unsigned int ExpectedExit;')
    lines.append('        int OutputCount;')
    lines.append('        unsigned int Outputs[%d];' % MAX_STORED_OUTPUTS)
    lines.append('    };')
    lines.append('')
    lines.append('    struct Rv32PeepholeErrorCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        int InputCount;')
    lines.append('        unsigned int Input[8];')
    lines.append('        int ExpectedError;')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Rv32PeepholeCase Rv32PeepholeCases[] = {')
    for case in value_cases:
        lines.append('        // %s' % case['name'])
        lines.append('        {')
        lines.append('            "%s", %d,' % (case['name'], len(case['input'])))
        lines.append('            %s,' % format_words(case['input']))
        lines.append('            %d,' % len(case['optimized']))
        lines.append('            %s,' % format_words(case['optimized']))
        lines.append('            %d, 0x%08Xu, %d,' % (
            case['merges'], case['exit'], len(case['outputs'])))
        lines.append('            %s' % format_words(case['outputs']))
        lines.append('        },')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Rv32PeepholeErrorCase Rv32PeepholeErrorCases[] = {')
    for name, words, code in error_cases:
        lines.append('        { "%s", %d, %s, %d },' % (
            name, len(words), format_words(words), ERROR_CODES[code]))
    lines.append('    };')
    lines.append('}  // namespace ASL::Test')
    lines.append('')
    with open(path, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write('\n'.join(lines))
    print('[round153] 写入 %s：%d 值用例，%d 错误用例' % (
        path, len(value_cases), len(error_cases)))


def main():
    sources = build_handwritten() + build_mini_cases() + build_random_cases()
    value_cases = []
    total_before = 0
    total_after = 0
    for name, words in sources:
        assert len(words) <= MAX_STORED_WORDS, (name, len(words))
        optimized, stats = optimize(words)
        assert len(optimized) <= len(words), (name, '优化后变长', len(words), len(optimized))
        again, _ = optimize(optimized)
        assert again == optimized, (name, '优化结果不是不动点')
        machine, output_count, outputs = check_equivalence(name, words, optimized)
        total_before += len(words)
        total_after += len(optimized)
        value_cases.append({
            'name': name,
            'input': words,
            'optimized': optimized,
            'merges': stats['merges'],
            'exit': machine.regs[10],
            'outputs': outputs,
        })

    error_cases = []
    for name, words, code in build_error_cases():
        try:
            optimize(words)
        except OptError as failure:
            assert failure.code == code, (name, failure.code, code)
        else:
            raise AssertionError('%s 未报预期错误 %s' % (name, code))
        error_cases.append((name, words, code))

    print('[round153] 值用例 %d，指令 %d -> %d（删除 %d），错误用例 %d' % (
        len(value_cases), total_before, total_after,
        total_before - total_after, len(error_cases)))

    # 隐藏模糊测试：不写入向量，只验证等价性与不动点（扩大覆盖面）。
    fuzz_rng = random.Random(9153)
    fuzz_before = 0
    fuzz_after = 0
    for index in range(200):
        name = 'fuzz-straight-%03d' % index
        words = random_straight_program(fuzz_rng)
        optimized, _ = optimize(words)
        again, _ = optimize(optimized)
        assert again == optimized, (name, '优化结果不是不动点')
        check_equivalence(name, words, optimized)
        fuzz_before += len(words)
        fuzz_after += len(optimized)
    for index in range(200):
        name = 'fuzz-control-%03d' % index
        words = random_control_program(fuzz_rng)
        optimized, _ = optimize(words)
        again, _ = optimize(optimized)
        assert again == optimized, (name, '优化结果不是不动点')
        check_equivalence(name, words, optimized)
        fuzz_before += len(words)
        fuzz_after += len(optimized)
    print('[round153] 隐藏模糊 400 例通过：指令 %d -> %d' % (fuzz_before, fuzz_after))

    emit_vectors(value_cases, error_cases, 'tests/Round153Vectors.h')


if __name__ == '__main__':
    main()
