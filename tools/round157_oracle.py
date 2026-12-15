#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 157 轮独立 oracle：Rv32Dominance（支配关系 + 自然循环）。

策略
----
1. **集合数据流模型**：Dom(入口)={入口}，其余块初始为全部可达块，反复取
   {b} ∪ ∩Dom(前驱) 直到不动点；
2. **直接支配者**由该集合推导：严格支配者中支配集合最大的那个，并断言
   其余严格支配者都被它支配（支配者之间全序）；
3. **暴力定义校验**：对每个 (a,b)，用"删去 a 后 b 是否仍从入口可达"独立
   判定 a 是否支配 b，与集合模型逐对比较；
4. **自然循环**：对每条 v 支配 u 的边 u->v，从 u 沿前驱反向收集成员、
   遇到 v 即停；按循环头合并。另用性质校验：头支配全部成员、成员仅用
   成员边可达头、头仅用成员边可达每个成员；
5. **第二套 idom 实现**：独立写一遍 Cooper–Harvey–Kennedy（不同 RPO 生成
   方式），与集合模型逐块对拍；
6. 隐藏模糊 500 个随机图，以上全部校验；手工向量覆盖直线、菱形、if/else、
   单环、嵌套环、多头回边、不可归约环、不可达块、自环、非零入口与容量错误。

生成 tests/Round157Vectors.h，运行方式：
    python tools/round157_oracle.py
