#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 190 批独立 oracle：水壶问题 / 约瑟夫环 / 鸡蛋掉落 / 矩阵链乘法。

策略
----
1. 水壶问题：Python BFS 求最少步数，并用"目标 ≤ max(A,B) 且为 gcd 的倍数"
   的数论判据独立交叉验证可达性。
2. 约瑟夫环：幸存者用 Python 递推；淘汰顺序用 list.pop 的朴素模拟（C++ 用
   Fenwick 定位第 k 个存活者）。
3. 鸡蛋掉落：最少试验次数用经典二维 DP 递推 `dp[e][f] = 1 + min_x max(...)`；
   可覆盖楼层用递推 `G(e,t) = G(e-1,t-1) + 1 + G(e,t-1)`，与 C++ 的
   `Σ C(t,i)` 闭式公式结构不同。
4. 矩阵链：自顶向下带 memo 的递归枚举，与 C++ 自底向上的区间 DP 结构不同。

生成 tests/Round190Vectors.h，运行方式：
    python tools/round190_oracle.py
"""

from __future__ import annotations

import math
import random
from collections import deque
from functools import lru_cache

INVALID_U32 = 0xFFFFFFFF
MAX_ORDER = 32
MAX_DIMS = 9


# ---------------------------------------------------------------------------
# 水壶问题
# ---------------------------------------------------------------------------

def jug_min_steps(capacity_a, capacity_b, target):
    """BFS 返回 (最少步数, 是否可达)。"""
    if target == 0:
        return 0, True
    if target > capacity_a and target > capacity_b:
        return INVALID_U32, False
    start = (0, 0)
    distance = {start: 0}
    queue = deque([start])
    while queue:
        a, b = queue.popleft()
        step = distance[(a, b)]
        pour_ab = min(a, capacity_b - b)
        pour_ba = min(b, capacity_a - a)
        neighbors = [
            (capacity_a, b),
            (a, capacity_b),
            (0, b),
            (a, 0),
            (a - pour_ab, b + pour_ab),
            (a + pour_ba, b - pour_ba),
        ]
        for na, nb in neighbors:
            if (na, nb) in distance:
                continue
            distance[(na, nb)] = step + 1
            if na == target or nb == target:
                return step + 1, True
            queue.append((na, nb))
    return INVALID_U32, False


def jug_gcd_reachable(capacity_a, capacity_b, target):
    if target == 0:
        return True
    if target > capacity_a and target > capacity_b:
        return False
    divisor = math.gcd(capacity_a, capacity_b)
    return divisor != 0 and target % divisor == 0


# ---------------------------------------------------------------------------
# 约瑟夫环
# ---------------------------------------------------------------------------

def josephus_zero(n, k):
    if n == 0 or k == 0:
        return 0
    survivor = 0
    for size in range(2, n + 1):
        survivor = (survivor + k % size) % size
    return survivor


def elimination_order(n, k):
    people = list(range(n))
    order = []
    index = 0
    while people:
        index = (index + k - 1) % len(people)
        order.append(people.pop(index))
    return order


# ---------------------------------------------------------------------------
# 鸡蛋掉落
# ---------------------------------------------------------------------------

def egg_min_trials(floors, eggs):
    if floors == 0:
        return 0
    if eggs == 0:
        return INVALID_U32
    if eggs == 1:
        return floors
    # dp[e][f]：用 e 个蛋、f 层楼的最少试验次数。
    previous = list(range(floors + 1))  # 1 个蛋
    for _ in range(2, eggs + 1):
        current = [0] * (floors + 1)
        for f in range(1, floors + 1):
            best = 1 << 60
            for x in range(1, f + 1):
                candidate = 1 + max(previous[x - 1], current[f - x])
                if candidate < best:
                    best = candidate
            current[f] = best
        previous = current
    return previous[floors]


def egg_max_floors(eggs, trials):
    if eggs == 0 or trials == 0:
        return 0
    previous = [0] * (eggs + 1)
    for _ in range(1, trials + 1):
        current = [0] * (eggs + 1)
        for e in range(1, eggs + 1):
            current[e] = previous[e - 1] + 1 + previous[e]
        previous = current
    return previous[eggs]


# ---------------------------------------------------------------------------
# 矩阵链
# ---------------------------------------------------------------------------

def matrix_chain_min(dims):
    n = len(dims) - 1
    if n <= 0:
        return 0

    @lru_cache(maxsize=None)
    def cost(i, j):
        if i == j:
            return 0
        best = None
        for k in range(i, j):
            value = cost(i, k) + cost(k + 1, j) + dims[i] * dims[k + 1] * dims[j + 1]
            if best is None or value < best:
                best = value
        return best

    return cost(0, n - 1)


# ---------------------------------------------------------------------------
# 用例构造
# ---------------------------------------------------------------------------

def build_jug_cases():
    raw = [
        ('classic', 3, 5, 4),
        ('big-first', 5, 3, 4),
        ('equal', 4, 4, 2),
        ('one-empty', 0, 5, 3),
        ('zero-target', 5, 3, 0),
        ('unreachable', 2, 4, 3),
        ('exact', 5, 3, 3),
        ('seven-four', 7, 4, 6),
        ('small', 2, 2, 1),
        ('full-a', 5, 3, 5),
        ('full-b', 3, 5, 5),
        ('target-gt-max', 3, 5, 7),
        ('no-capacity', 0, 0, 0),
        ('unit', 1, 1, 1),
        ('ten-seven', 10, 7, 9),
    ]
    cases = []
    for name, a, b, target in raw:
        steps, reachable = jug_min_steps(a, b, target)
        assert reachable == jug_gcd_reachable(a, b, target), name
        cases.append({'name': name, 'a': a, 'b': b, 'target': target,
                      'steps': steps, 'reachable': 1 if reachable else 0})
    return cases


def build_josephus_cases():
    raw = [
        (0, 3), (1, 1), (2, 2), (5, 2), (7, 3), (10, 4), (41, 3),
        (100, 7), (1000, 2), (12345, 11), (7, 1), (9, 5), (1, 5),
        (2, 1), (3, 2), (50, 13), (1000, 1000), (999, 7), (30, 3), (64, 4),
    ]
    cases = []
    for n, k in raw:
        cases.append({'n': n, 'k': k, 'survivor': josephus_zero(n, k) + 1 if n else 0})
    return cases


def build_elimination_cases():
    raw = [
        ('five-two', 5, 2), ('seven-three', 7, 3), ('ten-four', 10, 4),
        ('six-one', 6, 1), ('one-five', 1, 5), ('thirteen-five', 13, 5),
        ('twenty-seven', 20, 7), ('sixteen-two', 16, 2),
    ]
    cases = []
    for name, n, k in raw:
        order = elimination_order(n, k)
        assert len(order) == n and sorted(order) == list(range(n))
        cases.append({'name': name, 'n': n, 'k': k, 'order': order})
    return cases


def build_egg_min_cases():
    raw = [
        (1, 1), (1, 0), (0, 0), (0, 5), (100, 2), (100, 1), (36, 2),
        (10, 2), (14, 3), (50, 3), (255, 8), (1000, 2), (2000, 3),
        (7, 4), (500, 5), (10000, 1),
    ]
    cases = []
    for floors, eggs in raw:
        cases.append({'floors': floors, 'eggs': eggs,
                      'trials': egg_min_trials(floors, eggs)})
    return cases


def build_egg_max_cases():
    raw = [
        (1, 5), (2, 2), (2, 3), (3, 3), (2, 10), (1, 10), (0, 5), (5, 0),
        (4, 6), (10, 3), (3, 1), (2, 1), (6, 6), (5, 10), (8, 7), (20, 5),
    ]
    cases = []
    for eggs, trials in raw:
        cases.append({'eggs': eggs, 'trials': trials,
                      'floors': egg_max_floors(eggs, trials)})
    return cases


def build_matrix_cases():
    raw = [
        ('known', [10, 30, 5, 60]),
        ('four', [40, 20, 30, 10, 30]),
        ('unit-chain', [1, 2, 3, 4]),
        ('six', [5, 10, 3, 12, 5, 50, 6]),
        ('square', [2, 2, 2, 2]),
        ('single', [1]),
        ('pair', [10, 20]),
        ('extreme', [1000, 1, 1000, 1]),
        ('odd', [3, 5, 7, 11, 13]),
        ('even', [2, 4, 6, 8, 10, 12]),
        ('alternating', [1, 100, 1, 100, 1]),
        ('uniform', [10, 10, 10, 10, 10]),
        ('descending', [7, 6, 5, 4, 3, 2]),
        ('eights', [1, 1, 1, 1, 1, 1, 1, 1]),
    ]
    cases = []
    for name, dims in raw:
        cases.append({'name': name, 'dims': dims, 'cost': matrix_chain_min(dims)})
    return cases


# ---------------------------------------------------------------------------
# 隐藏模糊
# ---------------------------------------------------------------------------

def fuzz():
    rng = random.Random(6190)

    for _ in range(200):
        a = rng.randint(0, 12)
        b = rng.randint(0, 12)
        target = rng.randint(0, max(a, b) + 3)
        steps, reachable = jug_min_steps(a, b, target)
        assert reachable == jug_gcd_reachable(a, b, target), (a, b, target)
        assert (steps == INVALID_U32) != reachable, (a, b, target)

    for _ in range(200):
        n = rng.randint(0, 80)
        k = rng.randint(1, 20)
        survivor = josephus_zero(n, k)
        assert 0 <= survivor < n or n == 0

    for _ in range(200):
        n = rng.randint(1, 30)
        k = rng.randint(1, 15)
        order = elimination_order(n, k)
        assert sorted(order) == list(range(n))

    for _ in range(100):
        floors = rng.randint(0, 100)
        eggs = rng.randint(0, 5)
        trials = egg_min_trials(floors, eggs)
        if eggs == 0 and floors > 0:
            assert trials == INVALID_U32
        else:
            covered = egg_max_floors(eggs, trials) if eggs else 0
            assert covered >= floors
            if trials > 0:
                assert egg_max_floors(eggs, trials - 1) < floors

    for _ in range(100):
        eggs = rng.randint(0, 6)
        trials = rng.randint(0, 15)
        egg_max_floors(eggs, trials)

    for _ in range(200):
        n = rng.randint(0, 6)
        dims = [rng.randint(1, 20) for _ in range(n + 1)]
        matrix_chain_min(dims)

    print('[round190] 隐藏模糊：200 水壶 + 200 约瑟夫 + 200 淘汰顺序 '
          '+ 100 鸡蛋 + 200 矩阵链 通过')


# ---------------------------------------------------------------------------
# 向量输出
# ---------------------------------------------------------------------------

def emit_vectors(path):
    jug_cases = build_jug_cases()
    josephus_cases = build_josephus_cases()
    elimination_cases = build_elimination_cases()
    egg_min_cases = build_egg_min_cases()
    egg_max_cases = build_egg_max_cases()
    matrix_cases = build_matrix_cases()

    lines = []
    lines.append('// 由 tools/round190_oracle.py 生成，请勿手改。')
    lines.append('// 真值：水壶用 Python BFS；约瑟夫环用递推与 list 模拟；鸡蛋掉落用')
    lines.append('//       二维 DP 递推；矩阵链用自顶向下递归枚举。')
    lines.append('// 重新生成：python tools/round190_oracle.py')
    lines.append('#pragma once')
    lines.append('')
    lines.append('namespace ASL::Test')
    lines.append('{')
    lines.append('    struct Round190JugCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int CapacityA;')
    lines.append('        unsigned int CapacityB;')
    lines.append('        unsigned int Target;')
    lines.append('        unsigned int Steps;')
    lines.append('        int Reachable;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round190JosephusCase final')
    lines.append('    {')
    lines.append('        unsigned long long N;')
    lines.append('        unsigned long long K;')
    lines.append('        unsigned long long Survivor;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round190EliminationCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int N;')
    lines.append('        unsigned int K;')
    lines.append('        unsigned int Count;')
    lines.append('        unsigned int Order[%d];' % MAX_ORDER)
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round190EggMinCase final')
    lines.append('    {')
    lines.append('        unsigned int Floors;')
    lines.append('        unsigned int Eggs;')
    lines.append('        unsigned int Trials;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round190EggMaxCase final')
    lines.append('    {')
    lines.append('        unsigned int Eggs;')
    lines.append('        unsigned int Trials;')
    lines.append('        unsigned long long Floors;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round190MatrixCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int Count;')
    lines.append('        unsigned long long Dims[%d];' % MAX_DIMS)
    lines.append('        unsigned long long Cost;')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round190JugCase Round190JugCases[] = {')
    for case in jug_cases:
        lines.append('        { "%s", %du, %du, %du, %du, %d },' % (
            case['name'], case['a'], case['b'], case['target'],
            case['steps'], case['reachable']))
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round190JosephusCase Round190JosephusCases[] = {')
    for case in josephus_cases:
        lines.append('        { %dull, %dull, %dull },' % (
            case['n'], case['k'], case['survivor']))
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round190EliminationCase Round190EliminationCases[] = {')
    for case in elimination_cases:
        order = list(case['order']) + [0] * (MAX_ORDER - len(case['order']))
        lines.append('        { "%s", %du, %du, %du, { %s } },' % (
            case['name'], case['n'], case['k'], len(case['order']),
            ', '.join('%du' % value for value in order)))
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round190EggMinCase Round190EggMinCases[] = {')
    for case in egg_min_cases:
        lines.append('        { %du, %du, %du },' % (
            case['floors'], case['eggs'], case['trials']))
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round190EggMaxCase Round190EggMaxCases[] = {')
    for case in egg_max_cases:
        lines.append('        { %du, %du, %dull },' % (
            case['eggs'], case['trials'], case['floors']))
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round190MatrixCase Round190MatrixCases[] = {')
    for case in matrix_cases:
        dims = list(case['dims']) + [0] * (MAX_DIMS - len(case['dims']))
        lines.append('        { "%s", %du, { %s }, %dull },' % (
            case['name'], len(case['dims']),
            ', '.join('%dull' % value for value in dims), case['cost']))
    lines.append('    };')
    lines.append('}  // namespace ASL::Test')
    lines.append('')

    with open(path, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write('\n'.join(lines))
    print('[round190] 写入 %s：%d 水壶 + %d 约瑟夫 + %d 淘汰 + %d 蛋最少'
          ' + %d 蛋覆盖 + %d 矩阵链'
          % (path, len(jug_cases), len(josephus_cases), len(elimination_cases),
             len(egg_min_cases), len(egg_max_cases), len(matrix_cases)))


def main():
    fuzz()
    emit_vectors('tests/Round190Vectors.h')


if __name__ == '__main__':
    main()
