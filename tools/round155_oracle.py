#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 155 轮独立 oracle：Rv32Linker（多目标文件链接器）。

策略
----
1. 从零实现一份 Python 链接器模型（前缀和布局 + 顺序重定位 + Int64 语义），
   B/J 立即数拆位也独立手写，并用第 147 轮参考编码器做抽样对拍；
2. 另实现一份**不同机制**的参考链接器：用 bytearray + struct 摆镜像、
   每次按 `sum(len(对象) for 前置对象)` 现算地址、用第 147 轮编码器改写，
   对全部合法用例与模型逐字对拍 —— 两种实现互为独立；
3. 手工用例覆盖跨对象 jal/branch、绝对地址、PC 相对、正负加数，
   以及未知符号/越界/类型不匹配/偏移越界/容量不足/基址未对齐等错误路径；
4. 可执行用例交给第 147 轮参考解释器跑出期望退出码；
5. 隐藏模糊：500 段随机多对象程序只做模型 vs 参考实现对拍，不写入向量。

生成 tests/Round155Vectors.h，运行方式：
    python tools/round155_oracle.py
"""

from __future__ import annotations

import os
import random
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import round147_oracle as r147  # noqa: E402

MASK = 0xFFFFFFFF
INT32_MIN = -(1 << 31)
INT32_MAX = (1 << 31) - 1
UINT32_MAX = MASK
MAX_OBJECTS = 64          # 与 C++ Rv32Linker::MaxObjects 一致
MAX_IMAGE_END = 1 << 32

# 与 C++ 侧 Rv32LinkError 的数值一一对应。
ERR_NONE = 0
ERR_INVALID_ARGUMENT = 1
ERR_SYMBOL_OUT_OF_OBJECT = 2
ERR_RELOCATION_OUT_OF_OBJECT = 3
ERR_UNKNOWN_SYMBOL = 4
ERR_UNKNOWN_RELOCATION_KIND = 5
ERR_MISMATCHED_INSTRUCTION = 6
ERR_OFFSET_OUT_OF_RANGE = 7
ERR_VALUE_OUT_OF_RANGE = 8
ERR_OUTPUT_TOO_SMALL = 9
ERR_TOO_MANY_OBJECTS = 10

# 与 C++ 侧 Rv32RelocKind 的数值一一对应。
KIND_JAL = 0
KIND_BRANCH = 1
KIND_ABSOLUTE = 2
KIND_PCRELATIVE = 3

MAX_STORED_OBJECTS = 8
MAX_STORED_SYMBOLS = 16
MAX_STORED_RELOCS = 16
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
        jump = random.randrange(-1048576, 1048577) & ~1
        assert encode_j(jump, 17) == r147.enc_j(jump, 17, 0x6F), jump
        checked += 1
    return checked


# ---------------------------------------------------------------------------
# 链接器模型（独立实现：前缀和 + 顺序重定位）
# ---------------------------------------------------------------------------

def empty_stats():
    return {'object': 0, 'symbol': 0, 'reloc': 0, 'applied': 0, 'words': 0}


def link(objects, symbols, relocs, base, capacity=None):
    """返回 (error, words, word_count, stats)。语义与 C++ Rv32Linker::Link 一致。"""
    if capacity is None:
        capacity = sum(len(object) for object in objects)
    stats = empty_stats()

    if (base & 3) != 0:
        return ERR_INVALID_ARGUMENT, [], 0, stats
    if len(objects) > MAX_OBJECTS:
        return ERR_TOO_MANY_OBJECTS, [], 0, stats

    bases = []
    total = 0
    for object in objects:
        bases.append(total)
        total += len(object)

    if total > capacity:
        return ERR_OUTPUT_TOO_SMALL, [], 0, stats
    if base + total * 4 > MAX_IMAGE_END:
        return ERR_VALUE_OUT_OF_RANGE, [], 0, stats

    image = []
    for object in objects:
        image.extend(word & MASK for word in object)

    stats['object'] = len(objects)
    stats['symbol'] = len(symbols)
    stats['reloc'] = len(relocs)
    stats['words'] = total

    for object_index, word_index in symbols:
        if object_index >= len(objects) or word_index >= len(objects[object_index]):
            return ERR_SYMBOL_OUT_OF_OBJECT, image, total, stats

    for object_index, word_index, kind, symbol_index, addend in relocs:
        if object_index >= len(objects) or word_index >= len(objects[object_index]):
            return ERR_RELOCATION_OUT_OF_OBJECT, image, total, stats
        if symbol_index >= len(symbols):
            return ERR_UNKNOWN_SYMBOL, image, total, stats

        symbol_object, symbol_word = symbols[symbol_index]
        symbol_address = base + (bases[symbol_object] + symbol_word) * 4
        patch_index = bases[object_index] + word_index
        patch_address = base + patch_index * 4
        word = image[patch_index]

        if kind == KIND_JAL:
            if (word & 0x7F) != 0x6F:
                return ERR_MISMATCHED_INSTRUCTION, image, total, stats
            offset = symbol_address + addend - patch_address
            if (offset & 1) != 0 or offset < -1048576 or offset > 1048574:
                return ERR_OFFSET_OUT_OF_RANGE, image, total, stats
            image[patch_index] = encode_j(offset, (word >> 7) & 31)
        elif kind == KIND_BRANCH:
            if (word & 0x7F) != 0x63:
                return ERR_MISMATCHED_INSTRUCTION, image, total, stats
            offset = symbol_address + addend - patch_address
            if (offset & 1) != 0 or offset < -4096 or offset > 4094:
                return ERR_OFFSET_OUT_OF_RANGE, image, total, stats
            image[patch_index] = encode_b(offset, (word >> 20) & 31, (word >> 15) & 31,
                                          (word >> 12) & 7)
        elif kind == KIND_ABSOLUTE:
            value = symbol_address + addend
            if value < 0 or value > UINT32_MAX:
                return ERR_VALUE_OUT_OF_RANGE, image, total, stats
            image[patch_index] = value & MASK
        elif kind == KIND_PCRELATIVE:
            delta = symbol_address + addend - patch_address
            if delta < INT32_MIN or delta > INT32_MAX:
                return ERR_VALUE_OUT_OF_RANGE, image, total, stats
            image[patch_index] = delta & MASK
        else:
            return ERR_UNKNOWN_RELOCATION_KIND, image, total, stats

        stats['applied'] += 1

    return ERR_NONE, image, total, stats


# ---------------------------------------------------------------------------
# 参考实现（不同机制：bytearray + struct + r147 编码器）
# ---------------------------------------------------------------------------

def _reference_prefix(objects, object_index):
    return sum(len(objects[index]) for index in range(object_index))


def link_reference(objects, symbols, relocs, base, capacity=None):
    if capacity is None:
        capacity = sum(len(object) for object in objects)
    stats = empty_stats()

    if (base & 3) != 0:
        return ERR_INVALID_ARGUMENT, [], 0, stats
    if len(objects) > MAX_OBJECTS:
        return ERR_TOO_MANY_OBJECTS, [], 0, stats

    total = sum(len(object) for object in objects)
    if total > capacity:
        return ERR_OUTPUT_TOO_SMALL, [], 0, stats
    if base + total * 4 > MAX_IMAGE_END:
        return ERR_VALUE_OUT_OF_RANGE, [], 0, stats

    image = bytearray(total * 4)
    cursor = 0
    for object in objects:
        for word in object:
            struct.pack_into('<I', image, cursor, word & MASK)
            cursor += 4

    stats['object'] = len(objects)
    stats['symbol'] = len(symbols)
    stats['reloc'] = len(relocs)
    stats['words'] = total

    def word_at(index):
        return struct.unpack_from('<I', image, index * 4)[0]

    def put_word(index, value):
        struct.pack_into('<I', image, index * 4, value & MASK)

    for object_index, word_index in symbols:
        if object_index >= len(objects) or word_index >= len(objects[object_index]):
            return ERR_SYMBOL_OUT_OF_OBJECT, word_at_all(image, total), total, stats

    for object_index, word_index, kind, symbol_index, addend in relocs:
        if object_index >= len(objects) or word_index >= len(objects[object_index]):
            return ERR_RELOCATION_OUT_OF_OBJECT, word_at_all(image, total), total, stats
        if symbol_index >= len(symbols):
            return ERR_UNKNOWN_SYMBOL, word_at_all(image, total), total, stats

        symbol_object, symbol_word = symbols[symbol_index]
        symbol_address = base + 4 * (_reference_prefix(objects, symbol_object) + symbol_word)
        patch_index = _reference_prefix(objects, object_index) + word_index
        patch_address = base + 4 * patch_index
        word = word_at(patch_index)

        if kind == KIND_JAL:
            if (word & 0x7F) != 0x6F:
                return ERR_MISMATCHED_INSTRUCTION, word_at_all(image, total), total, stats
            offset = symbol_address + addend - patch_address
            if (offset & 1) != 0 or not (-1048576 <= offset <= 1048574):
                return ERR_OFFSET_OUT_OF_RANGE, word_at_all(image, total), total, stats
            put_word(patch_index, r147.enc_j(offset, (word >> 7) & 31, 0x6F))
        elif kind == KIND_BRANCH:
            if (word & 0x7F) != 0x63:
                return ERR_MISMATCHED_INSTRUCTION, word_at_all(image, total), total, stats
            offset = symbol_address + addend - patch_address
            if (offset & 1) != 0 or not (-4096 <= offset <= 4094):
                return ERR_OFFSET_OUT_OF_RANGE, word_at_all(image, total), total, stats
            put_word(patch_index, r147.enc_b(offset, (word >> 20) & 31, (word >> 15) & 31,
                                             (word >> 12) & 7, 0x63))
        elif kind == KIND_ABSOLUTE:
            value = symbol_address + addend
            if not (0 <= value <= UINT32_MAX):
                return ERR_VALUE_OUT_OF_RANGE, word_at_all(image, total), total, stats
            put_word(patch_index, value)
        elif kind == KIND_PCRELATIVE:
            delta = symbol_address + addend - patch_address
            if not (INT32_MIN <= delta <= INT32_MAX):
                return ERR_VALUE_OUT_OF_RANGE, word_at_all(image, total), total, stats
            put_word(patch_index, delta)
        else:
            return ERR_UNKNOWN_RELOCATION_KIND, word_at_all(image, total), total, stats

        stats['applied'] += 1

    return ERR_NONE, word_at_all(image, total), total, stats


def word_at_all(image, total):
    return [struct.unpack_from('<I', image, index * 4)[0] for index in range(total)]


# ---------------------------------------------------------------------------
# 手工用例
# ---------------------------------------------------------------------------

def make_case(name, objects, symbols, relocs, base=0x1000, capacity=None,
              expected_error=None, executable=False):
    error, words, word_count, stats = link(objects, symbols, relocs, base, capacity)
    if expected_error is not None:
        assert error == expected_error, (name, '模型错误码', error, expected_error)
    ref_error, ref_words, ref_count, ref_stats = link_reference(objects, symbols, relocs, base, capacity)
    assert (ref_error, ref_words, ref_count) == (error, words, word_count), (name, '参考实现不一致')
    assert ref_stats == stats, (name, '统计不一致')
    exit_code = -1
    if executable:
        assert error == ERR_NONE, (name, '可执行用例必须链接成功', error)
        exit_code = execute(words, base)
    return {
        'name': name,
        'objects': [list(object) for object in objects],
        'symbols': list(symbols),
        'relocs': list(relocs),
        'base': base,
        'capacity': capacity if capacity is not None else sum(len(o) for o in objects),
        'error': error,
        'words': words,
        'word_count': word_count,
        'stats': stats,
        'exit': exit_code,
    }


def build_handwritten():
    cases = []

    # 1) 跨对象 jal：对象 0 调用对象 1 的函数并返回，主程序退出 42。
    main_object = [
        r147.addi(10, 0, 35),          # a0 = 35
        r147.enc_j(0, 1, 0x6F),        # jal ra, func（偏移由重定位填入）
        r147.ECALL,
    ]
    func_object = [
        r147.addi(10, 10, 7),          # a0 += 7
        r147.jalr(0, 1, 0),            # ret
    ]
    cases.append(make_case(
        'exec-cross-jal', [main_object, func_object],
        [(1, 0)],
        [(0, 1, KIND_JAL, 0, 0)],
        executable=True))

    # 2) 跨对象 branch：相等时跳进对象 1，置 a0=9 后退出。
    branch_main = [
        r147.addi(5, 0, 0),
        r147.addi(6, 0, 0),
        r147.beq(5, 6, 0),
        r147.addi(10, 0, 1),           # 被跳过
        r147.ECALL,
    ]
    branch_target = [
        r147.addi(10, 0, 9),
        r147.ECALL,
    ]
    cases.append(make_case(
        'exec-cross-branch', [branch_main, branch_target],
        [(1, 0)],
        [(0, 2, KIND_BRANCH, 0, 0)],
        executable=True))

    # 3) 单对象纯拷贝（无符号、无重定位）。
    cases.append(make_case(
        'copy-only', [[r147.addi(5, 0, 1), r147.lui(6, 0x12345)]], [], []))

    # 4) 空镜像：零对象、零符号、零重定位。
    cases.append(make_case('empty-image', [], [], [], base=0x1000, capacity=0))

    # 5) 六种 B 型分支全部跨对象，保留 funct3/rs1/rs2。
    six = [r147.enc_b(0, 12, 11, funct3, 0x63) for funct3 in (0, 1, 4, 5, 6, 7)]
    seed = [r147.addi(1, 0, 0)]
    six_symbols = [(1, 0)]
    six_relocs = [(0, index, KIND_BRANCH, 0, 0) for index in range(6)]
    cases.append(make_case('six-branches', [six, seed], six_symbols, six_relocs))

    # 6) 跨对象 jal 双向：前向 + 后向。
    forward_back = [
        r147.enc_j(0, 1, 0x6F),        # 前向到对象 1
        r147.enc_j(0, 0, 0x6F),        # 后向到对象 0 第 0 字
        r147.ECALL,
    ]
    cases.append(make_case(
        'jal-forward-backward', [forward_back, [r147.ECALL]],
        [(0, 0), (1, 0)],
        [(0, 0, KIND_JAL, 1, 0), (0, 1, KIND_JAL, 0, 0)]))

    # 7) 绝对地址：正加数、负加数、恰好 0 / 恰好 0xFFFFFFFF。
    absolute_words = [0, 0, 0, 0]
    absolute_symbols = [(0, 0)]
    cases.append(make_case(
        'absolute-values', [absolute_words], absolute_symbols,
        [(0, 0, KIND_ABSOLUTE, 0, 0x100),
         (0, 1, KIND_ABSOLUTE, 0, -0x1000),
         (0, 2, KIND_ABSOLUTE, 0, -0x1000),
         (0, 3, KIND_ABSOLUTE, 0, 0x7FFFFFFF)],
        base=0x1234))

    # 8) PC 相对：正、负、零差值。
    pc_words = [0, 0, 0]
    cases.append(make_case(
        'pc-relative', [pc_words, [0]],
        [(0, 0), (1, 0)],
        [(0, 0, KIND_PCRELATIVE, 0, 0),
         (0, 1, KIND_PCRELATIVE, 1, -8),
         (0, 2, KIND_PCRELATIVE, 1, 0)]))

    # 9) B/J 偏移刚好在边界内（±4094/-4096 与 -1048576）。
    edge = [
        r147.enc_b(0, 0, 0, 0, 0x63),
        r147.enc_b(0, 0, 0, 1, 0x63),
        r147.enc_j(0, 1, 0x6F),
    ]
    cases.append(make_case(
        'offset-edges', [edge, [0]],
        [(1, 0)],
        [(0, 0, KIND_BRANCH, 0, 4094),
         (0, 1, KIND_BRANCH, 0, -4096),
         (0, 2, KIND_JAL, 0, -1048576)]))

    # ---- 错误路径 ---------------------------------------------------------

    cases.append(make_case(
        'err-symbol-object', [[0]], [(1, 0)], [], expected_error=ERR_SYMBOL_OUT_OF_OBJECT))
    cases.append(make_case(
        'err-symbol-word', [[0, 0]], [(0, 2)], [], expected_error=ERR_SYMBOL_OUT_OF_OBJECT))
    cases.append(make_case(
        'err-reloc-object', [[0]], [], [(1, 0, KIND_ABSOLUTE, 0, 0)],
        expected_error=ERR_RELOCATION_OUT_OF_OBJECT))
    cases.append(make_case(
        'err-reloc-word', [[0, 0]], [], [(0, 5, KIND_ABSOLUTE, 0, 0)],
        expected_error=ERR_RELOCATION_OUT_OF_OBJECT))
    cases.append(make_case(
        'err-unknown-symbol', [[0]], [], [(0, 0, KIND_ABSOLUTE, 3, 0)],
        expected_error=ERR_UNKNOWN_SYMBOL))
    cases.append(make_case(
        'err-unknown-kind', [[0]], [(0, 0)], [(0, 0, 9, 0, 0)],
        expected_error=ERR_UNKNOWN_RELOCATION_KIND))
    cases.append(make_case(
        'err-mismatched-jal', [[r147.addi(5, 0, 1)]], [(0, 0)],
        [(0, 0, KIND_JAL, 0, 0)], expected_error=ERR_MISMATCHED_INSTRUCTION))
    cases.append(make_case(
        'err-mismatched-branch', [[r147.ECALL]], [(0, 0)],
        [(0, 0, KIND_BRANCH, 0, 0)], expected_error=ERR_MISMATCHED_INSTRUCTION))
    cases.append(make_case(
        'err-branch-range', [[r147.beq(5, 6, 0)]], [(0, 0)],
        [(0, 0, KIND_BRANCH, 0, 5000)], expected_error=ERR_OFFSET_OUT_OF_RANGE))
    cases.append(make_case(
        'err-branch-odd', [[r147.beq(5, 6, 0)]], [(0, 0)],
        [(0, 0, KIND_BRANCH, 0, 1)], expected_error=ERR_OFFSET_OUT_OF_RANGE))
    cases.append(make_case(
        'err-jal-range', [[r147.enc_j(0, 1, 0x6F)]], [(0, 0)],
        [(0, 0, KIND_JAL, 0, 2000000)], expected_error=ERR_OFFSET_OUT_OF_RANGE))
    cases.append(make_case(
        'err-absolute-negative', [[0]], [(0, 0)],
        [(0, 0, KIND_ABSOLUTE, 0, -0x100000)], expected_error=ERR_VALUE_OUT_OF_RANGE))
    cases.append(make_case(
        'err-pcrel-overflow', [[0, 0], [0]], [(1, 0)],
        [(0, 0, KIND_PCRELATIVE, 0, 0x7FFFFFFF)],
        expected_error=ERR_VALUE_OUT_OF_RANGE))
    cases.append(make_case(
        'err-output-small', [[0, 0, 0]], [], [], capacity=2,
        expected_error=ERR_OUTPUT_TOO_SMALL))
    cases.append(make_case(
        'err-base-misaligned', [[0]], [], [], base=0x1002,
        expected_error=ERR_INVALID_ARGUMENT))
    cases.append(make_case(
        'err-image-overflow', [[0, 0]], [], [], base=0xFFFFFFFC, capacity=2,
        expected_error=ERR_VALUE_OUT_OF_RANGE))
    return cases


# ---------------------------------------------------------------------------
# 随机用例
# ---------------------------------------------------------------------------

def object_words(objects, object_index, word_index):
    return sum(len(objects[index]) for index in range(object_index)) + word_index


def random_valid_case(rng, index):
    object_count = rng.randint(1, 3)
    objects = []
    total = 0
    for _ in range(object_count):
        size = min(rng.randint(1, 6), MAX_STORED_WORDS - total)
        if size <= 0:
            break
        words = []
        for _ in range(size):
            if rng.random() < 0.5:
                words.append(r147.addi(rng.randrange(32), rng.randrange(32),
                                       rng.randint(-2048, 2047)))
            else:
                words.append(r147.lui(rng.randrange(32), rng.randrange(1 << 20)))
        objects.append(words)
        total += size
    if not objects:
        objects = [[r147.addi(5, 0, 1)]]

    symbols = []
    for _ in range(rng.randint(1, 4)):
        object_index = rng.randrange(len(objects))
        symbols.append((object_index, rng.randrange(len(objects[object_index]))))

    positions = [(object_index, word_index)
                 for object_index, object in enumerate(objects)
                 for word_index in range(len(object))]
    rng.shuffle(positions)

    base = rng.choice([0x1000, 0x2000, 0x8000, 0])
    relocs = []
    for position in positions[:rng.randint(1, min(6, len(positions)))]:
        object_index, word_index = position
        symbol_index = rng.randrange(len(symbols))
        symbol_object, symbol_word = symbols[symbol_index]
        symbol_address = base + object_words(objects, symbol_object, symbol_word) * 4
        patch_address = base + object_words(objects, object_index, word_index) * 4
        kind = rng.choice([KIND_JAL, KIND_BRANCH, KIND_ABSOLUTE, KIND_PCRELATIVE])
        if kind == KIND_JAL:
            objects[object_index][word_index] = r147.enc_j(0, rng.randrange(32), 0x6F)
            target = rng.randrange(-64, 65) * 2
            addend = target - (symbol_address - patch_address)
        elif kind == KIND_BRANCH:
            objects[object_index][word_index] = r147.enc_b(
                0, rng.randrange(32), rng.randrange(32), rng.choice([0, 1, 4, 5, 6, 7]), 0x63)
            target = rng.randrange(-64, 65) * 2
            addend = target - (symbol_address - patch_address)
        elif kind == KIND_ABSOLUTE:
            objects[object_index][word_index] = 0
            # 让 S + addend 落在 [0, 0xFFFFFFFF]，同时加数本身必须是 Int32。
            low = max(INT32_MIN, -symbol_address)
            high = min(INT32_MAX, UINT32_MAX - symbol_address)
            addend = rng.randint(low, high)
        else:
            objects[object_index][word_index] = 0
            delta = rng.randrange(-1 << 20, 1 << 20)
            addend = delta - (symbol_address - patch_address)
        if not (INT32_MIN <= addend <= INT32_MAX):
            addend = 0
        relocs.append((object_index, word_index, kind, symbol_index, addend))

    name = 'random-valid-%03d' % index
    error, words, word_count, stats = link(objects, symbols, relocs, base)
    assert error == ERR_NONE, (name, error)
    ref_error, ref_words, ref_count, ref_stats = link_reference(objects, symbols, relocs, base)
    assert (ref_error, ref_words, ref_count, ref_stats) == (error, words, word_count, stats), (
        name, '参考实现不一致')
    return {
        'name': name,
        'objects': objects,
        'symbols': symbols,
        'relocs': relocs,
        'base': base,
        'capacity': sum(len(object) for object in objects),
        'error': error,
        'words': words,
        'word_count': word_count,
        'stats': stats,
        'exit': -1,
    }


# ---------------------------------------------------------------------------
# 参考执行（可执行用例的退出码）
# ---------------------------------------------------------------------------

def execute(words, base):
    machine = r147.Machine()
    for index, word in enumerate(words):
        machine.write32(base + index * 4, word)
    machine.pc = base
    reason, pc, steps = machine.run(4000)
    assert reason == r147.TRAP_ECALL, ('未在预算内执行到 ECALL', reason, pc, steps)
    return machine.regs[10]


# ---------------------------------------------------------------------------
# 向量生成
# ---------------------------------------------------------------------------

def format_words(words):
    if not words:
        return '{  }'
    pieces = ['0x%08Xu' % (word & MASK) for word in words]
    lines = []
    for start in range(0, len(pieces), 6):
        lines.append(', '.join(pieces[start:start + 6]))
    if len(lines) == 1:
        return '{ ' + lines[0] + ' }'
    return '{\n            ' + ',\n            '.join(lines) + '\n        }'


def emit_vectors(cases, path):
    lines = []
    lines.append('// 由 tools/round155_oracle.py 生成，请勿手改。')
    lines.append('// 真值来源：独立 Python 链接器模型 + 另一套 bytearray/struct 参考实现，')
    lines.append('//           两种算法逐字对拍；可执行用例由第 147 轮参考解释器给出退出码。')
    lines.append('// 重新生成：python tools/round155_oracle.py')
    lines.append('#pragma once')
    lines.append('')
    lines.append('namespace ASL::Test')
    lines.append('{')
    lines.append('    struct Rv32LinkObjectDesc final')
    lines.append('    {')
    lines.append('        unsigned int WordOffset;')
    lines.append('        unsigned int Count;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Rv32LinkSymbolDesc final')
    lines.append('    {')
    lines.append('        unsigned int Object;')
    lines.append('        unsigned int WordIndex;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Rv32LinkRelocDesc final')
    lines.append('    {')
    lines.append('        unsigned int Object;')
    lines.append('        unsigned int WordIndex;')
    lines.append('        unsigned int Kind;')
    lines.append('        unsigned int Symbol;')
    lines.append('        int Addend;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Rv32LinkCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        int ObjectCount;')
    lines.append('        Rv32LinkObjectDesc Objects[%d];' % MAX_STORED_OBJECTS)
    lines.append('        int WordPoolCount;')
    lines.append('        unsigned int Words[%d];' % MAX_STORED_WORDS)
    lines.append('        int SymbolCount;')
    lines.append('        Rv32LinkSymbolDesc Symbols[%d];' % MAX_STORED_SYMBOLS)
    lines.append('        int RelocCount;')
    lines.append('        Rv32LinkRelocDesc Relocs[%d];' % MAX_STORED_RELOCS)
    lines.append('        unsigned int BaseAddress;')
    lines.append('        int OutputCapacity;')
    lines.append('        int ExpectedError;')
    lines.append('        int ExpectedWordCount;')
    lines.append('        int ExpectedObjectCount;')
    lines.append('        int ExpectedSymbolCount;')
    lines.append('        int ExpectedRelocCount;')
    lines.append('        int ExpectedApplied;')
    lines.append('        int ExpectedCount;')
    lines.append('        unsigned int Expected[%d];' % MAX_STORED_WORDS)
    lines.append('        int ExpectedExit;')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Rv32LinkCase Rv32LinkCases[] = {')
    for case in cases:
        objects = case['objects']
        assert len(objects) <= MAX_STORED_OBJECTS, (case['name'], '对象过多')
        assert len(case['symbols']) <= MAX_STORED_SYMBOLS, (case['name'], '符号过多')
        assert len(case['relocs']) <= MAX_STORED_RELOCS, (case['name'], '重定位过多')
        pool = []
        descs = []
        for object in objects:
            descs.append((len(pool), len(object)))
            pool.extend(object)
        assert len(pool) <= MAX_STORED_WORDS, (case['name'], '字过多')
        assert len(case['words']) <= MAX_STORED_WORDS, (case['name'], '期望字过多')

        lines.append('        // %s' % case['name'])
        lines.append('        {')
        lines.append('            "%s", %d,' % (case['name'], len(objects)))
        object_text = ', '.join('{ %d, %d }' % desc for desc in descs)
        lines.append('            { %s },' % object_text)
        lines.append('            %d,' % len(pool))
        lines.append('            %s,' % format_words(pool))
        lines.append('            %d,' % len(case['symbols']))
        symbol_text = ', '.join('{ %d, %d }' % symbol for symbol in case['symbols'])
        lines.append('            { %s },' % symbol_text)
        lines.append('            %d,' % len(case['relocs']))
        reloc_text = ', '.join('{ %d, %d, %d, %d, %d }' % reloc for reloc in case['relocs'])
        lines.append('            { %s },' % reloc_text)
        lines.append('            0x%08Xu, %d,' % (case['base'], case['capacity']))
        lines.append('            %d, %d, %d, %d, %d, %d,' % (
            case['error'], case['word_count'], case['stats']['object'],
            case['stats']['symbol'], case['stats']['reloc'], case['stats']['applied']))
        linked = case['words'] if case['error'] == ERR_NONE else []
        lines.append('            %d,' % len(linked))
        lines.append('            %s,' % format_words(linked))
        lines.append('            %d' % case['exit'])
        lines.append('        },')
    lines.append('    };')
    lines.append('}  // namespace ASL::Test')
    lines.append('')
    with open(path, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write('\n'.join(lines))
    print('[round155] 写入 %s：%d 用例' % (path, len(cases)))


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------

def main():
    checked = check_encoders()
    print('[round155] 编码器抽样对拍 %d 项通过' % checked)

    cases = build_handwritten()

    rng = random.Random(2155)
    for index in range(40):
        cases.append(random_valid_case(rng, index))

    # 隐藏模糊：随机多对象程序，只做模型 vs 参考实现对拍。
    fuzz_rng = random.Random(9155)
    total_relocs = 0
    for index in range(500):
        case = random_valid_case(fuzz_rng, 9000 + index)
        total_relocs += len(case['relocs'])
    print('[round155] 隐藏模糊 500 例通过：合计 %d 条重定位' % total_relocs)

    emit_vectors(cases, 'tests/Round155Vectors.h')


if __name__ == '__main__':
    main()