"""

from __future__ import annotations

import random

INVALID = 0xFFFFFFFF
MAX_BLOCKS = 16
MAX_LOOPS = 16

# 与 C++ 侧 Rv32DominanceError 的数值一一对应。
ERR_NONE = 0
ERR_INVALID_ARGUMENT = 1
ERR_TOO_MANY_BLOCKS = 2
ERR_TOO_MANY_PREDECESSORS = 3

# 容量档位（块容量, 前驱容量）。
PROFILES = {
    0: (64, 128),
    1: (8, 16),
    2: (4, 8),
    3: (4, 4),
}


# ---------------------------------------------------------------------------
# 集合数据流模型
# ---------------------------------------------------------------------------

def reachable_set(n, succ, entry):
    seen = {entry}
    stack = [entry]
    while stack:
        block = stack.pop()
        for target in succ[block]:
            if target is not None and target not in seen:
                seen.add(target)
                stack.append(target)
    return seen


def predecessor_table(n, succ, reachable):
    preds = {block: [] for block in reachable}
    for block in sorted(reachable):
        for target in succ[block]:
            if target is not None and target in reachable:
                preds[target].append(block)
    return preds


def dominator_sets(n, succ, entry):
    reachable = reachable_set(n, succ, entry)
    preds = predecessor_table(n, succ, reachable)
    dom = {block: set(reachable) for block in reachable}
    dom[entry] = {entry}
    order = sorted(reachable)
    changed = True
    while changed:
        changed = False
        for block in order:
            if block == entry:
                continue
            intersection = None
            for predecessor in preds[block]:
                intersection = set(dom[predecessor]) if intersection is None \
                    else intersection & dom[predecessor]
            if intersection is None:
                intersection = set()
            updated = {block} | intersection
            if updated != dom[block]:
                dom[block] = updated
                changed = True
    return reachable, preds, dom


def immediate_dominators(dom, reachable, entry):
    idom = {}
    for block in sorted(reachable):
        if block == entry:
            continue
        candidates = dom[block] - {block}
        assert candidates, ('非入口块没有严格支配者', block)
        best = max(candidates, key=lambda a: len(dom[a]))
        for other in candidates:
            assert other in dom[best], ('支配者不满足全序', block, best, other)
        idom[block] = best
    return idom


# ---------------------------------------------------------------------------
# 暴力定义：删去 a 后 b 是否仍可达
# ---------------------------------------------------------------------------

def dominates_by_removal(n, succ, entry, dominator, block):
    if dominator == block:
        return True
    seen = {entry}
    stack = [] if dominator == entry else [entry]
    while stack:
        current = stack.pop()
        for target in succ[current]:
            if target is None or target == dominator or target in seen:
                continue
            seen.add(target)
            stack.append(target)
    return block not in seen


def verify_dominators(n, succ, entry, reachable, dom):
    for block in reachable:
        for candidate in reachable:
            expected = candidate in dom[block]
            actual = dominates_by_removal(n, succ, entry, candidate, block)
            assert expected == actual, (
                '集合模型与删除法不一致', entry, candidate, block, expected, actual)


# ---------------------------------------------------------------------------
# 第二套 idom：Cooper–Harvey–Kennedy
# ---------------------------------------------------------------------------

def chk_immediate_dominators(n, succ, entry):
    reachable = reachable_set(n, succ, entry)
    preds = predecessor_table(n, succ, reachable)

    post = []
    visit = [0] * n
    stack = [(entry, 0)]
    visit[entry] = 1
    while stack:
        block, cursor = stack[-1]
        edges = [t for t in succ[block] if t is not None]
        if cursor < len(edges):
            stack[-1] = (block, cursor + 1)
            target = edges[cursor]
            if visit[target] == 0:
                visit[target] = 1
                stack.append((target, 0))
        else:
            post.append(block)
            stack.pop()
    rpo = list(reversed(post))
    rank = {block: index for index, block in enumerate(rpo)}

    idom = {block: None for block in reachable}
    idom[entry] = entry

    def intersect(left, right):
        while left != right:
            while rank[left] > rank[right]:
                left = idom[left]
            while rank[right] > rank[left]:
                right = idom[right]
        return left

    changed = True
    while changed:
        changed = False
        for block in rpo[1:]:
            new_idom = None
            for predecessor in preds[block]:
                if idom[predecessor] is None:
                    continue
                new_idom = predecessor if new_idom is None \
                    else intersect(predecessor, new_idom)
            if new_idom is not None and idom[block] != new_idom:
                idom[block] = new_idom
                changed = True
    return {block: value for block, value in idom.items() if block != entry}


# ---------------------------------------------------------------------------
# 自然循环
# ---------------------------------------------------------------------------

def natural_loops(n, succ, entry, reachable, preds, dom):
    loops = []
    by_header = {}
    back_edges = 0
    for source in range(n):
        if source not in reachable:
            continue
        for target in succ[source]:
            if target is None or target not in reachable:
                continue
            if target not in dom[source]:
                continue
            back_edges += 1
            if target not in by_header:
                by_header[target] = len(loops)
                loops.append((target, {target}))
            members = loops[by_header[target]][1]
            seen = {target}
            stack = []
            if source != target:
                seen.add(source)
                stack.append(source)
            while stack:
                current = stack.pop()
                for predecessor in preds[current]:
                    if predecessor not in seen:
                        seen.add(predecessor)
                        stack.append(predecessor)
            members |= seen
    return back_edges, loops


def verify_loops(n, succ, entry, reachable, dom, loops):
    for header, members in loops:
        assert header in members
        for member in members:
            assert header in dom[member], ('循环头不支配成员', header, member)
        # 成员只经成员边可达头。
        seen = {header}
        stack = [header]
        while stack:
            current = stack.pop()
            for target in succ[current]:
                if target in members and target not in seen:
                    seen.add(target)
                    stack.append(target)
        assert seen == members, ('头不能在循环内到达全部成员', header, seen, members)
        # 每个成员只经成员边可达头。
        for member in members:
            seen = {member}
            stack = [member]
            while stack:
                current = stack.pop()
                for target in succ[current]:
                    if target in members and target not in seen:
                        seen.add(target)
                        stack.append(target)
            assert header in seen, ('成员不能经成员边回到头', header, member)


# ---------------------------------------------------------------------------
# 统一分析
# ---------------------------------------------------------------------------

def analyze(n, succ, entry):
    reachable, preds, dom = dominator_sets(n, succ, entry)
    idom = immediate_dominators(dom, reachable, entry)
    verify_dominators(n, succ, entry, reachable, dom)
    assert idom == chk_immediate_dominators(n, succ, entry), '两套 idom 实现不一致'
    back_edges, loops = natural_loops(n, succ, entry, reachable, preds, dom)
    verify_loops(n, succ, entry, reachable, dom, loops)

    depth = [0] * n
    children = [0] * n
    for block in sorted(reachable):
        depth[block] = len(dom[block]) - 1
        if block != entry:
            children[idom[block]] += 1

    loop_depth = [0] * n
    for _, members in loops:
        for member in members:
            loop_depth[member] += 1

    return {
        'reachable': len(reachable),
        'back_edges': back_edges,
        'idom': idom,
        'depth': depth,
        'children': children,
        'loops': loops,
        'loop_depth': loop_depth,
    }


# ---------------------------------------------------------------------------
# 用例构造
# ---------------------------------------------------------------------------

def make_case(name, n, succ, entry=0, profile=0, expected_error=ERR_NONE):
    for edges in succ:
        for target in edges:
            assert target is None or 0 <= target < n, (name, '边目标越界', target)
    if expected_error != ERR_NONE:
        return {
            'name': name, 'profile': profile, 'error': expected_error,
            'block_count': n if entry < n else n, 'entry': entry,
            'succ': [list(edges) for edges in succ],
            'reachable': 0, 'back_edges': 0, 'loops': [],
            'idom': {}, 'depth': [0] * n, 'children': [0] * n,
            'loop_depth': [0] * n,
        }
    result = analyze(n, succ, entry)
    return {
        'name': name, 'profile': profile, 'error': ERR_NONE,
        'block_count': n, 'entry': entry,
        'succ': [list(edges) for edges in succ],
        'reachable': result['reachable'],
        'back_edges': result['back_edges'],
        'loops': result['loops'],
        'idom': result['idom'],
        'depth': result['depth'],
        'children': result['children'],
        'loop_depth': result['loop_depth'],
    }


def build_handwritten():
    cases = []

    # 1) 单块、无边。
    cases.append(make_case('single', 1, [[]]))

    # 2) 两段直线。
    cases.append(make_case('chain-2', 2, [[1], []]))

    # 3) 八段直线（用于小容量档位）。
    cases.append(make_case('chain-8', 8, [[i + 1] for i in range(7)] + [[]], profile=1))

    # 4) 菱形：入口扇出到两块再汇合。
    cases.append(make_case('diamond', 4, [[1, 2], [3], [3], []]))

    # 4b) 同一张图在紧凑容量下仍应成功（profile 2：4 块 / 8 前驱项）。
    cases.append(make_case('diamond-small', 4, [[1, 2], [3], [3], []], profile=2))

    # 4c) 前驱容量恰好等于 4 项（profile 3：4 块 / 4 前驱项）。
    cases.append(make_case('diamond-tight', 4, [[1, 2], [3], [3], []], profile=3))

    # 5) if/else 后退程序块。
    cases.append(make_case('if-else-exit', 5, [[1, 2], [3], [3], [4], []]))

    # 6) 自环：单块、一条回边。
    cases.append(make_case('self-loop', 1, [[0]]))

    # 7) 单块循环体：0 -> 1 -> (1,2)，1 回跳自己。
    cases.append(make_case('loop-self-body', 3, [[1], [1, 2], []]))

    # 8) 经典循环 + 出口：循环体 {1,2,3}。
    cases.append(make_case('loop-body', 5,
                           [[1], [2], [3], [1, 4], []]))

    # 9) 嵌套循环：外层 {1,2,3}，内层 {2}。
    cases.append(make_case('nested-loops', 5,
                           [[1], [2], [2, 3], [1, 4], []]))

    # 10) 同一循环头两条回边：{1,2,3} 合并。
    cases.append(make_case('two-back-edges', 4,
                           [[1], [2, 3], [1], [1]]))

    # 11) 不可归约环：1<->2 互跳，两个方向都不构成回边。
    cases.append(make_case('irreducible', 4,
                           [[1, 2], [2], [1], []]))

    # 12) 不可达块：2、3 互成环但从入口到不了。
    cases.append(make_case('unreachable', 4,
                           [[1], [], [3], [2]]))

    # 13) 非零入口：块 0 不可达，入口是 1。
    cases.append(make_case('entry-not-zero', 4,
                           [[1], [2], [1, 3], []], entry=1))

    # 14) 无效目标边：仅一条自环 + 一条无效边。
    cases.append(make_case('invalid-edge', 1, [[0, None]]))

    # 15) 重复边：0 两次指向 1。
    cases.append(make_case('duplicate-edge', 2, [[1, 1], []]))

    # 16) 多层嵌套：0->1->2->3，3 回 2，2 回 1，4 出口。
    cases.append(make_case('double-nested', 5,
                           [[1], [2], [3], [2, 1], []]))

    # 17) 双回边指向不同头：内层 2->2，外层 3->1。
    cases.append(make_case('two-headers', 5,
                           [[1], [2], [2, 3], [1, 4], []]))

    # 错误路径 -------------------------------------------------------------
    # 18) 零块。
    cases.append(make_case('error-empty', 0, [], expected_error=ERR_INVALID_ARGUMENT))

    # 19) 入口越界。
    cases.append(make_case('error-entry-range', 3, [[1], [], []], entry=3,
                           expected_error=ERR_INVALID_ARGUMENT))

    # 20) 块数超过小容量（profile 1 只容 8 块）。
    cases.append(make_case('error-too-many-blocks', 9,
                           [[i + 1] for i in range(8)] + [[]], profile=1,
                           expected_error=ERR_TOO_MANY_BLOCKS))

    # 21) 前驱总数（5 项）超过 profile 3 的 4 项容量。
    #     图：0->{1,2}，1->{2,3}，2->{3}，可达边合计 5 条。
    cases.append(make_case('error-too-many-preds', 4,
                           [[1, 2], [2, 3], [3], []], profile=3,
                           expected_error=ERR_TOO_MANY_PREDECESSORS))
    return cases


# ---------------------------------------------------------------------------
# 随机图
# ---------------------------------------------------------------------------

def random_graph(rng, n):
    succ = []
    for _ in range(n):
        count = rng.choices([0, 1, 2], weights=[0.15, 0.35, 0.50])[0]
        edges = []
        for _ in range(count):
            if rng.random() < 0.08:
                edges.append(None)
            else:
                edges.append(rng.randrange(n))
        succ.append(edges)
    return succ


def random_case(rng, index, max_blocks=10):
    n = rng.randint(1, max_blocks)
    succ = random_graph(rng, n)
    entry = rng.randrange(n)
    return make_case('random-%03d' % index, n, succ, entry=entry)


# ---------------------------------------------------------------------------
# 向量生成
# ---------------------------------------------------------------------------

def format_array(values, size=MAX_BLOCKS):
    values = list(values) + [0] * (size - len(values))
    pieces = ['%du' % value for value in values[:size]]
    return '{ ' + ', '.join(pieces) + ' }'


def format_blocks(succ):
    lines = []
    for index, edges in enumerate(succ):
        edge_text = []
        for e in range(2):
            if e < len(edges):
                target = edges[e]
                kind = 0 if e == 0 else 1
                address = 0 if target is None else 0x1000 + target * 4
                edge_text.append('{ %d, %d, 0x%08Xu }' % (
                    kind, INVALID if target is None else target, address))
            else:
                edge_text.append('{ 0, %d, 0x00000000u }' % INVALID)
        lines.append('{ %d, 1, %d, { %s } }' % (
            index, min(len(edges), 2), ', '.join(edge_text)))
    while len(lines) < MAX_BLOCKS:
        lines.append('{ 0, 1, 0, { { 0, %d, 0x00000000u }, { 0, %d, 0x00000000u } } }'
                     % (INVALID, INVALID))
    return '{\n            ' + ',\n            '.join(lines) + '\n        }'


def emit_vectors(cases, path):
    lines = []
    lines.append('// 由 tools/round157_oracle.py 生成，请勿手改。')
    lines.append('// 真值来源：集合数据流模型 + 删除法暴力定义逐对校验 + 第二套 CHK 实现')
    lines.append('//           互查 idom；自然循环用反向收集并做成员可达性质校验。')
    lines.append('// 重新生成：python tools/round157_oracle.py')
    lines.append('#pragma once')
    lines.append('')
    lines.append('namespace ASL::Test')
    lines.append('{')
    lines.append('    struct Rv32DomEdgeDesc final')
    lines.append('    {')
    lines.append('        unsigned int Kind;')
    lines.append('        unsigned int TargetBlock;')
    lines.append('        unsigned int TargetAddress;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Rv32DomBlockDesc final')
    lines.append('    {')
    lines.append('        unsigned int StartWord;')
    lines.append('        unsigned int WordCount;')
    lines.append('        unsigned int EdgeCount;')
    lines.append('        Rv32DomEdgeDesc Edges[2];')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Rv32DomCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        int Profile;')
    lines.append('        int ExpectedError;')
    lines.append('        unsigned int BlockCount;')
    lines.append('        unsigned int EntryBlock;')
    lines.append('        Rv32DomBlockDesc Blocks[%d];' % MAX_BLOCKS)
    lines.append('        unsigned int ReachableCount;')
    lines.append('        unsigned int BackEdgeCount;')
    lines.append('        unsigned int LoopCount;')
    lines.append('        unsigned int ImmediateDominators[%d];' % MAX_BLOCKS)
    lines.append('        unsigned int DominatorDepth[%d];' % MAX_BLOCKS)
    lines.append('        unsigned int TreeChildCount[%d];' % MAX_BLOCKS)
    lines.append('        unsigned int LoopHeaders[%d];' % MAX_LOOPS)
    lines.append('        unsigned int LoopSizes[%d];' % MAX_LOOPS)
    lines.append('        unsigned int LoopDepths[%d];' % MAX_BLOCKS)
    lines.append('        unsigned int LoopMasks[%d];' % MAX_LOOPS)
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Rv32DomCase Rv32DomCases[] = {')
    for case in cases:
        assert case['block_count'] <= MAX_BLOCKS, (case['name'], '块数超限')
        assert len(case['loops']) <= MAX_LOOPS, (case['name'], '循环数超限')
        idoms = [INVALID] * MAX_BLOCKS
        if case['error'] == ERR_NONE:
            for block, value in case['idom'].items():
                idoms[block] = value
        headers = [header for header, _ in case['loops']]
        sizes = [len(members) for _, members in case['loops']]
        masks = [sum(1 << member for member in members)
                 for _, members in case['loops']]
        lines.append('        // %s' % case['name'])
        lines.append('        {')
        lines.append('            "%s", %d, %d, %du, %du,' % (
            case['name'], case['profile'], case['error'],
            case['block_count'], case['entry']))
        lines.append('            %s,' % format_blocks(case['succ']))
        lines.append('            %du, %du, %du,' % (
            case['reachable'], case['back_edges'], len(case['loops'])))
        lines.append('            %s,' % format_array(idoms))
        lines.append('            %s,' % format_array(case['depth']))
        lines.append('            %s,' % format_array(case['children']))
        lines.append('            %s,' % format_array(headers, MAX_LOOPS))
        lines.append('            %s,' % format_array(sizes, MAX_LOOPS))
        lines.append('            %s,' % format_array(case['loop_depth']))
        lines.append('            %s' % format_array(masks, MAX_LOOPS))
        lines.append('        },')
    lines.append('    };')
    lines.append('}  // namespace ASL::Test')
    lines.append('')
    with open(path, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write('\n'.join(lines))
    print('[round157] 写入 %s：%d 用例' % (path, len(cases)))


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------

def main():
    cases = build_handwritten()

    rng = random.Random(3157)
    for index in range(30):
        cases.append(random_case(rng, index))

    fuzz_rng = random.Random(9157)
    total_blocks = 0
    total_loops = 0
    total_back = 0
    for index in range(500):
        case = random_case(fuzz_rng, 9000 + index, max_blocks=12)
        total_blocks += case['block_count']
        total_loops += len(case['loops'])
        total_back += case['back_edges']
    print('[round157] 隐藏模糊 500 例通过：%d 块，%d 个自然循环，%d 条回边'
          % (total_blocks, total_loops, total_back))

    emit_vectors(cases, 'tests/Round157Vectors.h')


if __name__ == '__main__':
    main()
