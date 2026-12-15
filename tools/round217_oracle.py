#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 217 轮独立 oracle：并查集经典题（省份 / 冗余连接 / 连通分量）。

策略
----
用 BFS 而不是并查集做真值：
1. 省份：邻接矩阵直接建无向图，BFS 数连通块；
2. 冗余连接：按输入顺序逐条加入边，加入前先用 BFS 判断两端是否已连通，
   第一条已连通的边即答案；
3. 连通分量：给定节点数与边集，BFS 数块。

生成 tests/Round217Vectors.h，运行方式：
    python tools/round217_oracle.py
"""

from __future__ import annotations

import random
from collections import deque

UNREACHABLE = 0xFFFFFFFFFFFFFFFF

MAX_NODES = 8
MAX_EDGES = 16


# ---------------------------------------------------------------------------
# BFS 真值
# ---------------------------------------------------------------------------

def components(node_count, edges):
    adjacency = [[] for _ in range(node_count)]
    for u, v in edges:
        if 0 <= u < node_count and 0 <= v < node_count:
            adjacency[u].append(v)
            adjacency[v].append(u)
    seen = [False] * node_count
    total = 0
    for start in range(node_count):
        if seen[start]:
            continue
        total += 1
        queue = deque([start])
        seen[start] = True
        while queue:
            node = queue.popleft()
            for neighbour in adjacency[node]:
                if not seen[neighbour]:
                    seen[neighbour] = True
                    queue.append(neighbour)
    return total


def provinces(matrix, count):
    edges = []
    for i in range(count):
        for j in range(i + 1, count):
            if matrix[i * count + j] != 0:
                edges.append((i, j))
    return components(count, edges)


def redundant_index(edges):
    if not edges:
        return None
    maximum = max(max(u, v) for u, v in edges)
    node_count = maximum + 1
    for index, (u, v) in enumerate(edges):
        if u < 0 or v < 0:
            return None
        if components(node_count, edges[:index]) == components(node_count, edges[:index + 1]):
            # 加入这条边没有减少分量数 ⇒ 两端本就连通。
            if u == v or connected(node_count, edges[:index], u, v):
                return index
    return None


def connected(node_count, edges, source, target):
    adjacency = [[] for _ in range(node_count)]
    for u, v in edges:
        adjacency[u].append(v)
        adjacency[v].append(u)
    seen = [False] * node_count
    queue = deque([source])
    seen[source] = True
    while queue:
        node = queue.popleft()
        if node == target:
            return True
        for neighbour in adjacency[node]:
            if not seen[neighbour]:
                seen[neighbour] = True
                queue.append(neighbour)
    return False


# ---------------------------------------------------------------------------
# 模糊对拍
# ---------------------------------------------------------------------------

def fuzz():
    rng = random.Random(217217)
    failures = 0

    for _ in range(250):
        n = rng.randint(0, 6)
        matrix = [0] * (n * n)
        for i in range(n):
            matrix[i * n + i] = 1
            for j in range(i + 1, n):
                value = rng.randint(0, 1)
                matrix[i * n + j] = value
                matrix[j * n + i] = value
        expected = provinces(matrix, n) if n else 0
        if n > 0 and not (1 <= expected <= n):
            failures += 1
        if n == 0 and expected != 0:
            failures += 1

    for _ in range(250):
        node_count = rng.randint(1, 6)
        edge_count = rng.randint(0, 8)
        edges = [(rng.randrange(node_count), rng.randrange(node_count))
                 for _ in range(edge_count)]
        expected = components(node_count, edges)
        if not (1 <= expected <= node_count):
            failures += 1
        index = redundant_index(edges)
        if index is not None:
            if not (0 <= index < edge_count):
                failures += 1
            if components(node_count, edges[:index]) != components(
                    node_count, edges[:index + 1]):
                failures += 1
        # 前面的所有边都不能提前成环。
        for earlier in range(edge_count):
            if index is not None and earlier < index:
                if components(node_count, edges[:earlier]) == components(
                        node_count, edges[:earlier + 1]):
                    u, v = edges[earlier]
                    if u == v or connected(node_count, edges[:earlier], u, v):
                        failures += 1

    return failures


# ---------------------------------------------------------------------------
# 向量
# ---------------------------------------------------------------------------

PROVINCE_CASES = [
    ("single", 1, [1]),
    ("pair-linked", 2, [1, 1, 1, 1]),
    ("pair-separate", 2, [1, 0, 0, 1]),
    ("classic", 3, [1, 1, 0, 1, 1, 0, 0, 0, 1]),
    ("path4", 4, [1, 1, 0, 0, 1, 1, 1, 0, 0, 1, 1, 1, 0, 0, 1, 1]),
    ("complete4", 4, [1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1]),
    ("empty", 0, []),
    ("three-parts", 5, [1, 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0,
                        0, 0, 0, 1, 1, 0, 0, 0, 1, 1]),
]

EDGE_CASES = [
    ("triangle", [(1, 2), (1, 3), (2, 3)]),
    ("two-cycles", [(1, 2), (2, 3), (3, 4), (1, 4), (1, 5)]),
    ("tree-only", [(1, 2), (2, 3)]),
    ("single-edge", [(1, 2)]),
    ("self-loop", [(2, 2)]),
    ("duplicate", [(0, 1), (0, 1)]),
    ("negative", [(-1, 2)]),
    ("disconnected", [(1, 2), (3, 4), (1, 3)]),
    ("star", [(0, 1), (0, 2), (0, 3), (0, 4), (1, 2)]),
]

COMPONENT_CASES = [
    ("no-edges", 5, []),
    ("path3", 3, [(0, 1), (1, 2)]),
    ("isolated", 4, [(0, 1)]),
    ("zero-nodes", 0, []),
    ("complete", 4, [(0, 1), (0, 2), (0, 3), (1, 2), (1, 3), (2, 3)]),
    ("two-parts", 6, [(0, 1), (1, 2), (3, 4)]),
    ("duplicate-edge", 3, [(0, 1), (0, 1), (1, 2)]),
    ("single-node", 1, []),
]


def emit_array(values):
    return ", ".join(str(value) for value in values)


def main():
    failures = fuzz()
    if failures != 0:
        raise SystemExit(f"fuzz 对拍失败 {failures} 项")

    lines = []
    lines.append("// 由 tools/round217_oracle.py 生成，请勿手改。")
    lines.append("// 真值：全部用 BFS 连通块；冗余连接逐条加边前先判断两端是否已连通。")
    lines.append("// 重新生成：python tools/round217_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct Round217ProvinceCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        int Adjacency[64];")
    lines.append("        unsigned long long Expected;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round217EdgeCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int EdgeCount;")
    lines.append("        int Edges[32];")
    lines.append("        unsigned long long Expected;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round217ComponentCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int NodeCount;")
    lines.append("        unsigned int EdgeCount;")
    lines.append("        int Edges[32];")
    lines.append("        unsigned long long Expected;")
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round217ProvinceCase Round217ProvinceCases[] = {")
    for name, count, matrix in PROVINCE_CASES:
        if count > MAX_NODES:
            raise SystemExit(f"{name} 节点过多")
        value = provinces(matrix, count) if count else 0
        padded = [0] * (MAX_NODES * MAX_NODES)
        for i in range(count):
            for j in range(count):
                padded[i * MAX_NODES + j] = matrix[i * count + j]
        lines.append(
            '        {{ "{0}", {1}u, {{ {2} }}, {3}ull }},'.format(
                name, count, emit_array(padded), value))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round217EdgeCase Round217EdgeCases[] = {")
    for name, edges in EDGE_CASES:
        if len(edges) > MAX_EDGES:
            raise SystemExit(f"{name} 边过多")
        flat = [node for edge in edges for node in edge]
        padded = flat + [0] * (MAX_EDGES * 2 - len(flat))
        expected = redundant_index(edges)
        expected_text = "18446744073709551615ull" if expected is None else f"{expected}ull"
        lines.append(
            '        {{ "{0}", {1}u, {{ {2} }}, {3} }},'.format(
                name, len(edges), emit_array(padded), expected_text))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round217ComponentCase Round217ComponentCases[] = {")
    for name, node_count, edges in COMPONENT_CASES:
        if len(edges) > MAX_EDGES:
            raise SystemExit(f"{name} 边过多")
        flat = [node for edge in edges for node in edge]
        padded = flat + [0] * (MAX_EDGES * 2 - len(flat))
        value = components(node_count, edges) if node_count else 0
        lines.append(
            '        {{ "{0}", {1}u, {2}u, {{ {3} }}, {4}ull }},'.format(
                name, node_count, len(edges), emit_array(padded), value))
    lines.append("    };")
    lines.append("}")
    lines.append("")

    with open("tests/Round217Vectors.h", "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines))
    print("fuzz: 0 失败")
    print("已生成 tests/Round217Vectors.h")


if __name__ == "__main__":
    main()
