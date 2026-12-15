#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 188 批独立 oracle：8 数码 / 一维装箱 / 排列字典序编号。

策略
----
1. 8 数码：Python 双向无关的 BFS 求最短步数（并天然判定不可达），
   C++ 只比对最短步数并逐移动验证终点；可解性另用逆序对奇偶独立判定；
2. 装箱：FFD/BFD 用独立模拟，下界公式独立计算，精确最优用"逐物品放旧箱或
   开新箱"的回溯（与 C++ 的子集 DP 完全不同）；
3. 排列编号：n ≤ 8 用 `itertools.permutations` 的枚举下标做真值，
   unrank 用 Python 阶乘进制贪心，另做 rank/unrank 往返。

生成 tests/Round188Vectors.h，运行方式：
    python tools/round188_oracle.py
"""

from __future__ import annotations

import itertools
import math
import random
from collections import deque

INVALID = 0xFFFFFFFF
MAX_ITEMS = 13
MAX_PERM = 20


# ---------------------------------------------------------------------------
# 8 数码
# ---------------------------------------------------------------------------

def sliding_parity(start, goal):
    order = {tile: index for index, tile in enumerate(goal)}
    mapped = [order[tile] for tile in start if tile != 0]
    inversions = sum(1 for i in range(len(mapped)) for j in range(i + 1, len(mapped))
                     if mapped[i] > mapped[j])
    return (inversions & 1) == 0


def sliding_bfs(start, goal):
    start = tuple(start)
    goal = tuple(goal)
    if start == goal:
        return 0
    distance = {start: 0}
    queue = deque([start])
    while queue:
        current = queue.popleft()
        step = distance[current]
        zero = current.index(0)
        x, y = zero % 3, zero // 3
        for dx, dy in ((0, -1), (1, 0), (0, 1), (-1, 0)):
            nx, ny = x + dx, y + dy
            if not (0 <= nx < 3 and 0 <= ny < 3):
                continue
            target = ny * 3 + nx
            following = list(current)
            following[zero], following[target] = following[target], following[zero]
            following = tuple(following)
            if following in distance:
                continue
            distance[following] = step + 1
            if following == goal:
                return step + 1
            queue.append(following)
    return None


def make_sliding_case(name, start, goal):
    parity = sliding_parity(start, goal)
    length = sliding_bfs(start, goal)
    assert (length is not None) == parity, ('可解性与 BFS 不一致', name)
    return {
        'name': name,
        'start': list(start),
        'goal': list(goal),
        'status': 0 if length is not None else 2,
        'length': length if length is not None else 0,
    }


def build_sliding_cases():
    cases = []
    goal = (1, 2, 3, 4, 5, 6, 7, 8, 0)
    cases.append(make_sliding_case('solved', goal, goal))
    cases.append(make_sliding_case('one-move', (1, 2, 3, 4, 5, 6, 7, 0, 8), goal))
    cases.append(make_sliding_case('two-move', (1, 2, 3, 4, 5, 6, 0, 7, 8), goal))

    rng = random.Random(8188)
    for index in range(10):
        tiles = list(goal)
        rng.shuffle(tiles)
        if not sliding_parity(tiles, goal):
            # 交换两个非空块改变奇偶。
            positions = [i for i, tile in enumerate(tiles) if tile != 0][:2]
            tiles[positions[0]], tiles[positions[1]] = tiles[positions[1]], tiles[positions[0]]
        cases.append(make_sliding_case('random-%02d' % index, tuple(tiles), goal))

    # 任意目标棋盘。
    other_goal = (8, 7, 6, 5, 4, 3, 2, 1, 0)
    tiles = list(other_goal)
    rng.shuffle(tiles)
    if not sliding_parity(tiles, other_goal):
        positions = [i for i, tile in enumerate(tiles) if tile != 0][:2]
        tiles[positions[0]], tiles[positions[1]] = tiles[positions[1]], tiles[positions[0]]
    cases.append(make_sliding_case('other-goal', tuple(tiles), other_goal))

    cases.append({
        'name': 'unsolvable', 'start': [1, 2, 3, 4, 5, 6, 8, 7, 0],
        'goal': list(goal), 'status': 2, 'length': 0,
    })
    cases.append({
        'name': 'invalid-duplicate', 'start': [0, 1, 2, 3, 4, 5, 6, 7, 7],
        'goal': list(goal), 'status': 1, 'length': 0,
    })
    cases.append({
        'name': 'invalid-range', 'start': [0, 1, 2, 3, 4, 5, 6, 7, 9],
        'goal': list(goal), 'status': 1, 'length': 0,
    })
    return cases


# ---------------------------------------------------------------------------
# 一维装箱
# ---------------------------------------------------------------------------

def ffd(items, capacity):
    positive = sorted((item for item in items if item > 0), reverse=True)
    bins = []
    for item in positive:
        for index, room in enumerate(bins):
            if room >= item:
                bins[index] -= item
                break
        else:
            bins.append(capacity - item)
    return len(bins)


def bfd(items, capacity):
    positive = sorted((item for item in items if item > 0), reverse=True)
    bins = []
    for item in positive:
        best = -1
        best_room = None
        for index, room in enumerate(bins):
            if room >= item and (best_room is None or room - item < best_room):
                best = index
                best_room = room - item
        if best < 0:
            bins.append(capacity - item)
        else:
            bins[best] -= item
    return len(bins)


def lower_bound(items, capacity):
    positive = [item for item in items if item > 0]
    if capacity == 0:
        return 0 if not positive else None
    total = sum(positive)
    large = sum(1 for item in positive if item * 2 > capacity)
    by_weight = (total + capacity - 1) // capacity
    return max(by_weight, large)


def optimal_bins(items, capacity):
    positive = sorted((item for item in items if item > 0), reverse=True)
    if any(item > capacity for item in positive):
        return None
    if not positive:
        return 0
    best = [len(positive)]
    bins = []

    def recurse(index):
        if len(bins) >= best[0]:
            return
        if index == len(positive):
            best[0] = len(bins)
            return
        item = positive[index]
        seen = set()
        for position, room in enumerate(bins):
            if room >= item and room not in seen:
                seen.add(room)
                bins[position] -= item
                recurse(index + 1)
                bins[position] += item
        if len(bins) + 1 < best[0]:
            bins.append(capacity - item)
            recurse(index + 1)
            bins.pop()

    recurse(0)
    return best[0]


def make_bin_case(name, items, capacity):
    expected_ffd = ffd(items, capacity)
    expected_bfd = bfd(items, capacity)
    expected_lb = lower_bound(items, capacity)
    expected_optimal = optimal_bins(items, capacity)
    if expected_optimal is not None:
        assert expected_lb is not None and expected_lb <= expected_optimal <= expected_ffd
        assert expected_lb <= expected_bfd
        assert expected_ffd == ffd(items, capacity)
    return {
        'name': name,
        'items': list(items),
        'capacity': capacity,
        'ffd': expected_ffd,
        'bfd': expected_bfd,
        'lb': expected_lb if expected_lb is not None else INVALID,
        'optimal': expected_optimal if expected_optimal is not None else INVALID,
    }


def build_bin_cases():
    cases = []
    cases.append(make_bin_case('empty', [], 10))
    cases.append(make_bin_case('zeros', [0, 0, 0], 10))
    cases.append(make_bin_case('exact-fit', [10, 10, 10], 10))
    cases.append(make_bin_case('classic', [4, 8, 1, 4, 2, 1], 10))
    cases.append(make_bin_case('ffd-bad', [6, 6, 6, 6, 4, 4, 4, 4], 10))
    cases.append(make_bin_case('mixed-zero', [0, 7, 3, 0, 6, 4], 10))
    cases.append(make_bin_case('all-half', [5, 5, 5, 5, 5], 10))

    rng = random.Random(9188)
    for index in range(20):
        count = rng.randint(1, 9)
        capacity = rng.randint(5, 20)
        items = [rng.randint(1, capacity) for _ in range(count)]
        cases.append(make_bin_case('random-%02d' % index, items, capacity))

    # 非法：单件超过容量；精确解规模超限。
    cases.append({
        'name': 'item-too-big', 'items': [4, 11, 2], 'capacity': 10,
        'ffd': INVALID, 'bfd': INVALID, 'lb': INVALID, 'optimal': INVALID,
    })
    thirteen = [1] * 13
    cases.append({
        'name': 'too-many-for-exact', 'items': thirteen, 'capacity': 5,
        'ffd': 3, 'bfd': 3, 'lb': 3, 'optimal': INVALID,
    })
    return cases


# ---------------------------------------------------------------------------
# 排列字典序编号
# ---------------------------------------------------------------------------

def rank_brute(permutation):
    n = len(permutation)
    for index, candidate in enumerate(itertools.permutations(range(n))):
        if candidate == tuple(permutation):
            return index
    raise AssertionError('排列不存在')


def unrank_greedy(rank, count):
    available = list(range(count))
    result = []
    for position in range(count):
        block = math.factorial(count - 1 - position)
        digit = rank // block
        rank %= block
        result.append(available.pop(digit))
    return result


def build_permutation_cases():
    rank_cases = []
    for count in range(1, 9):
        permutations = list(itertools.permutations(range(count)))
        picks = [0, len(permutations) // 2, len(permutations) - 1]
        for pick in picks:
            permutation = list(permutations[pick])
            assert rank_brute(permutation) == pick
            rank_cases.append({
                'name': 'rank-%d-%d' % (count, pick),
                'count': count,
                'perm': permutation,
                'rank': pick,
            })

    unrank_cases = []
    rng = random.Random(10188)
    for count in range(0, MAX_PERM + 1):
        total = math.factorial(count)
        choices = {0, total - 1, rng.randrange(total)}
        for rank in sorted(choices):
            expected = unrank_greedy(rank, count)
            assert rank_brute(expected) == rank if count <= 8 else True
            unrank_cases.append({
                'name': 'unrank-%d-%d' % (count, rank),
                'count': count,
                'rank': rank,
                'perm': expected,
            })
    return rank_cases, unrank_cases


def fuzz():
    rng = random.Random(1188)
    for _ in range(100):
        count = rng.randint(1, 8)
        permutation = list(range(count))
        rng.shuffle(permutation)
        rank = rank_brute(permutation)
        assert unrank_greedy(rank, count) == permutation

    for _ in range(200):
        count = rng.randint(1, 9)
        capacity = rng.randint(4, 20)
        items = [rng.randint(1, capacity) for _ in range(count)]
        optimal = optimal_bins(items, capacity)
        assert optimal is not None
        assert lower_bound(items, capacity) <= optimal <= ffd(items, capacity)
    print('[round188] 隐藏模糊：100 排列往返 + 200 装箱界通过')


# ---------------------------------------------------------------------------
# 向量输出
# ---------------------------------------------------------------------------

def emit_vectors(path):
    sliding_cases = build_sliding_cases()
    bin_cases = build_bin_cases()
    rank_cases, unrank_cases = build_permutation_cases()

    lines = []
    lines.append('// 由 tools/round188_oracle.py 生成，请勿手改。')
    lines.append('// 真值：8 数码用 BFS；装箱用独立模拟 + 回溯最优；排列用 permutations')
    lines.append('//       枚举下标与阶乘进制贪心。')
    lines.append('// 重新生成：python tools/round188_oracle.py')
    lines.append('#pragma once')
    lines.append('')
    lines.append('namespace ASL::Test')
    lines.append('{')
    lines.append('    struct Round188SlidingCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned char Start[9];')
    lines.append('        unsigned char Goal[9];')
    lines.append('        int Status;')
    lines.append('        unsigned int Length;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round188BinCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int Count;')
    lines.append('        unsigned int Items[%d];' % MAX_ITEMS)
    lines.append('        unsigned int Capacity;')
    lines.append('        unsigned int Ffd;')
    lines.append('        unsigned int Bfd;')
    lines.append('        unsigned int LowerBound;')
    lines.append('        unsigned int Optimal;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round188RankCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int Count;')
    lines.append('        unsigned int Permutation[%d];' % MAX_PERM)
    lines.append('        unsigned long long Rank;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round188UnrankCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int Count;')
    lines.append('        unsigned long long Rank;')
    lines.append('        unsigned int Permutation[%d];' % MAX_PERM)
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round188SlidingCase Round188SlidingCases[] = {')
    for case in sliding_cases:
        lines.append('        // %s' % case['name'])
        lines.append('        { "%s", { %s }, { %s }, %d, %du },' % (
            case['name'],
            ', '.join('%du' % tile for tile in case['start']),
            ', '.join('%du' % tile for tile in case['goal']),
            case['status'], case['length']))
    lines.append('    };')
    lines.append('')

    lines.append('    inline constexpr Round188BinCase Round188BinCases[] = {')
    for case in bin_cases:
        items = list(case['items']) + [0] * (MAX_ITEMS - len(case['items']))
        lines.append('        // %s' % case['name'])
        lines.append('        { "%s", %du, { %s }, %du, %du, %du, %du, %du },' % (
            case['name'], len(case['items']),
            ', '.join('%du' % item for item in items),
            case['capacity'], case['ffd'], case['bfd'], case['lb'], case['optimal']))
    lines.append('    };')
    lines.append('')

    lines.append('    inline constexpr Round188RankCase Round188RankCases[] = {')
    for case in rank_cases:
        perm = list(case['perm']) + [0] * (MAX_PERM - len(case['perm']))
        lines.append('        { "%s", %du, { %s }, %dull },' % (
            case['name'], case['count'],
            ', '.join('%du' % value for value in perm), case['rank']))
    lines.append('    };')
    lines.append('')

    lines.append('    inline constexpr Round188UnrankCase Round188UnrankCases[] = {')
    for case in unrank_cases:
        perm = list(case['perm']) + [0] * (MAX_PERM - len(case['perm']))
        lines.append('        { "%s", %du, %dull, { %s } },' % (
            case['name'], case['count'], case['rank'],
            ', '.join('%du' % value for value in perm)))
    lines.append('    };')
    lines.append('}  // namespace ASL::Test')
    lines.append('')

    with open(path, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write('\n'.join(lines))
    print('[round188] 写入 %s：%d 数码 + %d 装箱 + %d rank + %d unrank'
          % (path, len(sliding_cases), len(bin_cases), len(rank_cases), len(unrank_cases)))


def main():
    fuzz()
    emit_vectors('tests/Round188Vectors.h')


if __name__ == '__main__':
    main()
