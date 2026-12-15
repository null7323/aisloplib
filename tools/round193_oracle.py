#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 193 批独立 oracle：接雨水 / 分发糖果 / 任务调度。

策略
----
1. 接雨水：对每根柱子分别求左右两侧最高值（O(n²)），逐柱水量与总量都来自
   这个朴素定义；盛水容器枚举所有柱对。与 C++ 的对撞双指针完全独立。
2. 分发糖果：从全 1 出发做约束松弛直到不动点（单调上升，至多 n 轮），
   与 C++ 的左右两遍扫描不同；另用两遍扫描的 Python 镜像交叉验证。
3. 任务调度：用最大堆 + 冷却队列逐时间片模拟，与 C++ 的闭式下界公式
   互相独立；同时用公式镜像交叉验证。

生成 tests/Round193Vectors.h，运行方式：
    python tools/round193_oracle.py
"""

from __future__ import annotations

import heapq
import random
from collections import Counter

MAX_RAIN = 32
MAX_CANDY = 32
MAX_TASKS = 16


# ---------------------------------------------------------------------------
# 接雨水（朴素左右最高值 + 柱对枚举）
# ---------------------------------------------------------------------------

def clamp_height(value):
    return value if value > 0 else 0


def rain_profile(heights):
    n = len(heights)
    clamped = [clamp_height(value) for value in heights]
    water = [0] * n
    for index in range(n):
        left = max(clamped[:index], default=0)
        right = max(clamped[index + 1:], default=0)
        bound = min(left, right)
        if bound > clamped[index]:
            water[index] = bound - clamped[index]
    return water


def rain_total(heights):
    return sum(rain_profile(heights))


def container_brute(heights):
    n = len(heights)
    clamped = [clamp_height(value) for value in heights]
    best = 0
    for left in range(n):
        for right in range(left + 1, n):
            area = min(clamped[left], clamped[right]) * (right - left)
            if area > best:
                best = area
    return best


# ---------------------------------------------------------------------------
# 分发糖果（约束松弛）
# ---------------------------------------------------------------------------

def candy_relax(ratings):
    n = len(ratings)
    if n == 0:
        return 0, []
    values = [1] * n
    changed = True
    while changed:
        changed = False
        for index in range(n):
            if index + 1 < n and ratings[index] > ratings[index + 1]:
                if values[index] <= values[index + 1]:
                    values[index] = values[index + 1] + 1
                    changed = True
            if index + 1 < n and ratings[index + 1] > ratings[index]:
                if values[index + 1] <= values[index]:
                    values[index + 1] = values[index] + 1
                    changed = True
    return sum(values), values


def candy_two_pass(ratings):
    """C++ 两遍扫描结构的镜像。"""
    n = len(ratings)
    if n == 0:
        return 0, []
    values = [1] * n
    for index in range(1, n):
        if ratings[index] > ratings[index - 1]:
            values[index] = values[index - 1] + 1
    for index in range(n - 2, -1, -1):
        if ratings[index] > ratings[index + 1] and values[index] <= values[index + 1]:
            values[index] = values[index + 1] + 1
    return sum(values), values


# ---------------------------------------------------------------------------
# 任务调度（堆模拟 + 闭式公式镜像）
# ---------------------------------------------------------------------------

def task_simulate(tasks, cooldown):
    if not tasks:
        return 0
    counts = Counter(tasks)
    heap = [(-count, task) for task, count in counts.items()]
    heapq.heapify(heap)
    ready = []  # (可再次使用的时间片, 负剩余次数, 任务)
    time = 0
    while heap or ready:
        if heap:
            negative, task = heapq.heappop(heap)
            if negative + 1 < 0:
                heapq.heappush(ready, (time + cooldown + 1, negative + 1, task))
        time += 1
        while ready and ready[0][0] == time:
            _, negative, task = heapq.heappop(ready)
            heapq.heappush(heap, (negative, task))
    return time


def task_formula(tasks, cooldown):
    if not tasks:
        return 0
    counts = Counter(tasks)
    max_frequency = max(counts.values())
    max_kinds = sum(1 for value in counts.values() if value == max_frequency)
    return max(len(tasks), (max_frequency - 1) * (cooldown + 1) + max_kinds)


# ---------------------------------------------------------------------------
# 模糊对拍
# ---------------------------------------------------------------------------

def fuzz():
    rng = random.Random(193193)
    failures = 0

    for _ in range(300):
        n = rng.randint(0, 12)
        heights = [rng.randint(-2, 8) for _ in range(n)]
        profile = rain_profile(heights)
        total = sum(profile)
        if total < 0:
            failures += 1
        if any(item < 0 for item in profile):
            failures += 1
        if n >= 1 and (profile[0] != 0 or profile[-1] != 0):
            failures += 1
        # 负高度与 0 等价。
        zeroed = [clamp_height(value) for value in heights]
        if rain_profile(zeroed) != profile:
            failures += 1
        # 每根柱子的水量不超过两侧较矮者。
        for index in range(n):
            left = max(zeroed[:index], default=0)
            right = max(zeroed[index + 1:], default=0)
            if profile[index] > min(left, right):
                failures += 1
        if container_brute(heights) < 0:
            failures += 1
        if n < 2 and container_brute(heights) != 0:
            failures += 1
        # 容器面积为 0 当且仅当所有高度为 0。
        if all(value <= 0 for value in heights) and container_brute(heights) != 0:
            failures += 1

    for _ in range(300):
        n = rng.randint(0, 10)
        ratings = [rng.randint(-3, 3) for _ in range(n)]
        total, values = candy_relax(ratings)
        if candy_two_pass(ratings) != (total, values):
            failures += 1
        if n > 0 and any(value < 1 for value in values):
            failures += 1
        if n > 0 and total < n:
            failures += 1
        for index in range(n - 1):
            if ratings[index] > ratings[index + 1] and values[index] <= values[index + 1]:
                failures += 1
            if ratings[index + 1] > ratings[index] and values[index + 1] <= values[index]:
                failures += 1
        # 单调递增/递减时最少糖果数为 n(n+1)/2。
        if ratings == sorted(set(ratings)) and len(set(ratings)) == n:
            increasing = all(ratings[i] < ratings[i + 1] for i in range(n - 1))
            decreasing = all(ratings[i] > ratings[i + 1] for i in range(n - 1))
            if (increasing or decreasing) and total != n * (n + 1) // 2:
                failures += 1

    for _ in range(300):
        n = rng.randint(0, 9)
        tasks = [rng.randint(-2, 3) for _ in range(n)]
        cooldown = rng.randint(0, 4)
        simulated = task_simulate(tasks, cooldown)
        formula = task_formula(tasks, cooldown)
        if simulated != formula:
            failures += 1
        if simulated < n:
            failures += 1
        if cooldown == 0 and simulated != n:
            failures += 1

    return failures


# ---------------------------------------------------------------------------
# 向量
# ---------------------------------------------------------------------------

RAIN_CASES = [
    ("classic", [0, 1, 0, 2, 1, 0, 1, 3, 2, 1, 2, 1]),
    ("container", [1, 8, 6, 2, 5, 4, 8, 3, 7]),
    ("empty", []),
    ("single", [4]),
    ("two", [1, 2]),
    ("flat", [3, 3, 3]),
    ("valley", [5, 0, 5]),
    ("negative", [-3, 2, -1, 4]),
    ("staircase", [4, 2, 0, 3, 2, 5]),
    ("two-down", [2, 1]),
    ("zeros", [0, 0, 0]),
    ("deep", [9, 1, 1, 1, 9]),
]

CANDY_CASES = [
    ("classic", [1, 0, 2]),
    ("equal-middle", [1, 2, 2]),
    ("valley", [1, 3, 2, 2, 1]),
    ("empty", []),
    ("single", [5]),
    ("increasing", [1, 2, 3, 4]),
    ("decreasing", [4, 3, 2, 1]),
    ("flat", [2, 2, 2]),
    ("negative", [-1, 0, -1]),
    ("camel", [3, 1, 2]),
    ("zigzag", [1, 2, 1, 2, 1]),
    ("cliff", [0, 1, 3, 2, 1, 0]),
]

TASK_CASES = [
    ("classic", [1, 1, 1, 2, 2, 3], 2),
    ("pair", [1, 1, 2, 2], 2),
    ("no-cooldown", [1, 1, 1], 0),
    ("one-cooldown", [1, 1, 1], 1),
    ("empty", [], 2),
    ("single", [7], 3),
    ("negative-ids", [-1, -1, 2, 2], 1),
    ("balanced", [1, 1, 2, 2, 3, 3], 2),
    ("distinct", [1, 2, 3], 5),
    ("long", [1, 1, 1, 1], 3),
    ("wide", [5, 6], 100),
    ("three-kinds", [1, 1, 2, 2, 3, 3], 1),
]


def emit_array(values):
    return ", ".join(str(value) for value in values)


def main():
    failures = fuzz()
    if failures != 0:
        raise SystemExit(f"fuzz 对拍失败 {failures} 项")

    lines = []
    lines.append("// 由 tools/round193_oracle.py 生成，请勿手改。")
    lines.append("// 真值：接雨水用左右最高值的朴素定义；分发糖果用约束松弛到不动点；")
    lines.append("//       任务调度用最大堆 + 冷却队列逐时间片模拟。")
    lines.append("// 重新生成：python tools/round193_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct Round193RainCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        long long Heights[32];")
    lines.append("        long long Total;")
    lines.append("        long long Container;")
    lines.append("        long long Water[32];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round193CandyCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        long long Ratings[32];")
    lines.append("        long long Total;")
    lines.append("        unsigned int Candies[32];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round193TaskCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        int Tasks[16];")
    lines.append("        unsigned int Cooldown;")
    lines.append("        unsigned long long Length;")
    lines.append("        unsigned long long Idle;")
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round193RainCase Round193RainCases[] = {")
    for name, heights in RAIN_CASES:
        if len(heights) > MAX_RAIN:
            raise SystemExit(f"{name} 柱数过多")
        profile = rain_profile(heights)
        total = sum(profile)
        padded = profile + [0] * (MAX_RAIN - len(profile))
        lines.append(
            '        {{ "{0}", {1}u, {{ {2} }}, {3}, {4}, {{ {5} }} }},'.format(
                name, len(heights), emit_array(heights), total,
                container_brute(heights), emit_array(padded)))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round193CandyCase Round193CandyCases[] = {")
    for name, ratings in CANDY_CASES:
        if len(ratings) > MAX_CANDY:
            raise SystemExit(f"{name} 孩子过多")
        total, values = candy_relax(ratings)
        padded = values + [0] * (MAX_CANDY - len(values))
        lines.append(
            '        {{ "{0}", {1}u, {{ {2} }}, {3}, {{ {4} }} }},'.format(
                name, len(ratings), emit_array(ratings), total, emit_array(padded)))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round193TaskCase Round193TaskCases[] = {")
    for name, tasks, cooldown in TASK_CASES:
        if len(tasks) > MAX_TASKS:
            raise SystemExit(f"{name} 任务过多")
        length = task_simulate(tasks, cooldown)
        idle = length - len(tasks)
        lines.append(
            '        {{ "{0}", {1}u, {{ {2} }}, {3}u, {4}ull, {5}ull }},'.format(
                name, len(tasks), emit_array(tasks), cooldown, length, idle))
    lines.append("    };")
    lines.append("}")
    lines.append("")

    with open("tests/Round193Vectors.h", "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines))
    print("fuzz: 0 失败")
    print("已生成 tests/Round193Vectors.h")


if __name__ == "__main__":
    main()
