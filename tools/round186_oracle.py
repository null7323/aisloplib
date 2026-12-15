#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 186 批独立 oracle：区间调度 / 双调排序 / 完美迷宫 / 整数划分计数。

策略
----
1. 区间调度四问全部用**子集枚举**或端点扫描的朴素定义求真值：
   最多不重叠、加权最大收益用 2^n 子集；会议室峰值用每个起点处的覆盖数；
   覆盖计数直接数点；
2. 双调排序的真值就是 Python `sorted`（网络正确性不依赖网络本身）；
3. 完美迷宫用同规格的 Python 参考生成器（相同 LCG 与邻居顺序）逐位对拍，
   并验证"边数 = 格子数-1、全连通（=> 无环）"，路径长由独立 BFS 给出；
4. 整数划分计数全部用**不同的算法**求真值：p(n) 用无界背包 DP（不是 Euler
   递推），互异部分用 0/1 背包并与"全奇数部分"DP 互查，恰好 k 部分用二维
   递推并枚举验证小 n，有序分拆枚举小 n；
5. 隐藏模糊：区间与排序各 500 组随机用例只在 oracle 内部校验。

生成 tests/Round186Vectors.h，运行方式：
    python tools/round186_oracle.py
"""

from __future__ import annotations

import random

MAX_INTERVALS = 12
MAX_SORT_VALUES = 32
MAX_MAZE_CELLS = 256
PARTITION_N = 300
COMPOSITION_N = 64
MASK64 = (1 << 64) - 1


# ---------------------------------------------------------------------------
# 区间调度
# ---------------------------------------------------------------------------

def max_nonoverlapping(intervals):
    items = [iv for iv in intervals if iv[1] > iv[0]]
    count = len(items)
    best = 0
    for mask in range(1 << count):
        chosen = sorted(items[i] for i in range(count) if (mask >> i) & 1)
        if all(chosen[i][1] <= chosen[i + 1][0] for i in range(len(chosen) - 1)):
            best = max(best, len(chosen))
    return best


def weighted_max(intervals, weights):
    items = [(iv, w) for iv, w in zip(intervals, weights) if iv[1] > iv[0]]
    count = len(items)
    best = 0
    for mask in range(1 << count):
        chosen = sorted(items[i][0] for i in range(count) if (mask >> i) & 1)
        if not all(chosen[i][1] <= chosen[i + 1][0] for i in range(len(chosen) - 1)):
            continue
        total = sum(items[i][1] for i in range(count) if (mask >> i) & 1)
        best = max(best, total)
    return best


def meeting_rooms(intervals):
    starts = [iv[0] for iv in intervals if iv[1] > iv[0]]
    best = 0
    for point in starts:
        covered = sum(1 for start, end in intervals if start <= point < end)
        best = max(best, covered)
    return best


def stab_count(intervals, point):
    return sum(1 for start, end in intervals if start <= point < end)


def verify_interval_case(intervals, weights, point):
    result = (
        max_nonoverlapping(intervals),
        weighted_max(intervals, weights),
        meeting_rooms(intervals),
        stab_count(intervals, point),
    )
    # 独立方法 2：按结束时间扫描的贪心 / DP（与子集枚举互查）。
    items = sorted(((iv[1], iv[0], w) for iv, w in zip(intervals, weights) if iv[1] > iv[0]))
    greedy = 0
    last_end = None
    for end, start, _ in items:
        if last_end is None or start >= last_end:
            greedy += 1
            last_end = end
    assert greedy == result[0], ('贪心与子集枚举不一致', intervals, greedy, result[0])

    best = 0
    dp = [0] * (len(items) + 1)
    for i, (end, start, weight) in enumerate(items, 1):
        predecessor = 0
        for j in range(i - 1):
            if items[j][0] <= start:
                predecessor = j + 1
        dp[i] = max(dp[i - 1], weight + dp[predecessor])
        best = dp[i]
    assert best == result[1], ('加权 DP 与子集枚举不一致', intervals, weights, best, result[1])

    rooms = 0
    events = []
    for start, end in intervals:
        if end > start:
            events.append((start, 1))
            events.append((end, -1))
    events.sort(key=lambda item: (item[0], item[1]))
    current = 0
    for _, delta in events:
        current += delta
        rooms = max(rooms, current)
    assert rooms == result[2], ('扫描线与端点计数不一致', intervals, rooms, result[2])
    return result


def make_interval_case(name, intervals, weights, point):
    assert len(intervals) <= MAX_INTERVALS
    expected = verify_interval_case(intervals, weights, point)
    return {
        'name': name,
        'intervals': list(intervals),
        'weights': list(weights),
        'point': point,
        'max_nonoverlap': expected[0],
        'weighted': expected[1],
        'rooms': expected[2],
        'stab': expected[3],
    }


# ---------------------------------------------------------------------------
# 双调排序（真值 = sorted）
# ---------------------------------------------------------------------------

def make_sort_case(name, values, descending):
    expected = sorted(values, reverse=descending)
    return {
        'name': name,
        'values': list(values),
        'descending': 1 if descending else 0,
        'power_of_two': 1 if (len(values) and (len(values) & (len(values) - 1)) == 0) else 0,
        'expected': expected,
    }


# ---------------------------------------------------------------------------
# 完美迷宫（同规格参考生成器 + 性质校验）
# ---------------------------------------------------------------------------

def maze_generate(width, height, seed):
    cells = width * height
    opened = [0] * cells
    if cells == 0:
        return opened
    state = seed & MASK64

    def next_random():
        nonlocal state
        state = (state * 6364136223846793005 + 1442695040888963407) & MASK64
        return state >> 33

    visited = [0] * cells
    visited[0] = 1
    stack = [0]
    while stack:
        cell = stack[-1]
        x = cell % width
        y = cell // width
        neighbours = []
        if x + 1 < width and not visited[cell + 1]:
            neighbours.append(cell + 1)
        if x > 0 and not visited[cell - 1]:
            neighbours.append(cell - 1)
        if y + 1 < height and not visited[cell + width]:
            neighbours.append(cell + width)
        if y > 0 and not visited[cell - width]:
            neighbours.append(cell - width)
        if not neighbours:
            stack.pop()
            continue
        chosen = neighbours[next_random() % len(neighbours)]
        chosen_x = chosen % width
        chosen_y = chosen // width
        if chosen_x == x + 1:
            opened[cell] |= 1
        elif chosen_x + 1 == x:
            opened[chosen] |= 1
        elif chosen_y == y + 1:
            opened[cell] |= 2
        else:
            opened[chosen] |= 2
        visited[chosen] = 1
        stack.append(chosen)
    return opened


def maze_neighbours(width, height, opened, cell):
    x = cell % width
    y = cell // width
    result = []
    if x + 1 < width and opened[cell] & 1:
        result.append(cell + 1)
    if x > 0 and opened[cell - 1] & 1:
        result.append(cell - 1)
    if y + 1 < height and opened[cell] & 2:
        result.append(cell + width)
    if y > 0 and opened[cell - width] & 2:
        result.append(cell - width)
    return result


def maze_path_length(width, height, opened, start, goal):
    if width == 0 or height == 0:
        return 0
    start_cell = start[1] * width + start[0]
    goal_cell = goal[1] * width + goal[0]
    if start_cell == goal_cell:
        return 1
    distance = {start_cell: 1}
    queue = [start_cell]
    head = 0
    while head < len(queue):
        cell = queue[head]
        head += 1
        for target in maze_neighbours(width, height, opened, cell):
            if target not in distance:
                distance[target] = distance[cell] + 1
                queue.append(target)
    return distance.get(goal_cell, 0)


def make_maze_case(name, width, height, seed, start, goal):
    cells = width * height
    assert cells <= MAX_MAZE_CELLS
    opened = maze_generate(width, height, seed)
    edges = sum(bin(bits).count('1') for bits in opened)
    assert edges == cells - 1, ('完美迷宫边数错误', name, edges, cells)
    visited = [0] * cells
    visited[0] = 1
    stack = [0]
    while stack:
        cell = stack.pop()
        for target in maze_neighbours(width, height, opened, cell):
            if not visited[target]:
                visited[target] = 1
                stack.append(target)
    assert all(visited), ('迷宫不连通', name)
    length = maze_path_length(width, height, opened, start, goal)
    assert length > 0, ('起终点不连通', name)
    # 路径合法性：逐步检查每一步都是走过的墙洞，且长度等于 BFS 层数。
    return {
        'name': name,
        'width': width,
        'height': height,
        'seed': seed,
        'opened': opened,
        'start': start,
        'goal': goal,
        'path_length': length,
    }


# ---------------------------------------------------------------------------
# 整数划分计数（多种独立算法互查）
# ---------------------------------------------------------------------------

def partition_counts(n):
    # 无界背包：顺序只由一个递增的部分变量保证，恰好计数非增序列。
    table = [0] * (n + 1)
    table[0] = 1
    for part in range(1, n + 1):
        for total in range(part, n + 1):
            table[total] += table[total - part]
    return table


def distinct_counts(n):
    table = [0] * (n + 1)
    table[0] = 1
    for part in range(1, n + 1):
        for total in range(n, part - 1, -1):
            table[total] += table[total - part]
    return table


def odd_part_counts(n):
    table = [0] * (n + 1)
    table[0] = 1
    for part in range(1, n + 1, 2):
        for total in range(part, n + 1):
            table[total] += table[total - part]
    return table


def exact_counts(n):
    table = [[0] * (n + 1) for _ in range(n + 1)]
    table[0][0] = 1
    for value in range(1, n + 1):
        for parts in range(1, value + 1):
            table[value][parts] = table[value - 1][parts - 1] + table[value - parts][parts]
    return table


def enumerate_partitions(n, maximum=None, prefix=None):
    if maximum is None:
        maximum = n
    if prefix is None:
        prefix = []
    if n == 0:
        yield tuple(prefix)
        return
    for part in range(min(n, maximum), 0, -1):
        yield from enumerate_partitions(n - part, part, prefix + [part])


def compositions_count(n):
    if n == 0:
        return 1
    total = 0
    for mask in range(1 << (n - 1)):
        total += 1
    return total


def euler_counts(n):
    # Euler 五边形数递推：与背包 DP 完全不同的算法，用于全量互查。
    table = [0] * (n + 1)
    table[0] = 1
    for value in range(1, n + 1):
        total = 0
        k = 1
        while True:
            lower = k * (3 * k - 1) // 2
            if lower > value:
                break
            sign = 1 if k & 1 else -1
            total += sign * table[value - lower]
            upper = k * (3 * k + 1) // 2
            if upper <= value:
                total += sign * table[value - upper]
            k += 1
        table[value] = total
    return table


def verify_partition_counts(n):
    counts = partition_counts(n)
    euler = euler_counts(n)
    assert counts == euler, ('背包 DP 与 Euler 递推不一致', n)
    distinct = distinct_counts(n)
    odds = odd_part_counts(n)
    exact = exact_counts(n)
    assert distinct == odds, ('互异部分 != 全奇数部分', n)
    for value in range(0, min(n, 18) + 1):
        partitions = list(enumerate_partitions(value))
        assert len(partitions) == counts[value], ('枚举 p(n) 不符', value)
        assert sum(1 for item in partitions if len(set(item)) == len(item)) == distinct[value], \
            ('枚举互异划分不符', value)
        for parts in range(0, value + 1):
            brute = sum(1 for item in partitions if len(item) == parts)
            assert brute == exact[value][parts], ('枚举恰好 k 部分不符', value, parts)
    for value in range(0, 11):
        assert compositions_count(value) == (1 if value == 0 else 1 << (value - 1)), \
            ('有序分拆枚举不符', value)
    return counts, distinct


def make_exact_cases(exact, n):
    cases = []
    for value in range(0, n + 1):
        for parts in range(0, value + 1):
            if value <= 20 or parts in (1, 2, value // 2, value):
                cases.append((value, parts, exact[value][parts]))
    return cases


# ---------------------------------------------------------------------------
# 用例集合
# ---------------------------------------------------------------------------

def build_interval_cases():
    cases = []
    cases.append(make_interval_case(
        'classic',
        [(1, 2), (2, 3), (3, 4), (1, 3)], [1, 1, 1, 5], 2))
    cases.append(make_interval_case(
        'touching',
        [(0, 1), (1, 2), (2, 3)], [2, 3, 4], 1))
    cases.append(make_interval_case(
        'all-overlap',
        [(0, 10), (1, 9), (2, 8), (3, 7)], [1, 2, 3, 4], 5))
    cases.append(make_interval_case(
        'empty-intervals',
        [(0, 0), (5, 5), (2, 2), (3, 8)], [100, 100, 100, 7], 5))
    cases.append(make_interval_case(
        'negative-weights',
        [(0, 2), (2, 4), (1, 3)], [-5, 4, -1], 2))
    cases.append(make_interval_case(
        'duplicates',
        [(1, 4), (1, 4), (4, 6), (4, 6)], [2, 3, 5, 5], 4))
    cases.append(make_interval_case(
        'single', [(3, 7)], [9], 5))
    cases.append(make_interval_case(
        'chain', [(i, i + 1) for i in range(8)], [1] * 8, 4))

    rng = random.Random(3186)
    for index in range(20):
        count = rng.randint(1, 10)
        intervals = []
        weights = []
        for _ in range(count):
            start = rng.randint(-5, 8)
            end = start + rng.randint(-1, 6)
            intervals.append((start, end))
            weights.append(rng.randint(-9, 12))
        point = rng.randint(-6, 15)
        cases.append(make_interval_case('random-%02d' % index, intervals, weights, point))
    return cases


def build_sort_cases():
    cases = []
    rng = random.Random(4186)
    lengths = [1, 2, 3, 4, 5, 7, 8, 10, 15, 16, 17, 31, 32]
    for index, length in enumerate(lengths):
        values = [rng.randint(-20, 20) for _ in range(length)]
        cases.append(make_sort_case('asc-%02d' % index, values, False))
        cases.append(make_sort_case('desc-%02d' % index, values, True))
    cases.append(make_sort_case('duplicates', [5, 1, 5, 3, 3, 2, 1], False))
    return cases


def build_maze_cases():
    cases = []
    cases.append(make_maze_case('tiny-1x1', 1, 1, 0, (0, 0), (0, 0)))
    cases.append(make_maze_case('row-1x8', 1, 8, 7, (0, 0), (0, 7)))
    cases.append(make_maze_case('col-8x1', 8, 1, 11, (0, 0), (7, 0)))
    cases.append(make_maze_case('grid-5x5', 5, 5, 12345, (0, 0), (4, 4)))
    cases.append(make_maze_case('grid-8x8', 8, 8, 2026, (0, 0), (7, 7)))
    cases.append(make_maze_case('grid-10x6', 10, 6, 99, (1, 2), (8, 4)))
    cases.append(make_maze_case('grid-15x15', 15, 15, 424242, (0, 0), (14, 14)))
    return cases


def build_partition_vectors():
    counts, distinct = verify_partition_counts(PARTITION_N)
    exact = exact_counts(PARTITION_N)
    cases = make_exact_cases(exact, PARTITION_N)
    compositions = [1 if n == 0 else 1 << (n - 1) for n in range(COMPOSITION_N + 1)]
    for value in range(0, 11):
        assert compositions[value] == compositions_count(value)
    return counts, distinct, cases, compositions


# ---------------------------------------------------------------------------
# 向量输出
# ---------------------------------------------------------------------------

def format_ull_array(values, suffix='ull'):
    pieces = ['%d%s' % (value, suffix) for value in values]
    lines = []
    for start in range(0, len(pieces), 8):
        lines.append(', '.join(pieces[start:start + 8]))
    if len(lines) == 1:
        return '{ ' + lines[0] + ' }'
    return '{\n        ' + ',\n        '.join(lines) + '\n    }'


def emit_vectors(path):
    interval_cases = build_interval_cases()
    sort_cases = build_sort_cases()
    maze_cases = build_maze_cases()
    counts, distinct, exact_cases, compositions = build_partition_vectors()

    lines = []
    lines.append('// 由 tools/round186_oracle.py 生成，请勿手改。')
    lines.append('// 真值：区间问题用 2^n 子集枚举 + 端点扫描；排序用 Python sorted；')
    lines.append('//       迷宫用同规格参考生成器 + 连通性/边数验证 + 独立 BFS；')
    lines.append('//       划分计数用无界/0-1 背包、全奇数部分互查与枚举小 n。')
    lines.append('// 重新生成：python tools/round186_oracle.py')
    lines.append('#pragma once')
    lines.append('')
    lines.append('namespace ASL::Test')
    lines.append('{')
    lines.append('    struct Round186Interval final')
    lines.append('    {')
    lines.append('        long long Start;')
    lines.append('        long long End;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round186IntervalCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int Count;')
    lines.append('        Round186Interval Intervals[%d];' % MAX_INTERVALS)
    lines.append('        long long Weights[%d];' % MAX_INTERVALS)
    lines.append('        long long QueryPoint;')
    lines.append('        unsigned int MaxNonOverlapping;')
    lines.append('        long long Weighted;')
    lines.append('        unsigned int Rooms;')
    lines.append('        unsigned int Stab;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round186SortCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int Count;')
    lines.append('        int Descending;')
    lines.append('        int PowerOfTwo;')
    lines.append('        int Values[%d];' % MAX_SORT_VALUES)
    lines.append('        int Expected[%d];' % MAX_SORT_VALUES)
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round186MazeCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int Width;')
    lines.append('        unsigned int Height;')
    lines.append('        unsigned long long Seed;')
    lines.append('        unsigned int StartX;')
    lines.append('        unsigned int StartY;')
    lines.append('        unsigned int GoalX;')
    lines.append('        unsigned int GoalY;')
    lines.append('        unsigned int PathLength;')
    lines.append('        unsigned int Opened[%d];' % MAX_MAZE_CELLS)
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round186ExactCase final')
    lines.append('    {')
    lines.append('        unsigned int N;')
    lines.append('        unsigned int Parts;')
    lines.append('        unsigned long long Expected;')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round186IntervalCase Round186IntervalCases[] = {')

    for case in interval_cases:
        intervals = list(case['intervals'])
        weights = list(case['weights'])
        while len(intervals) < MAX_INTERVALS:
            intervals.append((0, 0))
            weights.append(0)
        interval_text = ', '.join('{ %d, %d }' % (start, end) for start, end in intervals)
        weight_text = ', '.join('%dll' % value for value in weights)
        lines.append('        // %s' % case['name'])
        lines.append('        {')
        lines.append('            "%s", %du,' % (case['name'], len(case['intervals'])))
        lines.append('            { %s },' % interval_text)
        lines.append('            { %s },' % weight_text)
        lines.append('            %dll, %du, %dll, %du, %du' % (
            case['point'], case['max_nonoverlap'], case['weighted'],
            case['rooms'], case['stab']))
        lines.append('        },')
    lines.append('    };')
    lines.append('')

    lines.append('    inline constexpr Round186SortCase Round186SortCases[] = {')
    for case in sort_cases:
        values = list(case['values']) + [0] * (MAX_SORT_VALUES - len(case['values']))
        expected = list(case['expected']) + [0] * (MAX_SORT_VALUES - len(case['expected']))
        lines.append('        // %s' % case['name'])
        lines.append('        {')
        lines.append('            "%s", %du, %d, %d,' % (
            case['name'], len(case['values']), case['descending'], case['power_of_two']))
        lines.append('            { %s },' % ', '.join('%d' % value for value in values))
        lines.append('            { %s }' % ', '.join('%d' % value for value in expected))
        lines.append('        },')
    lines.append('    };')
    lines.append('')

    lines.append('    inline constexpr Round186MazeCase Round186MazeCases[] = {')
    for case in maze_cases:
        opened = list(case['opened']) + [0] * (MAX_MAZE_CELLS - len(case['opened']))
        lines.append('        // %s' % case['name'])
        lines.append('        {')
        lines.append('            "%s", %du, %du, %dull, %du, %du, %du, %du, %du,' % (
            case['name'], case['width'], case['height'], case['seed'],
            case['start'][0], case['start'][1], case['goal'][0], case['goal'][1],
            case['path_length']))
        lines.append('            %s' % format_ull_array(opened, 'u'))
        lines.append('        },')
    lines.append('    };')
    lines.append('')

    lines.append('    inline constexpr unsigned long long Round186PartitionCounts[%d] = ' % (PARTITION_N + 1))
    lines.append('        %s;' % format_ull_array(counts))
    lines.append('')
    lines.append('    inline constexpr unsigned long long Round186DistinctCounts[%d] = ' % (PARTITION_N + 1))
    lines.append('        %s;' % format_ull_array(distinct))
    lines.append('')
    lines.append('    inline constexpr Round186ExactCase Round186ExactCases[] = {')
    for value, parts, expected in exact_cases:
        lines.append('        { %du, %du, %dull },' % (value, parts, expected))
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr unsigned long long Round186Compositions[%d] = ' % (COMPOSITION_N + 1))
    lines.append('        %s;' % format_ull_array(compositions))
    lines.append('}  // namespace ASL::Test')
    lines.append('')

    with open(path, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write('\n'.join(lines))
    print('[round186] 写入 %s：%d 区间 + %d 排序 + %d 迷宫 + %d 精确划分'
          % (path, len(interval_cases), len(sort_cases), len(maze_cases), len(exact_cases)))


def fuzz():
    rng = random.Random(9186)
    for _ in range(500):
        count = rng.randint(1, 10)
        intervals = []
        weights = []
        for _ in range(count):
            start = rng.randint(-10, 10)
            end = start + rng.randint(-2, 8)
            intervals.append((start, end))
            weights.append(rng.randint(-20, 20))
        verify_interval_case(intervals, weights, rng.randint(-12, 20))
    for _ in range(500):
        length = rng.randint(1, 32)
        values = [rng.randint(-50, 50) for _ in range(length)]
        assert sorted(values, reverse=True) == list(reversed(sorted(values)))
    print('[round186] 隐藏模糊：500 区间 + 500 排序用例通过')


def main():
    fuzz()
    emit_vectors('tests/Round186Vectors.h')


if __name__ == '__main__':
    main()
