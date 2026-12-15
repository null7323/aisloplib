#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 236 轮独立 oracle：Zobrist 哈希 / 树上倍增 / 矩阵与区间 / 栈贪心。

策略
----
1. Zobrist：Python 按 splitmix64 位运算（64 位掩码）独立复算，异或序列为
   逐项累积，最后再逐项移除回到 0。
2. 树上倍增：按父指针直接爬升求深度、LCA、第 k 祖先与距离，不使用倍增表；
   非法输入（环、越界）单独标记 Build 失败。
3. 矩阵/区间：矩阵按行列表直接模拟；区间排序后线性合并；插入即加一项再合并。
4. 栈贪心：Python 用列表模拟小行星碰撞；移除 k 位数字用单调栈另写一份。

生成 tests/Round236Vectors.h，运行方式：
    python tools/round236_oracle.py
"""

from __future__ import annotations

MASK = (1 << 64) - 1
UINT32_NONE = 0xFFFFFFFF
SIZE_NONE = 0xFFFFFFFFFFFFFFFF


def mix64(value):
    value &= MASK
    value ^= value >> 30
    value = (value * 0xBF58476D1CE4E5B9) & MASK
    value ^= value >> 27
    value = (value * 0x94D049BB133111EB) & MASK
    value ^= value >> 31
    return value & MASK


def zobrist_key(kind, cell, seed):
    kind_step = 0x9E3779B97F4A7C15
    cell_step = 0xC2B2AE3D27D4EB4F
    return mix64(seed + kind * kind_step + cell * cell_step)


# ---------------------------------------------------------------------------
# 树上倍增
# ---------------------------------------------------------------------------

def build_tree(parent):
    n = len(parent)
    if n == 0:
        return None
    for value in parent:
        if value < 0 or value >= n:
            return None
    depth = [None] * n
    for start in range(n):
        if depth[start] is not None:
            continue
        path = []
        node = start
        while depth[node] is None:
            if node in path:
                return None   # 非根节点撞回当前路径 ⇒ 环
            path.append(node)
            if parent[node] == node:
                break         # 根：自指不是环
            node = parent[node]
        for item in reversed(path):
            if parent[item] == item:
                depth[item] = 0
            elif depth[parent[item]] is not None:
                depth[item] = depth[parent[item]] + 1
            else:
                return None
    return depth


def lca(parent, depth, a, b):
    if depth[a] < depth[b]:
        a, b = b, a
    while depth[a] > depth[b]:
        a = parent[a]
    while a != b:
        a = parent[a]
        b = parent[b]
        if parent[a] == a and parent[b] == b and a != b:
            return None
    return a


def kth(parent, depth, node, steps):
    if steps > depth[node]:
        return None
    for _ in range(steps):
        node = parent[node]
    return node


def distance(parent, depth, a, b):
    ancestor = lca(parent, depth, a, b)
    if ancestor is None:
        return None
    return depth[a] + depth[b] - 2 * depth[ancestor]


# ---------------------------------------------------------------------------
# 矩阵 / 区间
# ---------------------------------------------------------------------------

def set_zeroes(matrix, rows, cols):
    data = list(matrix)
    zero_rows = {r for r in range(rows) for c in range(cols) if data[r * cols + c] == 0}
    zero_cols = {c for r in range(rows) for c in range(cols) if data[r * cols + c] == 0}
    for r in range(rows):
        for c in range(cols):
            if r in zero_rows or c in zero_cols:
                data[r * cols + c] = 0
    return data


def pascal_row(row):
    values = [1]
    for _ in range(row):
        values = [1] + [values[i] + values[i + 1] for i in range(len(values) - 1)] + [1]
    return values


def merge_ranges(ranges):
    ordered = sorted(ranges)
    merged = []
    for start, end in ordered:
        if merged and start <= merged[-1][1]:
            merged[-1][1] = max(merged[-1][1], end)
        else:
            merged.append([start, end])
    return merged


# ---------------------------------------------------------------------------
# 栈贪心
# ---------------------------------------------------------------------------

def asteroids(values):
    stack = []
    for value in values:
        alive = True
        while alive and stack and value < 0 < stack[-1]:
            if stack[-1] < -value:
                stack.pop()
            elif stack[-1] == -value:
                stack.pop()
                alive = False
            else:
                alive = False
        if alive:
            stack.append(value)
    return stack


def remove_k_digits(text, k):
    if k >= len(text):
        return "0"
    stack = []
    for digit in text:
        while k > 0 and stack and stack[-1] > digit:
            stack.pop()
            k -= 1
        stack.append(digit)
    if k > 0:
        stack = stack[:-k] if k < len(stack) else []
    result = "".join(stack).lstrip("0")
    return result if result else "0"


# ---------------------------------------------------------------------------
# 向量
# ---------------------------------------------------------------------------

KEY_CASES = [
    (0, 0, 0),
    (0x9E3779B97F4A7C15, 3, 7),
    (123456789, 12, 34),
    (0, 63, 0),
    (0xFFFFFFFFFFFFFFFF, 7, 9),
]

TOGGLE_CASES = [
    ("empty", 1, []),
    ("single", 7, [(2, 5)]),
    ("cancel", 9, [(1, 1), (1, 1)]),
    ("many", 42, [(0, 0), (1, 2), (3, 4), (5, 6), (7, 8)]),
    ("duplicates", 11, [(2, 2), (2, 3), (2, 2)]),
]

LIFT_CASES = [
    ("chain", [0, 0, 1, 2], [
        (0, 0, 3), (0, 1, 3), (0, 2, 3), (0, 3, 3),
        (1, 3, 2), (1, 3, 9), (2, 2, 0), (3, 0, 3), (3, 1, 2),
    ]),
    ("star", [0, 0, 0, 0], [
        (0, 1, 2), (0, 1, 3), (1, 2, 1), (2, 3, 0), (3, 2, 3),
    ]),
    ("two-trees", [0, 0, 2, 2], [
        (0, 0, 1), (0, 2, 3), (0, 1, 2), (1, 0, 1), (3, 0, 0), (3, 0, 2),
    ]),
    ("deep", [0, 0, 1, 1, 2, 3, 3, 5, 2], [
        (0, 4, 5), (0, 4, 6), (0, 7, 8), (1, 8, 3), (1, 7, 2),
        (2, 6, 0), (3, 4, 7), (3, 8, 5), (0, 8, 8),
    ]),
    ("single", [0], [(0, 0, 0), (1, 0, 1), (2, 0, 0), (3, 0, 0)]),
    ("cycle", [1, 2, 0], []),
    ("out-of-range", [0, 5], []),
    ("root-at-one", [1, 1], [(0, 0, 1), (2, 0, 1), (3, 0, 1)]),
]

MATRIX_CASES = [
    ("center", 3, 3, [1, 1, 1, 1, 0, 1, 1, 1, 1]),
    ("corner", 2, 3, [1, 2, 0, 4, 5, 6]),
    ("two-zeroes", 3, 4, [0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0, 12]),
    ("no-zero", 2, 2, [1, 2, 3, 4]),
    ("single-zero", 1, 1, [0]),
]

PASCAL_ROWS = [0, 1, 2, 3, 4, 5, 8]

MERGE_CASES = [
    ("classic", [(1, 3), (2, 6), (8, 10), (15, 18)]),
    ("touching", [(1, 4), (4, 5)]),
    ("unsorted", [(5, 6), (1, 2)]),
    ("nested", [(1, 10), (2, 3), (4, 5)]),
    ("single", [(1, 2)]),
    ("disjoint", [(1, 1), (3, 3), (5, 5)]),
    ("duplicate", [(2, 4), (2, 4)]),
]

INSERT_CASES = [
    ("middle", [(1, 3), (6, 9)], (2, 5)),
    ("before", [(4, 6)], (1, 2)),
    ("after", [(1, 2)], (4, 6)),
    ("cover", [(2, 3), (5, 6)], (1, 9)),
    ("empty", [], (5, 7)),
    ("adjacent", [(1, 2)], (3, 4)),
    ("overlap-many", [(1, 2), (3, 5), (6, 7), (8, 10), (12, 16)], (4, 8)),
]

ASTEROID_CASES = [
    ("classic", [5, 10, -5]),
    ("annihilate", [8, -8]),
    ("small", [10, 2, -5]),
    ("away", [-2, -1, 1, 2]),
    ("left-heavy", [1, -1, -2, -2]),
    ("one-big", [1, 2, -3]),
    ("mixed", [-5, 2, -3, 4]),
    ("empty", []),
]

DIGIT_CASES = [
    ("classic", "1432219", 3),
    ("zero-tail", "10200", 1),
    ("remove-all", "10", 2),
    ("one", "10", 1),
    ("none", "12345", 0),
    ("descending", "4321", 2),
    ("equal", "1111", 2),
    ("single", "9", 1),
    ("empty", "", 0),
    ("leading-zero", "100200", 1),
]


def emit_array(values):
    return ", ".join(str(value) for value in values)


def emit_u64_array(values):
    return ", ".join(f"{value}ull" for value in values)


def main():
    lines = []
    lines.append("// 由 tools/round236_oracle.py 生成，请勿手改。")
    lines.append("// 真值：splitmix64 / 父指针爬升 / 矩阵模拟 / 排序合并 / 列表栈模拟。")
    lines.append("// 重新生成：python tools/round236_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct Round236KeyCase final")
    lines.append("    {")
    lines.append("        unsigned long long Seed;")
    lines.append("        unsigned int Kind;")
    lines.append("        unsigned int Cell;")
    lines.append("        unsigned long long Expected;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round236ToggleCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned long long Seed;")
    lines.append("        unsigned int Count;")
    lines.append("        unsigned int Kind[16];")
    lines.append("        unsigned int Cell[16];")
    lines.append("        unsigned long long Expected;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round236LiftCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        unsigned int Parent[16];")
    lines.append("        int BuildOk;")
    lines.append("        unsigned int QueryCount;")
    lines.append("        int QueryType[12];")
    lines.append("        unsigned int QueryA[12];")
    lines.append("        unsigned int QueryB[12];")
    lines.append("        unsigned long long QueryExpected[12];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round236MatrixCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Rows;")
    lines.append("        unsigned int Cols;")
    lines.append("        long long Input[16];")
    lines.append("        long long Expected[16];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round236PascalCase final")
    lines.append("    {")
    lines.append("        unsigned int Row;")
    lines.append("        unsigned long long Expected[9];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round236IntervalCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        long long Intervals[16];")
    lines.append("        unsigned int ExpectedCount;")
    lines.append("        long long Expected[16];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round236InsertCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        long long Intervals[16];")
    lines.append("        long long Start;")
    lines.append("        long long End;")
    lines.append("        unsigned int ExpectedCount;")
    lines.append("        long long Expected[16];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round236AsteroidCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        int Values[16];")
    lines.append("        unsigned int ExpectedCount;")
    lines.append("        int Expected[16];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round236DigitsCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        const char* Number;")
    lines.append("        unsigned int K;")
    lines.append("        const char* Expected;")
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round236KeyCase Round236KeyCases[] = {")
    for seed, kind, cell in KEY_CASES:
        lines.append('        {{ {0}ull, {1}u, {2}u, {3}ull }},'.format(
            seed, kind, cell, zobrist_key(kind, cell, seed)))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round236ToggleCase Round236ToggleCases[] = {")
    for name, seed, items in TOGGLE_CASES:
        state = 0
        for kind, cell in items:
            state ^= zobrist_key(kind, cell, seed)
        lines.append('        {{ "{0}", {1}ull, {2}u, {{ {3} }}, {{ {4} }}, {5}ull }},'.format(
            name, seed, len(items),
            emit_array([item[0] for item in items] + [0] * (16 - len(items))),
            emit_array([item[1] for item in items] + [0] * (16 - len(items))),
            state))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round236LiftCase Round236LiftCases[] = {")
    for name, parent, queries in LIFT_CASES:
        depth = build_tree(parent)
        build_ok = 1 if depth is not None else 0
        values = []
        if depth is not None:
            for kind, a, b in queries:
                if kind == 0:
                    result = lca(parent, depth, a, b)
                    values.append(UINT32_NONE if result is None else result)
                elif kind == 1:
                    result = kth(parent, depth, a, b)
                    values.append(UINT32_NONE if result is None else result)
                elif kind == 2:
                    values.append(depth[a])
                else:
                    result = distance(parent, depth, a, b)
                    values.append(SIZE_NONE if result is None else result)
        padded = list(parent) + [0] * (16 - len(parent))
        lines.append('        {{ "{0}", {1}u, {{ {2} }}, {3}, {4}u, {{ {5} }}, {{ {6} }}, {{ {7} }}, {{ {8} }} }},'.format(
            name, len(parent), emit_array(padded), build_ok,
            len(queries) if build_ok else 0,
            emit_array([q[0] for q in queries] + [0] * (12 - len(queries))),
            emit_array([q[1] for q in queries] + [0] * (12 - len(queries))),
            emit_array([q[2] for q in queries] + [0] * (12 - len(queries))),
            emit_u64_array(values + [0] * (12 - len(values)))))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round236MatrixCase Round236MatrixCases[] = {")
    for name, rows, cols, values in MATRIX_CASES:
        expected = set_zeroes(values, rows, cols)
        lines.append('        {{ "{0}", {1}u, {2}u, {{ {3} }}, {{ {4} }} }},'.format(
            name, rows, cols,
            emit_array(values + [0] * (16 - len(values))),
            emit_array(expected + [0] * (16 - len(expected)))))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round236PascalCase Round236PascalCases[] = {")
    for row in PASCAL_ROWS:
        values = pascal_row(row)
        lines.append('        {{ {0}u, {{ {1} }} }},'.format(
            row, emit_array(values + [0] * (9 - len(values)))))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round236IntervalCase Round236IntervalCases[] = {")
    for name, ranges in MERGE_CASES:
        merged = merge_ranges(ranges)
        flat = [value for pair in ranges for value in pair]
        output = [value for pair in merged for value in pair]
        lines.append('        {{ "{0}", {1}u, {{ {2} }}, {3}u, {{ {4} }} }},'.format(
            name, len(ranges), emit_array(flat + [0] * (16 - len(flat))),
            len(merged), emit_array(output + [0] * (16 - len(output)))))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round236InsertCase Round236InsertCases[] = {")
    for name, ranges, (start, end) in INSERT_CASES:
        merged = merge_ranges(ranges + [(start, end)])
        flat = [value for pair in ranges for value in pair]
        output = [value for pair in merged for value in pair]
        lines.append('        {{ "{0}", {1}u, {{ {2} }}, {3}, {4}, {5}u, {{ {6} }} }},'.format(
            name, len(ranges), emit_array(flat + [0] * (16 - len(flat))),
            start, end, len(merged),
            emit_array(output + [0] * (16 - len(output)))))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round236AsteroidCase Round236AsteroidCases[] = {")
    for name, values in ASTEROID_CASES:
        remaining = asteroids(values)
        lines.append('        {{ "{0}", {1}u, {{ {2} }}, {3}u, {{ {4} }} }},'.format(
            name, len(values), emit_array(values + [0] * (16 - len(values))),
            len(remaining), emit_array(remaining + [0] * (16 - len(remaining)))))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round236DigitsCase Round236DigitsCases[] = {")
    for name, number, k in DIGIT_CASES:
        expected = remove_k_digits(number, k)
        lines.append('        {{ "{0}", "{1}", {2}u, "{3}" }},'.format(
            name, number, k, expected))
    lines.append("    };")
    lines.append("}")
    lines.append("")

    with open("tests/Round236Vectors.h", "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines))
    print("已生成 tests/Round236Vectors.h")


if __name__ == "__main__":
    main()
