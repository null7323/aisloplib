#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 270 轮 oracle：网格连通经典题（腐烂橘子/最短桥/两洋/岛屿面积）。

真值全部用 Python 的 BFS/DFS 独立实现（显式队列），与 C++ 的向量队列实现
只共享题面语义，不共享代码结构。

生成 tests/Round270Vectors.h，运行方式：
    python tools/round270_oracle.py
"""

from __future__ import annotations

from collections import deque

MAX_CELLS = 64


def neighbours(rows, cols, index):
    row, col = divmod(index, cols)
    if row > 0: yield index - cols
    if row + 1 < rows: yield index + cols
    if col > 0: yield index - 1
    if col + 1 < cols: yield index + 1


def rotting(grid, rows, cols):
    if not grid:
        return 0
    cells = list(grid)
    queue = deque()
    fresh = 0
    for index, value in enumerate(cells):
        if value == 1:
            fresh += 1
        elif value == 2:
            queue.append(index)
    if fresh == 0:
        return 0
    minutes = 0
    while queue:
        spread = False
        for _ in range(len(queue)):
            index = queue.popleft()
            for nxt in neighbours(rows, cols, index):
                if cells[nxt] == 1:
                    cells[nxt] = 2
                    fresh -= 1
                    queue.append(nxt)
                    spread = True
        if spread:
            minutes += 1
    return minutes if fresh == 0 else -1


def shortest_bridge(grid, rows, cols):
    if not grid:
        return -1
    total = rows * cols
    first = next((i for i, v in enumerate(grid) if v == 1), None)
    if first is None:
        return -1
    island = [False] * total
    stack = [first]
    island[first] = True
    water = deque()
    while stack:
        index = stack.pop()
        for nxt in neighbours(rows, cols, index):
            if grid[nxt] == 1 and not island[nxt]:
                island[nxt] = True
                stack.append(nxt)
            elif grid[nxt] == 0 and not island[nxt]:
                island[nxt] = True
                water.append((nxt, 1))
    while water:
        index, distance = water.popleft()
        for nxt in neighbours(rows, cols, index):
            if island[nxt]:
                continue
            if grid[nxt] == 1:
                return distance
            island[nxt] = True
            water.append((nxt, distance + 1))
    return -1


def pacific_atlantic(heights, rows, cols):
    if not heights:
        return 0
    total = rows * cols
    def flood(starts):
        reached = [False] * total
        queue = deque()
        for index in starts:
            if not reached[index]:
                reached[index] = True
                queue.append(index)
        while queue:
            index = queue.popleft()
            for nxt in neighbours(rows, cols, index):
                if not reached[nxt] and heights[nxt] >= heights[index]:
                    reached[nxt] = True
                    queue.append(nxt)
        return reached
    pacific = [r * cols for r in range(rows)] + list(range(cols))
    atlantic = [r * cols + cols - 1 for r in range(rows)] + [(rows - 1) * cols + c for c in range(cols)]
    left = flood(pacific)
    right = flood(atlantic)
    return sum(1 for a, b in zip(left, right) if a and b)


def max_area(grid, rows, cols):
    if not grid:
        return 0
    seen = [False] * (rows * cols)
    best = 0
    for start, value in enumerate(grid):
        if value != 1 or seen[start]:
            continue
        seen[start] = True
        stack = [start]
        area = 0
        while stack:
            index = stack.pop()
            area += 1
            row, col = divmod(index, cols)
            for nxt in neighbours(rows, cols, index):
                if grid[nxt] == 1 and not seen[nxt]:
                    seen[nxt] = True
                    stack.append(nxt)
        best = max(best, area)
    return best


ORANGE_CASES = [
    ("classic", [[2, 1, 1], [1, 1, 0], [0, 1, 1]]),
    ("impossible", [[2, 1, 1], [0, 1, 1], [1, 0, 1]]),
    ("no-fresh", [[0, 2, 0]]),
    ("no-rotten", [[1, 1], [1, 1]]),
    ("empty", []),
    ("all-rotten", [[2, 2], [2, 2]]),
    ("single", [[1]]),
]

BRIDGE_CASES = [
    ("diagonal", [[0, 1], [1, 0]]),
    ("far", [[1, 1, 0, 0], [0, 0, 0, 0], [0, 0, 1, 1]]),
    ("two-diag", [[1, 0], [0, 1]]),
    ("single-island", [[1, 1]]),
    ("all-water", [[0, 0], [0, 0]]),
    ("close", [[1, 0, 1]]),
]

OCEAN_CASES = [
    ("classic", [[1, 2, 2, 3, 5], [3, 2, 3, 4, 4], [2, 4, 5, 3, 1], [6, 7, 1, 4, 5], [5, 1, 1, 2, 4]]),
    ("single", [[1]]),
    ("flat", [[1, 1], [1, 1]]),
    ("increasing", [[1, 2, 3], [4, 5, 6]]),
    ("decreasing", [[6, 5, 4], [3, 2, 1]]),
    ("empty", []),
]

AREA_CASES = [
    ("classic", [[0, 0, 1, 0], [1, 1, 1, 0], [0, 1, 0, 0]]),
    ("empty", []),
    ("all-water", [[0, 0], [0, 0]]),
    ("all-land", [[1, 1], [1, 1]]),
    ("checker", [[1, 0, 1], [0, 1, 0], [1, 0, 1]]),
]


def emit(values):
    return ", ".join(values)


def flatten(grid, rows, cols):
    values = [str(value) for row in grid for value in row]
    return values + ["0"] * (MAX_CELLS - rows * cols)


def main():
    lines = []
    lines.append("// 由 tools/round270_oracle.py 生成，请勿手改。")
    lines.append("// 真值：Python 显式队列 BFS/DFS（腐烂/桥/两洋/面积）。")
    lines.append("// 重新生成：python tools/round270_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    for struct_name in ["Round270OrangeCase", "Round270BridgeCase", "Round270OceanCase", "Round270AreaCase"]:
        lines.append("    struct " + struct_name + " final")
        lines.append("    {")
        lines.append("        const char* Name;")
        lines.append("        unsigned int Rows;")
        lines.append("        unsigned int Cols;")
        lines.append("        int Grid[64];")
        lines.append("        long long Expected;")
        lines.append("    };")
        lines.append("")

    def emit_cases(name, cases, compute, title):
        lines.append("    inline constexpr " + name + " " + title + "[] = {")
        for case_name, grid in cases:
            rows = len(grid)
            cols = len(grid[0]) if rows else 0
            flat = [value for row in grid for value in row]
            expected = compute(flat, rows, cols)
            lines.append('        {{ "{0}", {1}u, {2}u, {{ {3} }}, {4} }},'.format(
                case_name, rows, cols, emit(flatten(grid, rows, cols)), expected))
        lines.append("    };")
        lines.append("")

    emit_cases("Round270OrangeCase", ORANGE_CASES, rotting, "Round270OrangeCases")
    emit_cases("Round270BridgeCase", BRIDGE_CASES, shortest_bridge, "Round270BridgeCases")
    emit_cases("Round270OceanCase", OCEAN_CASES, pacific_atlantic, "Round270OceanCases")
    emit_cases("Round270AreaCase", AREA_CASES, max_area, "Round270AreaCases")
    lines.append("}")
    lines.append("")
    with open("tests/Round270Vectors.h", "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines))
    print("已生成 tests/Round270Vectors.h")


if __name__ == "__main__":
    main()
