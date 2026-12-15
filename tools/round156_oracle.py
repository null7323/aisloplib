#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 156 轮独立 oracle：Rv32ControlFlow（RV32IM 静态控制流图）。

策略
----
1. 从零实现一份 Python 控制流图模型：leader 标记 -> 切块 -> 生成后继 ->
   迭代 DFS 求可达性/反向后序/回边，B/J 立即数拆位手写；
2. 另实现一份**不同结构**的参考实现：用集合维护 leader、用 bisect 做
   字->块映射、递归 DFS，与模型逐块逐边对拍；
3. 手工用例覆盖直线、if/else、后向循环、前向 jal、jalr、外部/未对齐
   目标、非法编码、ecall 切块、双循环与 32 位地址回绕；
4. 可执行用例用第 147 轮参考解释器记录真实执行轨迹，验证每个访问字
   所属块可达、且相邻访问字之间存在对应的块间边；
5. 隐藏模糊：500 段随机控制流程序只做模型 vs 参考实现对拍，不写入向量。

生成 tests/Round156Vectors.h，运行方式：
    python tools/round156_oracle.py
"""

from __future__ import annotations

import bisect
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import round147_oracle as r147  # noqa: E402

MASK = 0xFFFFFFFF

# 与 C++ 侧 Rv32CfgError 的数值一一对应。
ERR_NONE = 0
ERR_INVALID_ARGUMENT = 1
ERR_TOO_MANY_WORDS = 2
ERR_TOO_MANY_BLOCKS = 3

# 与 C++ 侧 Rv32CfgEdgeKind 的数值一一对应。
EDGE_FALLTHROUGH = 0
EDGE_BRANCH = 1
EDGE_JUMP = 2
EDGE_INDIRECT = 3
EDGE_EXTERNAL = 4

INVALID_BLOCK = 0xFFFFFFFF

MAX_STORED_WORDS = 32
MAX_STORED_BLOCKS = 32

# 容量档位：0 常规、1 小容量（测 TooManyWords/TooManyBlocks）。
PROFILES = {
    0: (64, 64),
    1: (16, 4),
    2: (8, 8),
}


def sext(value, bits):
    sign = 1 << (bits - 1)
    return (value & (sign - 1)) - (value & sign)


def u32(value):
    return value & MASK


def imm_b(word):
    bits = (((word >> 31) & 1) << 12) | (((word >> 7) & 1) << 11) \
           | (((word >> 25) & 0x3F) << 5) | (((word >> 8) & 0xF) << 1)
    return sext(bits, 13)


def imm_j(word):
    bits = (((word >> 31) & 1) << 20) | (((word >> 12) & 0xFF) << 12) \
           | (((word >> 20) & 1) << 11) | (((word >> 21) & 0x3FF) << 1)
    return sext(bits, 21)


def classify(word):
    """返回 (种类, 有符号偏移) 或 None（非法/非控制指令）。"""
    opcode = word & 0x7F
    if opcode == 0x6F:
        return ('jal', imm_j(word))
    if opcode == 0x63:
        funct3 = (word >> 12) & 7
        if funct3 in (0, 1, 4, 5, 6, 7):
            return ('branch', imm_b(word))
        return None
    if opcode == 0x67:
        if ((word >> 12) & 7) == 0:
            return ('jalr', 0)
        return None
    if word == 0x00000073:
        return ('ecall', 0)
    if word == 0x00100073:
        return ('ebreak', 0)
    return None


def target_word(from_word, offset, word_count):
    if (offset & 3) != 0:
        return None
    target = from_word + offset // 4
    if target < 0 or target >= word_count:
        return None
    return target


def word_address(base, word_index):
    return u32(base + word_index * 4)


def external_address(base, from_word, offset):
    return u32(base + from_word * 4 + offset)


# ---------------------------------------------------------------------------
# 模型：leader 扫描 + 前向切块 + 迭代 DFS
# ---------------------------------------------------------------------------

def empty_result():
    return {
        'error': ERR_NONE,
        'blocks': [],
        'reachable': 0,
        'back_edges': 0,
        'block_of': [],
    }


def build(words, base, word_capacity=64, block_capacity=64):
    result = empty_result()
    if not words:
        result['error'] = ERR_INVALID_ARGUMENT
        return result
    count = len(words)
    if count > word_capacity:
        result['error'] = ERR_TOO_MANY_WORDS
        return result

    leader = [False] * count
    leader[0] = True
    for i in range(count):
        info = classify(words[i])
        if info is None:
            continue
        kind, offset = info
        if i + 1 < count:
            leader[i + 1] = True
        if kind in ('jal', 'branch'):
            target = target_word(i, offset, count)
            if target is not None:
                leader[target] = True

    block_of = [0] * count
    block_count = 0
    for i in range(count):
        if leader[i]:
            if block_count >= block_capacity:
                result['error'] = ERR_TOO_MANY_BLOCKS
                return result
            block_count += 1
        block_of[i] = block_count - 1

    starts = [i for i in range(count) if leader[i]]
    blocks = []
    for index, start in enumerate(starts):
        end = starts[index + 1] if index + 1 < len(starts) else count
        blocks.append({'start': start, 'count': end - start, 'edges': []})

    def add_edge(block, kind, target, address):
        block['edges'].append((kind, target, address))

    for block in blocks:
        start = block['start']
        last = start + block['count'] - 1
        next_word = last + 1
        has_fallthrough = next_word < count
        info = classify(words[last])
        if info is None:
            if has_fallthrough:
                add_edge(block, EDGE_FALLTHROUGH, block_of[next_word], word_address(base, next_word))
            continue
        kind, offset = info
        if kind == 'jal':
            target = target_word(last, offset, count)
            if target is not None:
                add_edge(block, EDGE_JUMP, block_of[target], word_address(base, target))
            else:
                add_edge(block, EDGE_EXTERNAL, INVALID_BLOCK, external_address(base, last, offset))
        elif kind == 'branch':
            target = target_word(last, offset, count)
            if target is not None:
                add_edge(block, EDGE_BRANCH, block_of[target], word_address(base, target))
            else:
                add_edge(block, EDGE_EXTERNAL, INVALID_BLOCK, external_address(base, last, offset))
            if has_fallthrough:
                add_edge(block, EDGE_FALLTHROUGH, block_of[next_word], word_address(base, next_word))
        elif kind == 'jalr':
            add_edge(block, EDGE_INDIRECT, INVALID_BLOCK, 0)
        else:  # ecall / ebreak
            pass

    visit = [0] * block_count
    next_edge = [0] * block_count
    stack = []
    post = []
    back_edges = 0
    if block_count != 0:
        visit[0] = 1
        stack.append(0)
        while stack:
            block = stack[-1]
            edges = blocks[block]['edges']
            if next_edge[block] < len(edges):
                _, target, _ = edges[next_edge[block]]
                next_edge[block] += 1
                if target == INVALID_BLOCK:
                    continue
                if visit[target] == 0:
                    visit[target] = 1
                    next_edge[target] = 0
                    stack.append(target)
                elif visit[target] == 1:
                    back_edges += 1
                    blocks[target]['loop_header'] = True
            else:
                visit[block] = 2
                post.append(block)
                stack.pop()

    for block in blocks:
        block.setdefault('reachable', False)
        block.setdefault('loop_header', False)
        block['rpo'] = INVALID_BLOCK
    for rank, block in enumerate(post):
        blocks[block]['reachable'] = True
        blocks[block]['rpo'] = len(post) - 1 - rank

    result['blocks'] = blocks
    result['reachable'] = len(post)
    result['back_edges'] = back_edges
    result['block_of'] = block_of
    return result


# ---------------------------------------------------------------------------
# 参考实现：集合 leader + bisect 映射 + 递归 DFS
# ---------------------------------------------------------------------------

def build_reference(words, base, word_capacity=64, block_capacity=64):
    result = empty_result()
    if words is None or len(words) == 0:
        result['error'] = ERR_INVALID_ARGUMENT
        return result
    count = len(words)
    if count > word_capacity:
        result['error'] = ERR_TOO_MANY_WORDS
        return result

    records = [classify(word) for word in words]
    leaders = {0}
    for index, info in enumerate(records):
        if info is None:
            continue
        if index + 1 < count:
            leaders.add(index + 1)
        if info[0] in ('jal', 'branch'):
            target = target_word(index, info[1], count)
            if target is not None:
                leaders.add(target)

    starts = sorted(leaders)
    if len(starts) > block_capacity:
        result['error'] = ERR_TOO_MANY_BLOCKS
        return result

    block_of = [bisect.bisect_right(starts, index) - 1 for index in range(count)]
    blocks = []
    for order, start in enumerate(starts):
        end = starts[order + 1] if order + 1 < len(starts) else count
        blocks.append({'start': start, 'count': end - start, 'edges': [],
                       'reachable': False, 'loop_header': False, 'rpo': INVALID_BLOCK})

    for block in blocks:
        last = block['start'] + block['count'] - 1
        info = records[last]
        if info is None:
            if last + 1 < count:
                block['edges'].append((EDGE_FALLTHROUGH, block_of[last + 1],
                                       base + (last + 1) * 4 & MASK))
            continue
        kind, offset = info
        if kind == 'jal':
            target = target_word(last, offset, count)
            if target is None:
                block['edges'].append((EDGE_EXTERNAL, INVALID_BLOCK,
                                       u32(u32(base + last * 4) + u32(offset))))
            else:
                block['edges'].append((EDGE_JUMP, block_of[target], u32(base + target * 4)))
        elif kind == 'branch':
            target = target_word(last, offset, count)
            if target is None:
                block['edges'].append((EDGE_EXTERNAL, INVALID_BLOCK,
                                       u32(u32(base + last * 4) + u32(offset))))
            else:
                block['edges'].append((EDGE_BRANCH, block_of[target], u32(base + target * 4)))
            if last + 1 < count:
                block['edges'].append((EDGE_FALLTHROUGH, block_of[last + 1],
                                       u32(base + (last + 1) * 4)))
        elif kind == 'jalr':
            block['edges'].append((EDGE_INDIRECT, INVALID_BLOCK, 0))
        else:
            pass

    visit = [0] * len(blocks)
    post = []
    back_edges = [0]

    def dfs(block):
        visit[block] = 1
        for _, target, _ in blocks[block]['edges']:
            if target == INVALID_BLOCK:
                continue
            if visit[target] == 0:
                dfs(target)
            elif visit[target] == 1:
                back_edges[0] += 1
                blocks[target]['loop_header'] = True
        visit[block] = 2
        post.append(block)

    if blocks:
        dfs(0)

    for rank, block in enumerate(post):
        blocks[block]['reachable'] = True
        blocks[block]['rpo'] = len(post) - 1 - rank

    result['blocks'] = blocks
    result['reachable'] = len(post)
    result['back_edges'] = back_edges[0]
    result['block_of'] = block_of
    return result


def summarize(result):
    blocks = tuple(
        (block['start'], block['count'], tuple(block['edges']),
         block['reachable'], block['loop_header'], block['rpo'])
        for block in result['blocks'])
    return (result['error'], blocks, result['reachable'], result['back_edges'])


def check_both(words, base, profile=0):
    word_capacity, block_capacity = PROFILES[profile]
    model = build(words, base, word_capacity, block_capacity)
    reference = build_reference(words, base, word_capacity, block_capacity)
    assert summarize(model) == summarize(reference), (
        '模型与参考实现不一致', profile, hex(base), words)
    return model


# ---------------------------------------------------------------------------
# 真实执行轨迹校验
# ---------------------------------------------------------------------------

def trace_words(words, base):
    machine = r147.Machine()
    for index, word in enumerate(words):
        machine.write32(base + index * 4, word)
    machine.pc = base
    trace = []
    for _ in range(4000):
        trace.append((machine.pc - base) // 4)
        trapped = machine.step()
        if trapped is not None:
            assert trapped[0] == r147.TRAP_ECALL, ('执行未在 ECALL 结束', trapped)
            return trace
    raise AssertionError('执行超出预算')


def check_trace(words, base, result):
    trace = trace_words(words, base)
    block_of = result['block_of']
    blocks = result['blocks']
    for word_index in trace:
        assert 0 <= word_index < len(words), word_index
        block = block_of[word_index]
        assert blocks[block]['reachable'], ('执行访问了不可达块', word_index, block)
    for current, following in zip(trace, trace[1:]):
        from_block = block_of[current]
        to_block = block_of[following]
        if from_block == to_block:
            continue
        targets = {target for _, target, _ in blocks[from_block]['edges']
                   if target != INVALID_BLOCK}
        assert to_block in targets, ('轨迹转移缺少对应边', current, following, from_block, to_block)


# ---------------------------------------------------------------------------
# 手工用例
# ---------------------------------------------------------------------------

def make_case(name, words, base=0x1000, profile=0, executable=False,
              expected_error=ERR_NONE):
    result = check_both(words, base, profile)
    assert result['error'] == expected_error, (name, '错误码', result['error'], expected_error)
    if executable:
        assert result['error'] == ERR_NONE, (name, '可执行用例必须构建成功')
        check_trace(words, base, result)
    return {
        'name': name,
        'words': list(words),
        'base': base,
        'profile': profile,
        'error': result['error'],
        'blocks': result['blocks'],
        'reachable': result['reachable'],
        'back_edges': result['back_edges'],
    }


def build_handwritten():
    cases = []

    # 1) 直线代码：单块、无边。
    cases.append(make_case('straight-line', [
        r147.addi(5, 0, 1),
        r147.lui(6, 0x12345),
        r147.add(7, 5, 6),
        r147.ECALL,
    ]))

    # 2) if/else 前向分支（分支命中时跳过一块）。
    if_else = [
        r147.addi(10, 0, 0),
        r147.beq(10, 0, 8),          # 目标 = 第 3 字
        r147.addi(10, 0, 1),
        r147.addi(10, 0, 2),
        r147.ECALL,
    ]
    cases.append(make_case('if-else', if_else, executable=True))

    # 3) 后向循环：分支与顺序后继都在同一块尾部。
    loop = [
        r147.addi(5, 0, 0),
        r147.addi(6, 0, 3),
        r147.addi(5, 5, 1),
        r147.bne(5, 6, -4),          # 目标 = 第 2 字
        r147.ECALL,
    ]
    cases.append(make_case('loop-backward', loop, executable=True))

    # 4) 前向 jal 跳过一条指令，被跳过块不可达。
    jal_forward = [
        r147.enc_j(8, 0, 0x6F),      # 目标 = 第 2 字
        r147.addi(10, 0, 99),
        r147.addi(10, 0, 7),
        r147.ECALL,
    ]
    cases.append(make_case('jal-forward', jal_forward, executable=True))

    # 5) jalr：间接边，顺序块不可达。
    cases.append(make_case('jalr-indirect', [
        r147.jalr(0, 1, 0),
        r147.ECALL,
    ]))

    # 6) 分支目标越界 -> 外部边；顺序边仍在。
    cases.append(make_case('branch-external', [
        r147.beq(1, 2, 4094),
        r147.addi(5, 0, 1),
        r147.ECALL,
    ]))

    # 7) 未对齐目标（+2）-> 外部边，不创建块。
    cases.append(make_case('branch-unaligned', [
        r147.beq(1, 2, 2),
        r147.addi(5, 0, 1),
        r147.ECALL,
    ]))

    # 8) 非法编码按普通指令处理，不切块。
    cases.append(make_case('illegal-fallthrough', [
        0xFFFFFFFF,
        r147.addi(5, 0, 1),
        r147.ECALL,
    ]))

    # 9) 非法分支 funct3=2 -> 非法编码 -> 顺序后继。
    cases.append(make_case('illegal-branch-funct3', [
        r147.enc_b(8, 1, 2, 2, 0x63),
        r147.addi(5, 0, 1),
        r147.ECALL,
    ]))

    # 10) ecall 是终结符：后面的块不可达。
    cases.append(make_case('ecall-splits', [
        r147.addi(5, 0, 1),
        r147.ECALL,
        r147.addi(6, 0, 2),
        r147.ECALL,
    ]))

    # 11) 最后一条是自环分支：只有目标边、没有顺序边。
    cases.append(make_case('branch-last-self', [
        r147.beq(0, 0, 0),
    ]))

    # 12) 两个相邻回边循环。
    cases.append(make_case('two-loops', [
        r147.addi(5, 0, 0),
        r147.addi(5, 5, 1),
        r147.bne(5, 0, -4),
        r147.addi(6, 0, 0),
        r147.addi(6, 6, 1),
        r147.bne(6, 0, -4),
        r147.ECALL,
    ]))

    # 13) 基址接近 4 GiB 的回绕：外部目标地址按 32 位回绕。
    cases.append(make_case('external-wrap', [
        r147.beq(1, 2, 4094),
        r147.addi(5, 0, 1),
        r147.ECALL,
    ], base=0xFFFFFFF0))

    # 14) 外部 jal 目标（偏移 1048572，超出镜像）。
    cases.append(make_case('jal-external', [
        r147.enc_j(1048572, 0, 0x6F),
        r147.ECALL,
    ]))

    # ---- 错误路径 ---------------------------------------------------------
    cases.append(make_case('err-empty', [], expected_error=ERR_INVALID_ARGUMENT))

    # 17 字 > profile 1 的 16 字容量。
    many_words = [r147.addi(5, 5, 1) for _ in range(17)]
    cases.append(make_case('err-too-many-words', many_words, profile=1,
                           expected_error=ERR_TOO_MANY_WORDS))

    # 9 个 leader > profile 1 的 4 块容量（ecall 逐条切块）。
    many_blocks = [r147.ECALL if index % 2 == 0 else r147.addi(5, 5, 1)
                   for index in range(9)]
    cases.append(make_case('err-too-many-blocks', many_blocks, profile=1,
                           expected_error=ERR_TOO_MANY_BLOCKS))
    return cases


# ---------------------------------------------------------------------------
# 随机用例
# ---------------------------------------------------------------------------

def random_program(rng):
    count = rng.randint(3, 20)
    words = []
    for _ in range(count):
        roll = rng.random()
        if roll < 0.55:
            words.append(r147.addi(rng.randrange(32), rng.randrange(32),
                                   rng.randint(-2048, 2047)))
        elif roll < 0.75:
            words.append(r147.lui(rng.randrange(32), rng.randrange(1 << 20)))
        elif roll < 0.85:
            words.append(r147.enc_r(0, rng.randrange(32), rng.randrange(32), 0,
                                    rng.randrange(32), 0x33))
        else:
            words.append(0xFFFFFFFF)

    for _ in range(rng.randint(1, 4)):
        index = rng.randrange(count)
        roll = rng.random()
        if roll < 0.50:
            target = rng.randrange(count)
            offset = (target - index) * 4
            funct3 = rng.choice([0, 1, 4, 5, 6, 7])
            words[index] = r147.enc_b(offset, rng.randrange(32), rng.randrange(32),
                                      funct3, 0x63)
        elif roll < 0.75:
            target = rng.randrange(count)
            offset = (target - index) * 4
            words[index] = r147.enc_j(offset, rng.randrange(32), 0x6F)
        elif roll < 0.88:
            words[index] = r147.jalr(rng.randrange(32), rng.randrange(32),
                                     rng.randint(-2048, 2047))
        elif roll < 0.95:
            words[index] = r147.enc_b(2, 1, 2, 2, 0x63)
        else:
            words[index] = r147.ECALL
    return words


def random_case(rng, index):
    words = random_program(rng)
    base = rng.choice([0x1000, 0x8000, 0xFFFF0000, 0])
    result = check_both(words, base, 0)
    assert result['error'] == ERR_NONE, ('random-%03d' % index, result['error'])
    return {
        'name': 'random-%03d' % index,
        'words': words,
        'base': base,
        'profile': 0,
        'error': result['error'],
        'blocks': result['blocks'],
        'reachable': result['reachable'],
        'back_edges': result['back_edges'],
    }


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


def format_blocks(blocks):
    lines = []
    for block in blocks:
        edges = block['edges']
        assert len(edges) <= 2
        while len(edges) < 2:
            edges = edges + [(EDGE_FALLTHROUGH, INVALID_BLOCK, 0)]
        edge_text = ', '.join('{ %d, %d, 0x%08Xu }' % (kind, target, u32(address))
                              for kind, target, address in edges)
        lines.append('{ %d, %d, %d, { %s }, %d, %d, %d }' % (
            block['start'], block['count'], len(block['edges']), edge_text,
            1 if block['reachable'] else 0,
            1 if block['loop_header'] else 0,
            block['rpo']))
    return '{\n            ' + ',\n            '.join(lines) + '\n        }'


def emit_vectors(cases, path):
    lines = []
    lines.append('// 由 tools/round156_oracle.py 生成，请勿手改。')
    lines.append('// 真值来源：独立 Python CFG 模型 + 另一套集合/bisect/递归参考实现，')
    lines.append('//           两种结构逐块逐边对拍；可执行用例另经第 147 轮解释器轨迹校验。')
    lines.append('// 重新生成：python tools/round156_oracle.py')
    lines.append('#pragma once')
    lines.append('')
    lines.append('namespace ASL::Test')
    lines.append('{')
    lines.append('    struct Rv32CfgEdgeDesc final')
    lines.append('    {')
    lines.append('        unsigned int Kind;')
    lines.append('        unsigned int TargetBlock;')
    lines.append('        unsigned int TargetAddress;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Rv32CfgBlockDesc final')
    lines.append('    {')
    lines.append('        unsigned int StartWord;')
    lines.append('        unsigned int WordCount;')
    lines.append('        unsigned int EdgeCount;')
    lines.append('        Rv32CfgEdgeDesc Edges[2];')
    lines.append('        int Reachable;')
    lines.append('        int LoopHeader;')
    lines.append('        unsigned int RpoRank;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Rv32CfgCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        int Profile;')
    lines.append('        int WordCount;')
    lines.append('        unsigned int Words[%d];' % MAX_STORED_WORDS)
    lines.append('        unsigned int BaseAddress;')
    lines.append('        int ExpectedError;')
    lines.append('        int BlockCount;')
    lines.append('        Rv32CfgBlockDesc Blocks[%d];' % MAX_STORED_BLOCKS)
    lines.append('        int ReachableCount;')
    lines.append('        int BackEdgeCount;')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Rv32CfgCase Rv32CfgCases[] = {')
    for case in cases:
        assert len(case['words']) <= MAX_STORED_WORDS, (case['name'], '字数超限')
        assert len(case['blocks']) <= MAX_STORED_BLOCKS, (case['name'], '块数超限')
        lines.append('        // %s' % case['name'])
        lines.append('        {')
        lines.append('            "%s", %d, %d,' % (case['name'], case['profile'], len(case['words'])))
        lines.append('            %s,' % format_words(case['words']))
        lines.append('            0x%08Xu, %d,' % (case['base'], case['error']))
        lines.append('            %d,' % len(case['blocks']))
        lines.append('            %s,' % format_blocks(case['blocks']))
        lines.append('            %d, %d' % (case['reachable'], case['back_edges']))
        lines.append('        },')
    lines.append('    };')
    lines.append('}  // namespace ASL::Test')
    lines.append('')
    with open(path, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write('\n'.join(lines))
    print('[round156] 写入 %s：%d 用例' % (path, len(cases)))


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------

def main():
    cases = build_handwritten()

    rng = random.Random(2156)
    for index in range(30):
        cases.append(random_case(rng, index))

    fuzz_rng = random.Random(9156)
    total_blocks = 0
    for index in range(500):
        case = random_case(fuzz_rng, 9000 + index)
        total_blocks += len(case['blocks'])
    print('[round156] 隐藏模糊 500 例通过：合计 %d 个基本块' % total_blocks)

    emit_vectors(cases, 'tests/Round156Vectors.h')


if __name__ == '__main__':
    main()
