#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 189 批独立 oracle：硬币数论 / 无偏博弈 / RDP 折线简化。

策略
----
1. 硬币问题：扩展 gcd 与线性方程用 Python 独立实现；可表示性与最大不可
   表示值用独立背包 DP；两币 Frobenius 用公式并验证 gcd=1。
2. 无偏博弈：Nim 用异或（C++ 的必胜着法由测试在落子后复核异或归零）；
   减法游戏的胜负与 Grundy 用**递归 + memo + mex**，与 C++ 的迭代 DP 不同。
3. RDP：Python 递归实现求保留标记，并对每个被丢弃点验证它到"保留点折线"
   的距离不超过容差，首尾点必须保留。

生成 tests/Round189Vectors.h，运行方式：
    python tools/round189_oracle.py
"""

from __future__ import annotations

import math
import random

INVALID_U32 = 0xFFFFFFFF
INVALID_U64 = 0xFFFFFFFFFFFFFFFF
MAX_COINS = 8
MAX_HEAPS = 8
MAX_MOVES = 6
MAX_POINTS = 32


# ---------------------------------------------------------------------------
# 硬币问题
# ---------------------------------------------------------------------------

def egcd(a, b):
    if a == 0 and b == 0:
        return 0, 0, 0
    old_r, r = abs(a), abs(b)
    old_s, s = 1, 0
    old_t, t = 0, 1
    while r:
        quotient = old_r // r
        old_r, r = r, old_r - quotient * r
        old_s, s = s, old_s - quotient * s
        old_t, t = t, old_t - quotient * t
    return old_r, old_s * (1 if a >= 0 else -1), old_t * (1 if b >= 0 else -1)


def representable(coins, amount):
    reachable = [False] * (amount + 1)
    reachable[0] = True
    for coin in coins:
        if coin == 0 or coin > amount:
            continue
        for value in range(coin, amount + 1):
            if reachable[value - coin]:
                reachable[value] = True
    return reachable[amount]


def largest_non_representable(coins, limit):
    positive = [coin for coin in coins if coin > 0]
    if not positive:
        return INVALID_U32
    divisor = 0
    for coin in positive:
        divisor = math.gcd(divisor, coin) if divisor else coin
    if divisor != 1:
        return INVALID_U32
    reachable = [False] * (limit + 1)
    reachable[0] = True
    for coin in positive:
        if coin > limit:
            continue
        for value in range(coin, limit + 1):
            if reachable[value - coin]:
                reachable[value] = True
    for value in range(limit, -1, -1):
        if not reachable[value]:
            return value
    return INVALID_U32


# ---------------------------------------------------------------------------
# 无偏博弈
# ---------------------------------------------------------------------------

def nim_xor(heaps):
    value = 0
    for heap in heaps:
        value ^= heap
    return value


def subtraction_winning(moves, stones):
    memo = {}

    def win(value):
        if value == 0:
            return False
        if value in memo:
            return memo[value]
        result = any(move <= value and not win(value - move) for move in moves)
        memo[value] = result
        return result

    return win(stones)


def subtraction_grundy(moves, stones):
    memo = {}

    def grundy(value):
        if value == 0:
            return 0
        if value in memo:
            return memo[value]
        reachable = {grundy(value - move) for move in moves if move <= value}
        mex = 0
        while mex in reachable:
            mex += 1
        memo[value] = mex
        return mex

    return grundy(stones)


# ---------------------------------------------------------------------------
# RDP
# ---------------------------------------------------------------------------

def squared_distance_to_segment(point, start, end):
    dx = end[0] - start[0]
    dy = end[1] - start[1]
    length_squared = dx * dx + dy * dy
    parameter = 0.0
    if length_squared > 0.0:
        parameter = ((point[0] - start[0]) * dx + (point[1] - start[1]) * dy) / length_squared
        parameter = max(0.0, min(1.0, parameter))
    nearest_x = start[0] + parameter * dx
    nearest_y = start[1] + parameter * dy
    offset_x = point[0] - nearest_x
    offset_y = point[1] - nearest_y
    return offset_x * offset_x + offset_y * offset_y


def rdp_keep(points, tolerance):
    count = len(points)
    keep = [False] * count
    if count == 0:
        return keep
    keep[0] = True
    keep[-1] = True
    limit = tolerance * tolerance

    def recurse(start, end):
        if end <= start + 1:
            return
        worst = -1.0
        worst_index = start
        for index in range(start + 1, end):
            distance = squared_distance_to_segment(points[index], points[start], points[end])
            if distance > worst:
                worst = distance
                worst_index = index
        if worst > limit:
            keep[worst_index] = True
            recurse(start, worst_index)
            recurse(worst_index, end)

    recurse(0, count - 1)
    return keep


def verify_rdp(points, tolerance, keep):
    indices = [i for i, value in enumerate(keep) if value]
    assert indices and indices[0] == 0 and indices[-1] == len(points) - 1
    limit = (tolerance * tolerance) if tolerance > 0 else 0.0
    for index, value in enumerate(keep):
        if value:
            continue
        for left, right in zip(indices, indices[1:]):
            if left < index < right:
                distance = squared_distance_to_segment(points[index], points[left], points[right])
                assert distance <= limit + 1e-9, ('RDP 误差超限', index, distance, limit)
                break


def make_polyline_case(name, points, tolerance):
    keep = rdp_keep(points, tolerance)
    verify_rdp(points, tolerance, keep)
    mask = 0
    for index, value in enumerate(keep):
        if value:
            mask |= 1 << index
    return {
        'name': name,
        'points': list(points),
        'tolerance': tolerance,
        'kept': sum(keep),
        'mask': mask,
    }


# ---------------------------------------------------------------------------
# 用例集合
# ---------------------------------------------------------------------------

def build_gcd_cases():
    cases = []
    pairs = [(12, 18), (0, 5), (5, 0), (0, 0), (7, 13), (1000003, 999983),
             (-12, 18), (12, -18), (-12, -18)]
    for a, b in pairs:
        g, x, y = egcd(a, b)
        assert a * x + b * y == g
        cases.append({'a': a, 'b': b, 'g': g, 'x': x, 'y': y})
    return cases


def build_linear_cases():
    raw = [(6, 9, 21, True), (6, 9, 22, False), (0, 0, 0, True), (0, 0, 1, False),
           (0, 5, 15, True), (0, 5, 7, False), (-6, 9, 3, True), (7, 11, 1, True)]
    cases = []
    for a, b, c, solvable in raw:
        g, base_x, base_y = egcd(a, b)
        if g == 0:
            actual = (c == 0)
        else:
            actual = (c % g == 0)
        assert actual == solvable
        cases.append({'a': a, 'b': b, 'c': c, 'solvable': 1 if solvable else 0})
    return cases


def build_coin_cases():
    cases = []
    raw = [
        ('two-coprime', [4, 7], 60, 23, 17),
        ('with-one', [1, 5, 10], 40, 39, INVALID_U32),
        ('gcd-two', [4, 6], 30, 27, INVALID_U32),
        ('single', [5], 20, 20, 19),
        ('zeros', [0, 3, 5], 30, 14, 7),
        ('classic-3-5', [3, 5], 40, 39, 7),
    ]
    for name, coins, limit, amount, largest in raw:
        expected_representable = representable(coins, amount)
        expected_largest = largest_non_representable(coins, limit)
        if name == 'two-coprime':
            assert expected_largest == 4 * 7 - 4 - 7
        if name == 'classic-3-5':
            assert expected_largest == 3 * 5 - 3 - 5
        cases.append({
            'name': name, 'coins': list(coins), 'limit': limit, 'amount': amount,
            'representable': 1 if expected_representable else 0,
            'largest': expected_largest,
        })

    rng = random.Random(5189)
    for index in range(30):
        count = rng.randint(1, 4)
        coins = [rng.randint(0, 12) for _ in range(count)]
        limit = rng.randint(10, 80)
        amount = rng.randint(0, limit)
        cases.append({
            'name': 'random-%02d' % index,
            'coins': coins,
            'limit': limit,
            'amount': amount,
            'representable': 1 if representable(coins, amount) else 0,
            'largest': largest_non_representable(coins, limit),
        })
    return cases


def build_frobenius_cases():
    cases = []
    for a, b in [(3, 5), (4, 7), (2, 3), (1, 7), (6, 9), (0, 5), (5, 0), (10, 10)]:
        if a == 0 or b == 0 or math.gcd(a, b) != 1:
            expected = INVALID_U64
        else:
            expected = a * b - a - b
        cases.append({'a': a, 'b': b, 'expected': expected})
    return cases


def build_nim_cases():
    cases = []
    raw = [
        ('nim-zero', [0]),
        ('classic', [1, 2, 3]),
        ('winning', [3, 4, 5]),
        ('single', [7]),
        ('two-equal', [5, 5]),
        ('empty', []),
    ]
    for name, heaps in raw:
        cases.append({'name': name, 'heaps': list(heaps),
                      'xor': nim_xor(heaps), 'winning': 1 if nim_xor(heaps) else 0})
    rng = random.Random(6189)
    for index in range(20):
        heaps = [rng.randint(0, 20) for _ in range(rng.randint(0, 6))]
        cases.append({'name': 'random-%02d' % index, 'heaps': heaps,
                      'xor': nim_xor(heaps), 'winning': 1 if nim_xor(heaps) else 0})
    return cases


def build_subtraction_cases():
    cases = []
    raw = [
        ('nim-one', [1], 10),
        ('three-five', [3, 5], 20),
        ('even-set', [2, 4], 15),
        ('mixed', [1, 3, 4], 30),
        ('large-move', [7], 30),
    ]
    for name, moves, stones in raw:
        for value in range(0, stones + 1):
            cases.append({
                'name': name, 'moves': list(moves), 'stones': value,
                'winning': 1 if subtraction_winning(moves, value) else 0,
                'grundy': subtraction_grundy(moves, value),
            })
    return cases


def build_polyline_cases():
    cases = []
    cases.append(make_polyline_case('two-points',
                                    [(0.0, 0.0), (10.0, 0.0)], 1.0))
    cases.append(make_polyline_case('collinear',
                                    [(0.0, 0.0), (1.0, 0.0), (2.0, 0.0), (3.0, 0.0)], 0.0))
    cases.append(make_polyline_case('spike',
                                    [(0.0, 0.0), (1.0, 1.0), (2.0, 0.0)], 0.5))
    cases.append(make_polyline_case('zigzag',
                                    [(0.0, 0.0), (1.0, 2.0), (2.0, 0.0), (3.0, 2.0), (4.0, 0.0)], 1.0))
    cases.append(make_polyline_case('vertical',
                                    [(0.0, 0.0), (0.0, 1.0), (0.0, 2.0), (0.0, 3.0)], 0.4))
    cases.append(make_polyline_case('duplicate',
                                    [(1.0, 1.0), (1.0, 1.0), (5.0, 5.0)], 0.5))

    rng = random.Random(7189)
    for index in range(20):
        count = rng.randint(2, 20)
        points = []
        x = 0.0
        y = 0.0
        for _ in range(count):
            x += rng.uniform(0.0, 2.0)
            y += rng.uniform(-3.0, 3.0)
            points.append((round(x, 4), round(y, 4)))
        tolerance = rng.choice([0.0, 0.25, 0.5, 1.0, 2.0])
        cases.append(make_polyline_case('random-%02d' % index, points, tolerance))
    return cases


def fuzz():
    rng = random.Random(8189)
    for _ in range(200):
        coins = [rng.randint(0, 15) for _ in range(rng.randint(1, 4))]
        limit = rng.randint(5, 60)
        largest = largest_non_representable(coins, limit)
        if largest != INVALID_U32:
            assert not representable(coins, largest)
            for value in range(largest + 1, limit + 1):
                assert representable(coins, value)

    for _ in range(200):
        moves = [rng.randint(1, 6) for _ in range(rng.randint(1, 3))]
        for stones in range(0, 30):
            winning = subtraction_winning(moves, stones)
            grundy = subtraction_grundy(moves, stones)
            assert winning == (grundy != 0)

    for _ in range(200):
        count = rng.randint(2, 15)
        points = [(float(i), rng.uniform(-2.0, 2.0)) for i in range(count)]
        tolerance = rng.choice([0.0, 0.3, 0.8, 1.5])
        keep = rdp_keep(points, tolerance)
        verify_rdp(points, tolerance, keep)
    print('[round189] 隐藏模糊：200 硬币 + 200 减法游戏 + 200 RDP 通过')


# ---------------------------------------------------------------------------
# 向量输出
# ---------------------------------------------------------------------------

def emit_vectors(path):
    gcd_cases = build_gcd_cases()
    linear_cases = build_linear_cases()
    coin_cases = build_coin_cases()
    frobenius_cases = build_frobenius_cases()
    nim_cases = build_nim_cases()
    subtraction_cases = build_subtraction_cases()
    polyline_cases = build_polyline_cases()

    lines = []
    lines.append('// 由 tools/round189_oracle.py 生成，请勿手改。')
    lines.append('// 真值：扩展 gcd/线性方程用 Python 独立实现；可表示性与不可表示上界')
    lines.append('//       用背包 DP；减法游戏用递归 mex；RDP 用递归实现并验证误差界。')
    lines.append('// 重新生成：python tools/round189_oracle.py')
    lines.append('#pragma once')
    lines.append('')
    lines.append('namespace ASL::Test')
    lines.append('{')
    lines.append('    struct Round189GcdCase final')
    lines.append('    {')
    lines.append('        long long A;')
    lines.append('        long long B;')
    lines.append('        long long G;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round189LinearCase final')
    lines.append('    {')
    lines.append('        long long A;')
    lines.append('        long long B;')
    lines.append('        long long C;')
    lines.append('        int Solvable;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round189CoinCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int Count;')
    lines.append('        unsigned int Coins[%d];' % MAX_COINS)
    lines.append('        unsigned int Limit;')
    lines.append('        unsigned int Amount;')
    lines.append('        int Representable;')
    lines.append('        unsigned int Largest;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round189FrobeniusCase final')
    lines.append('    {')
    lines.append('        unsigned int A;')
    lines.append('        unsigned int B;')
    lines.append('        unsigned long long Expected;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round189NimCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int Count;')
    lines.append('        unsigned int Heaps[%d];' % MAX_HEAPS)
    lines.append('        unsigned int Xor;')
    lines.append('        int Winning;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round189SubtractionCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int MoveCount;')
    lines.append('        unsigned int Moves[%d];' % MAX_MOVES)
    lines.append('        unsigned int Stones;')
    lines.append('        int Winning;')
    lines.append('        unsigned int Grundy;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round189Point final')
    lines.append('    {')
    lines.append('        double X;')
    lines.append('        double Y;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round189PolylineCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int Count;')
    lines.append('        Round189Point Points[%d];' % MAX_POINTS)
    lines.append('        double Tolerance;')
    lines.append('        unsigned int Kept;')
    lines.append('        unsigned int KeepMask;')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round189GcdCase Round189GcdCases[] = {')
    for case in gcd_cases:
        lines.append('        { %dll, %dll, %dll },' % (case['a'], case['b'], case['g']))
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round189LinearCase Round189LinearCases[] = {')
    for case in linear_cases:
        lines.append('        { %dll, %dll, %dll, %d },' % (
            case['a'], case['b'], case['c'], case['solvable']))
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round189CoinCase Round189CoinCases[] = {')
    for case in coin_cases:
        coins = list(case['coins']) + [0] * (MAX_COINS - len(case['coins']))
        lines.append('        { "%s", %du, { %s }, %du, %du, %d, %du },' % (
            case['name'], len(case['coins']),
            ', '.join('%du' % coin for coin in coins),
            case['limit'], case['amount'], case['representable'], case['largest']))
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round189FrobeniusCase Round189FrobeniusCases[] = {')
    for case in frobenius_cases:
        lines.append('        { %du, %du, %dull },'
                     % (case['a'], case['b'], case['expected'] & 0xFFFFFFFFFFFFFFFF))
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round189NimCase Round189NimCases[] = {')
    for case in nim_cases:
        heaps = list(case['heaps']) + [0] * (MAX_HEAPS - len(case['heaps']))
        lines.append('        { "%s", %du, { %s }, %du, %d },' % (
            case['name'], len(case['heaps']),
            ', '.join('%du' % heap for heap in heaps), case['xor'], case['winning']))
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round189SubtractionCase Round189SubtractionCases[] = {')
    for case in subtraction_cases:
        moves = list(case['moves']) + [0] * (MAX_MOVES - len(case['moves']))
        lines.append('        { "%s", %du, { %s }, %du, %d, %du },' % (
            case['name'], len(case['moves']),
            ', '.join('%du' % move for move in moves),
            case['stones'], case['winning'], case['grundy']))
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round189PolylineCase Round189PolylineCases[] = {')
    for case in polyline_cases:
        points = list(case['points']) + [(0.0, 0.0)] * (MAX_POINTS - len(case['points']))
        point_text = ', '.join('{ %.9g, %.9g }' % (x, y) for x, y in points)
        lines.append('        { "%s", %du, { %s }, %.9g, %du, 0x%08Xu },' % (
            case['name'], len(case['points']), point_text,
            case['tolerance'], case['kept'], case['mask']))
    lines.append('    };')
    lines.append('}  // namespace ASL::Test')
    lines.append('')

    with open(path, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write('\n'.join(lines))
    print('[round189] 写入 %s：%d gcd + %d linear + %d coin + %d frobenius + %d nim + %d sub + %d rdp'
          % (path, len(gcd_cases), len(linear_cases), len(coin_cases),
             len(frobenius_cases), len(nim_cases), len(subtraction_cases),
             len(polyline_cases)))


def main():
    fuzz()
    emit_vectors('tests/Round189Vectors.h')


if __name__ == '__main__':
    main()
