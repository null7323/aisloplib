#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 191 批独立 oracle：最大/最小子数组和 / 单位时间作业调度 / 跳跃游戏。

策略
----
1. 子数组极值：暴力枚举所有 `[b, e)` 子段，按「和 → 起点最小 → 终点最小」
   取极值，与 C++ 的 Kadane 扫描结构完全不同；环形最大值再枚举二倍数组上
   长度不超过 n 的所有子段；至多删一个元素则显式枚举删除位置。
2. 作业调度：暴力枚举作业子集，用「排序后的第 k 个截止期 ≥ k」判定可行性；
   最大收益与最少逾期数都来自枚举，而不是 C++ 的并查集贪心 / Moore–Hodgson。
3. 跳跃游戏：最少跳跃用 Python BFS 建显式图；路径数用 O(n²) 前驱累加；
   最小代价用朴素 O(n·maxStep) 动态规划；三者的递推方向与 C++ 的贪心 /
   差分区间 / 单调队列均不同。

生成 tests/Round191Vectors.h，运行方式：
    python tools/round191_oracle.py
"""

from __future__ import annotations

import random
from collections import deque

INVALID_U32 = 0xFFFFFFFF
UNREACHABLE_SIZE = 0xFFFFFFFFFFFFFFFF
UNREACHABLE_COST = 0x7FFFFFFFFFFFFFFF
UINT64_MAX = 0xFFFFFFFFFFFFFFFF
INT64_MIN = -(1 << 63)
INT64_MAX = (1 << 63) - 1

MAX_SUBARRAY = 32
MAX_JOBS = 16
MAX_JUMPS = 96
MAX_COSTS = 32


# ---------------------------------------------------------------------------
# 子数组极值（暴力）
# ---------------------------------------------------------------------------

def brute_max_subarray(data):
    """返回 (sum, begin, end)，并列取起点最小、其次终点最小。"""
    best = None
    for begin in range(len(data)):
        total = 0
        for end in range(begin, len(data)):
            total += data[end]
            key = (total, -begin, -(end + 1))
            if best is None or key > best[0]:
                best = (key, total, begin, end + 1)
    if best is None:
        return 0, 0, 0
    return best[1], best[2], best[3]


def brute_min_subarray(data):
    best = None
    for begin in range(len(data)):
        total = 0
        for end in range(begin, len(data)):
            total += data[end]
            key = (-total, -begin, -(end + 1))
            if best is None or key > best[0]:
                best = (key, total, begin, end + 1)
    if best is None:
        return 0, 0, 0
    return best[1], best[2], best[3]


def brute_allow_empty(data):
    if not data:
        return 0
    value, _, _ = brute_max_subarray(data)
    return max(0, value)


def brute_circular(data):
    n = len(data)
    if n == 0:
        return 0
    doubled = data + data
    best = None
    for begin in range(n):
        total = 0
        for length in range(1, n + 1):
            total += doubled[begin + length - 1]
            best = total if best is None else max(best, total)
    return best


def brute_one_deletion(data):
    n = len(data)
    if n == 0:
        return 0
    best = None
    for begin in range(n):
        total = 0
        for end in range(begin, n):
            total += data[end]
            best = total if best is None else max(best, total)
            if end > begin:
                for removed in range(begin, end + 1):
                    candidate = total - data[removed]
                    best = max(best, candidate)
    return best


# ---------------------------------------------------------------------------
# 作业调度（子集枚举）
# ---------------------------------------------------------------------------

def feasible_subset(selected, jobs):
    deadlines = sorted(jobs[i][0] for i in selected)
    return all(deadline >= k + 1 for k, deadline in enumerate(deadlines))


def brute_max_profit(jobs):
    n = len(jobs)
    best = 0
    for mask in range(1 << n):
        selected = [i for i in range(n) if (mask >> i) & 1]
        if any(jobs[i][1] <= 0 or jobs[i][0] == 0 for i in selected):
            continue
        if feasible_subset(selected, jobs):
            total = sum(jobs[i][1] for i in selected)
            best = max(best, total)
    return best


def brute_min_late(jobs):
    n = len(jobs)
    best_on_time = 0
    for mask in range(1 << n):
        selected = [i for i in range(n) if (mask >> i) & 1]
        if feasible_subset(selected, jobs):
            best_on_time = max(best_on_time, len(selected))
    return n - best_on_time


def brute_feasible(jobs):
    return feasible_subset(list(range(len(jobs))), jobs)


# ---------------------------------------------------------------------------
# 跳跃游戏
# ---------------------------------------------------------------------------

def brute_jumps(steps):
    """返回 (最少跳跃数, 是否可达)。"""
    n = len(steps)
    if n == 0:
        return None, False
    if n == 1:
        return 0, True
    distance = [None] * n
    distance[0] = 0
    queue = deque([0])
    while queue:
        index = queue.popleft()
        for target in range(index + 1, min(n, index + steps[index] + 1)):
            if distance[target] is None:
                distance[target] = distance[index] + 1
                queue.append(target)
    return distance[-1], distance[-1] is not None


def brute_paths(steps):
    """返回 (路径数, 是否溢出 UInt64)。"""
    n = len(steps)
    if n == 0:
        return 0, False
    ways = [0] * n
    ways[0] = 1
    for index in range(n):
        for target in range(index + 1, min(n, index + steps[index] + 1)):
            ways[target] += ways[index]
    value = ways[-1]
    return value, value > UINT64_MAX


def brute_min_cost(costs, max_step):
    n = len(costs)
    if n == 0:
        return UNREACHABLE_COST
    if n == 1:
        return costs[0]
    if max_step == 0:
        return UNREACHABLE_COST
    infinity = 1 << 120
    dp = [infinity] * n
    dp[0] = costs[0]
    for index in range(n):
        if dp[index] == infinity:
            continue
        for target in range(index + 1, min(n, index + max_step + 1)):
            candidate = dp[index] + costs[target]
            if candidate < dp[target]:
                dp[target] = candidate
    return dp[-1] if dp[-1] != infinity else UNREACHABLE_COST


# ---------------------------------------------------------------------------
# 模糊对拍
# ---------------------------------------------------------------------------

def fuzz():
    rng = random.Random(191191)
    failures = 0

    subarray_cases = [
        [-2, 1, -3, 4, -1, 2, 1, -5, 4],
        [-3, -1, -2],
        [0, 0, 0],
        [7],
        [1, -1, 1],
        [5, -3, 5],
        [1, 2, 3, 4],
        [2, -2, 2],
        [-1, 0, 0, -1],
        [-2, -5],
        [1, -2, 0, 3],
        [2, -1, 2, -1, 2],
    ]
    for data in subarray_cases:
        max_sum, max_begin, max_end = brute_max_subarray(data)
        min_sum, min_begin, min_end = brute_min_subarray(data)
        if brute_allow_empty(data) != max(0, max_sum):
            failures += 1
        if min_sum > max_sum:
            failures += 1
        if not (0 <= max_begin < max_end <= len(data)):
            failures += 1
        if not (0 <= min_begin < min_end <= len(data)):
            failures += 1

    for _ in range(400):
        n = rng.randint(1, 12)
        data = [rng.randint(-9, 9) for _ in range(n)]
        max_sum, max_begin, max_end = brute_max_subarray(data)
        min_sum, min_begin, min_end = brute_min_subarray(data)
        all_sums = [sum(data[begin:end]) for begin in range(n)
                    for end in range(begin + 1, n + 1)]
        if max_sum != max(all_sums) or min_sum != min(all_sums):
            failures += 1
        # 并列规则：和相同时起点最小、其次终点最小。
        for begin in range(n):
            for end in range(begin + 1, n + 1):
                if sum(data[begin:end]) == max_sum:
                    if (begin, end) < (max_begin, max_end):
                        failures += 1
                if sum(data[begin:end]) == min_sum:
                    if (begin, end) < (min_begin, min_end):
                        failures += 1
        if brute_circular(data) < max_sum:
            failures += 1
        if brute_one_deletion(data) < max_sum:
            failures += 1
        if brute_one_deletion(data) > sum(value for value in data if value > 0):
            failures += 1

    for _ in range(300):
        n = rng.randint(1, 8)
        jobs = [(rng.randint(0, 6), rng.randint(-5, 20)) for _ in range(n)]
        if brute_max_profit(jobs) < 0:
            failures += 1
        if brute_max_profit(jobs) > sum(profit for _, profit in jobs if profit > 0):
            failures += 1
        late = brute_min_late(jobs)
        if not (0 <= late <= n):
            failures += 1
        if brute_feasible(jobs) != (late == 0):
            failures += 1

    for _ in range(400):
        n = rng.randint(1, 14)
        steps = [rng.randint(0, 5) for _ in range(n)]
        jumps, reachable = brute_jumps(steps)
        if reachable != (jumps is not None):
            failures += 1
        if reachable and (jumps is None or jumps < 0):
            failures += 1

    for _ in range(300):
        n = rng.randint(1, 18)
        steps = [rng.randint(0, n) for _ in range(n)]
        ways, overflow = brute_paths(steps)
        _, reachable = brute_jumps(steps)
        if not overflow:
            if reachable and ways <= 0:
                failures += 1
            if not reachable and ways != 0:
                failures += 1

    for _ in range(300):
        n = rng.randint(1, 12)
        costs = [rng.randint(-20, 20) for _ in range(n)]
        max_step = rng.randint(0, n + 2)
        value = brute_min_cost(costs, max_step)
        if max_step == 0 and n > 1 and value != UNREACHABLE_COST:
            failures += 1
        if max_step >= n - 1 and n >= 2 and all(cost >= 0 for cost in costs):
            if value != costs[0] + costs[-1]:
                failures += 1
        if all(cost >= 0 for cost in costs) and value != UNREACHABLE_COST:
            if value > sum(costs):
                failures += 1
        if value < INT64_MIN or value > INT64_MAX:
            failures += 1

    return failures


# ---------------------------------------------------------------------------
# 向量
# ---------------------------------------------------------------------------

SUBARRAY_CASES = [
    ("classic", [-2, 1, -3, 4, -1, 2, 1, -5, 4]),
    ("all-negative", [-3, -1, -2]),
    ("all-zero", [0, 0, 0]),
    ("single", [7]),
    ("tie", [1, -1, 1]),
    ("wrap", [5, -3, 5]),
    ("positive", [1, 2, 3, 4]),
    ("zero-tie", [-1, 0, 0, -1]),
    ("two", [-1, 2]),
    ("alternating", [2, -1, 2, -1, 2]),
    ("one-deletion", [1, -2, 0, 3]),
    ("neg-big", [-7, -4, -9, -2]),
]

JOB_CASES = [
    ("classic", [(2, 100), (1, 19), (2, 27), (1, 25), (3, 15)]),
    ("all-fit", [(1, 5), (2, 6), (3, 7)]),
    ("deadline-zero", [(0, 10), (2, 5)]),
    ("negative", [(2, -5), (2, 3), (2, 4)]),
    ("tie-profit", [(1, 5), (2, 5), (2, 5)]),
    ("huge-deadline", [(1000000000000000000, 5), (1, 7)]),
    ("zero-profit", [(1, 0)]),
    ("many", [(4, 70), (2, 60), (4, 50), (1, 40), (3, 30), (4, 20)]),
    ("same-deadline", [(3, 10), (3, 20), (3, 30)]),
    ("negative-all", [(2, -1), (2, -2)]),
    ("one-late", [(1, 10), (1, 20), (2, 30)]),
    ("zero-and-positive", [(0, 50), (1, 5), (2, 6)]),
]

JUMP_CASES = [
    ("book", [2, 3, 1, 1, 4]),
    ("blocked", [3, 2, 1, 0, 4]),
    ("single-zero", [0]),
    ("two-blocked", [0, 1]),
    ("ones", [1, 1, 1, 1]),
    ("two-first", [2, 0, 0]),
    ("big-first", [5, 0, 0, 0]),
    ("trap", [1, 0, 1]),
    ("zeros-long", [0, 0, 0]),
    ("last-step", [1, 2, 0]),
    ("path-small", [2, 2, 2]),
    ("path-composition", [1, 2, 3]),
    ("path-ones", [1, 1, 1]),
    ("path-big", [3, 3, 3, 3]),
]

OVERFLOW_STEPS = [95] * 96

FROG_CASES = [
    ("small", [0, 1, 2, 3, 4], 2),
    ("step-one", [10, 15, 20], 1),
    ("step-two", [10, 15, 20], 2),
    ("negative", [-5, 10, -3, 5], 2),
    ("full-jump", [10, 15, 20], 2),
    ("single", [42], 0),
    ("no-step", [3, 4, 5], 0),
    ("big-step", [9, -2, 4, -7, 6], 3),
]


def emit_u32(value):
    return f"{value}u"


def emit_array(values, fmt=str):
    return ", ".join(fmt(value) for value in values)


def main():
    failures = fuzz()
    if failures != 0:
        raise SystemExit(f"fuzz 对拍失败 {failures} 项")

    lines = []
    lines.append("// 由 tools/round191_oracle.py 生成，请勿手改。")
    lines.append("// 真值：子数组极值用暴力枚举（含并列规则）；作业调度用子集枚举 +")
    lines.append("//       截止期可行性判定；跳跃最少次数用 BFS；路径数用 O(n²) 累加；")
    lines.append("//       最小代价用朴素 O(n·maxStep) 动态规划。")
    lines.append("// 重新生成：python tools/round191_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct Round191SubarrayCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        long long Data[32];")
    lines.append("        long long MaxSum;")
    lines.append("        unsigned int MaxBegin;")
    lines.append("        unsigned int MaxEnd;")
    lines.append("        long long MinSum;")
    lines.append("        unsigned int MinBegin;")
    lines.append("        unsigned int MinEnd;")
    lines.append("        long long AllowEmpty;")
    lines.append("        long long Circular;")
    lines.append("        long long OneDeletion;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round191JobCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        unsigned long long Deadline[16];")
    lines.append("        long long Profit[16];")
    lines.append("        long long MaxProfit;")
    lines.append("        unsigned int LateCount;")
    lines.append("        int Feasible;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round191JumpCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        unsigned int Steps[96];")
    lines.append("        unsigned long long MinJumps;")
    lines.append("        int Reachable;")
    lines.append("        unsigned long long PathWays;")
    lines.append("        int PathOverflow;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round191FrogCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        unsigned int MaxStep;")
    lines.append("        long long Costs[32];")
    lines.append("        long long MinCost;")
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round191SubarrayCase Round191SubarrayCases[] = {")
    for name, data in SUBARRAY_CASES:
        max_sum, max_begin, max_end = brute_max_subarray(data)
        min_sum, min_begin, min_end = brute_min_subarray(data)
        allow_empty = brute_allow_empty(data)
        circular = brute_circular(data)
        one_deletion = brute_one_deletion(data)
        lines.append(
            '        {{ "{0}", {1}u, {{ {2} }}, {3}, {4}u, {5}u, {6}, {7}u, {8}u, '
            '{9}, {10}, {11} }},'.format(
                name, len(data), emit_array(data), max_sum, max_begin, max_end,
                min_sum, min_begin, min_end, allow_empty, circular, one_deletion))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round191JobCase Round191JobCases[] = {")
    for name, jobs in JOB_CASES:
        deadlines = [job[0] for job in jobs]
        profits = [job[1] for job in jobs]
        lines.append(
            '        {{ "{0}", {1}u, {{ {2} }}, {{ {3} }}, {4}, {5}u, {6} }},'.format(
                name, len(jobs),
                emit_array(deadlines, lambda v: f"{v}ull"),
                emit_array(profits),
                brute_max_profit(jobs), brute_min_late(jobs),
                1 if brute_feasible(jobs) else 0))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round191JumpCase Round191JumpCases[] = {")
    for name, steps in JUMP_CASES:
        jumps, reachable = brute_jumps(steps)
        ways, overflow = brute_paths(steps)
        jumps_text = "18446744073709551615ull" if not reachable else f"{jumps}ull"
        ways_text = "0ull" if overflow else f"{ways}ull"
        lines.append(
            '        {{ "{0}", {1}u, {{ {2} }}, {3}, {4}, {5}, {6} }},'.format(
                name, len(steps), emit_array(steps), jumps_text,
                1 if reachable else 0, ways_text, 1 if overflow else 0))
    lines.append("")
    ways, overflow = brute_paths(OVERFLOW_STEPS)
    if not overflow:
        raise SystemExit("溢出用例没有触发 UInt64 溢出")
    lines.append(
        '        {{ "path-overflow", {0}u, {{ {1} }}, 1ull, 1, 0ull, 1 }},'.format(
            len(OVERFLOW_STEPS), emit_array(OVERFLOW_STEPS)))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round191FrogCase Round191FrogCases[] = {")
    for name, costs, max_step in FROG_CASES:
        value = brute_min_cost(costs, max_step)
        value_text = "9223372036854775807" if value == UNREACHABLE_COST else str(value)
        lines.append(
            '        {{ "{0}", {1}u, {2}u, {{ {3} }}, {4} }},'.format(
                name, len(costs), max_step, emit_array(costs), value_text))
    lines.append("    };")
    lines.append("}")
    lines.append("")

    with open("tests/Round191Vectors.h", "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines))
    print("fuzz: 0 失败")
    print("已生成 tests/Round191Vectors.h")


if __name__ == "__main__":
    main()
