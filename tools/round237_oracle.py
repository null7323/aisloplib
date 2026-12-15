#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 237 轮独立 oracle：树链剖分 / 滑动窗口 / 博弈。

策略
----
1. 树链剖分：用父指针 + 深度求出树上路径经过的节点列表（逐节点爬升），
   子树用 children 列表 DFS 累加；更新直接改值数组。与 C++ 的重链 + Fenwick
   是两套完全不同的实现。
2. 滑动窗口：穷举所有子串 / 所有窗口，长度 <= 12，直接暴力。
3. 博弈：Nim 用异或定义；石子游戏用区间递归（带记忆化）。

生成 tests/Round237Vectors.h，运行方式：
    python tools/round237_oracle.py
"""

from __future__ import annotations

MAX_NODES = 16
MAX_OPS = 16
UINT32_NONE = 0xFFFFFFFF
SIZE_NONE = 0xFFFFFFFFFFFFFFFF


# ---------------------------------------------------------------------------
# 树链剖分真值
# ---------------------------------------------------------------------------

def tree_info(parent):
    n = len(parent)
    if n == 0:
        return None
    for value in parent:
        if value < 0 or value >= n:
            return None
    depth = [None] * n
    root = [None] * n
    for start in range(n):
        if depth[start] is not None:
            continue
        path = []
        node = start
        while depth[node] is None:
            if node in path:
                return None
            path.append(node)
            if parent[node] == node:
                break
            node = parent[node]
        top = node if depth[node] is None else root[node]
        for item in reversed(path):
            if parent[item] == item:
                depth[item] = 0
                root[item] = item
            else:
                depth[item] = depth[parent[item]] + 1
                root[item] = root[parent[item]]
    return depth, root


def path_nodes(parent, depth, values, a, b, root):
    if root[a] != root[b]:
        return None
    nodes = []
    x, y = a, b
    while depth[x] > depth[y]:
        nodes.append(x)
        x = parent[x]
    while depth[y] > depth[x]:
        nodes.append(y)
        y = parent[y]
    while x != y:
        nodes.append(x)
        nodes.append(y)
        x = parent[x]
        y = parent[y]
    nodes.append(x)
    return nodes


def subtree_nodes(children, root_node):
    stack = [root_node]
    result = []
    while stack:
        node = stack.pop()
        result.append(node)
        stack.extend(children[node])
    return result


def hld_simulate(parent, weights, ops):
    info = tree_info(parent)
    if info is None:
        return False, []
    depth, root = info
    values = list(weights)
    children = [[] for _ in range(len(parent))]
    for node in range(len(parent)):
        if parent[node] != node:
            children[parent[node]].append(node)
    results = []
    for kind, a, b in ops:
        if kind == 0:
            values[a] += b
            results.append((0, 1))
        elif kind == 1:
            results.append((sum(values[i] for i in subtree_nodes(children, a)), 1))
        else:
            nodes = path_nodes(parent, depth, values, a, b, root)
            if nodes is None:
                results.append((0, 0))
            else:
                results.append((sum(values[i] for i in nodes), 1))
    return True, results


# ---------------------------------------------------------------------------
# 滑动窗口真值
# ---------------------------------------------------------------------------

def longest_unique(text):
    best = 0
    for i in range(len(text)):
        seen = set()
        for j in range(i, len(text)):
            if text[j] in seen:
                break
            seen.add(text[j])
            best = max(best, j - i + 1)
    return best


def contains_permutation(text, pattern):
    if not pattern:
        return True
    target = sorted(pattern)
    for i in range(len(text) - len(pattern) + 1):
        if sorted(text[i:i + len(pattern)]) == target:
            return True
    return False


def longest_ones(bits, k):
    best = 0
    for i in range(len(bits)):
        zeros = 0
        for j in range(i, len(bits)):
            if bits[j] == 0:
                zeros += 1
                if zeros > k:
                    break
            best = max(best, j - i + 1)
    return best


# ---------------------------------------------------------------------------
# 博弈真值
# ---------------------------------------------------------------------------

def nim_wins(piles):
    if not piles:
        return False
    value = 0
    for pile in piles:
        value ^= pile
    return value != 0


def stone_wins(piles):
    memo = {}

    def best(left, right):
        if left == right:
            return piles[left]
        key = (left, right)
        if key in memo:
            return memo[key]
        take_left = piles[left] - best(left + 1, right)
        take_right = piles[right] - best(left, right - 1)
        memo[key] = max(take_left, take_right)
        return memo[key]

    return best(0, len(piles) - 1) >= 0


# ---------------------------------------------------------------------------
# 向量
# ---------------------------------------------------------------------------

HLD_CASES = [
    ("chain", [0, 0, 1, 2, 3], [1, 2, 3, 4, 5], [
        (1, 2, 0), (2, 0, 4), (2, 1, 3), (0, 2, 10), (2, 0, 4), (1, 2, 0),
    ]),
    ("star", [0, 0, 0, 0], [5, 1, 2, 3], [
        (2, 1, 2), (0, 1, 7), (2, 1, 3), (1, 0, 0),
    ]),
    ("deep", [0, 0, 1, 1, 2, 3, 3, 5, 2], [1, -2, 3, -4, 5, -6, 7, -8, 9], [
        (2, 4, 5), (2, 7, 8), (0, 5, 100), (2, 4, 6), (1, 3, 0),
        (2, 8, 8), (1, 8, 0), (2, 0, 8),
    ]),
    ("two-trees", [0, 0, 2, 2], [1, 2, 3, 4], [
        (2, 0, 1), (2, 2, 3), (2, 0, 2), (1, 2, 0),
    ]),
    ("single", [0], [42], [(1, 0, 0), (0, 0, -2), (2, 0, 0)]),
    ("cycle", [1, 2, 0], [1, 2, 3], []),
    ("out-of-range", [0, 9], [1, 2], []),
    ("empty", [], [], []),
]

UNIQUE_CASES = [
    ("classic", "abcabcbb"),
    ("repeat", "bbbbb"),
    ("mixed", "pwwkew"),
    ("empty", ""),
    ("single", "z"),
    ("all", "abcdef"),
    ("space", "a b c"),
    ("bytes", "aAaA"),
]

PERM_CASES = [
    ("classic", "eidbaooo", "ab"),
    ("no", "eidboaoo", "ab"),
    ("same", "ab", "ab"),
    ("shorter", "a", "ab"),
    ("empty-pattern", "abc", ""),
    ("empty-text", "", "a"),
    ("dup", "aabbcc", "abc"),
    ("exact-tail", "xxbca", "abc"),
]

ONES_CASES = [
    ("classic", [1, 1, 1, 0, 0, 0, 1, 1, 1, 1, 0], 2),
    ("none", [1, 0, 1, 0, 1], 0),
    ("all", [0, 0, 0], 3),
    ("empty", [], 2),
    ("k-large", [1, 0, 1, 0, 1], 10),
    ("edge", [0, 1], 1),
]

NIM_CASES = [
    ("classic", [1, 2, 3]),
    ("win", [1, 1]),
    ("single", [7]),
    ("zero-pile", [0, 0]),
    ("empty", []),
    ("big", [1, 2, 4, 8, 16]),
    ("mixed", [3, 3, 5]),
]

STONE_CASES = [
    ("classic", [5, 3, 4, 5]),
    ("two", [2, 1]),
    ("negative", [-1, -2, -3, -4]),
    ("equal", [1, 1, 1, 1]),
    ("zero", [0, 0]),
    ("six", [3, 9, 1, 2, 8, 4]),
    ("empty", []),
    ("odd", [1, 2, 3]),
]


def emit_array(values):
    return ", ".join(str(value) for value in values)


def main():
    lines = []
    lines.append("// 由 tools/round237_oracle.py 生成，请勿手改。")
    lines.append("// 真值：逐节点路径爬升 / 子树 DFS / 暴力窗口 / Nim 异或 / 区间递归。")
    lines.append("// 重新生成：python tools/round237_oracle.py")
    lines.append("#pragma once")
    lines.append("")
    lines.append("namespace ASL::Test")
    lines.append("{")
    lines.append("    struct Round237HldCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        unsigned int Parent[16];")
    lines.append("        long long Weights[16];")
    lines.append("        int BuildOk;")
    lines.append("        unsigned int OpCount;")
    lines.append("        int OpType[16];")
    lines.append("        unsigned int OpA[16];")
    lines.append("        long long OpB[16];")
    lines.append("        long long Expected[16];")
    lines.append("        int ExpectedOk[16];")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round237TextCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        const char* Text;")
    lines.append("        unsigned long long Expected;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round237PermCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        const char* Text;")
    lines.append("        const char* Pattern;")
    lines.append("        int Expected;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round237OnesCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        int Bits[16];")
    lines.append("        unsigned int K;")
    lines.append("        unsigned long long Expected;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round237NimCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        unsigned long long Piles[16];")
    lines.append("        int Expected;")
    lines.append("    };")
    lines.append("")
    lines.append("    struct Round237StoneCase final")
    lines.append("    {")
    lines.append("        const char* Name;")
    lines.append("        unsigned int Count;")
    lines.append("        long long Piles[16];")
    lines.append("        int Expected;")
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round237HldCase Round237HldCases[] = {")
    for name, parent, weights, ops in HLD_CASES:
        build_ok, results = hld_simulate(parent, weights, ops)
        op_type = [op[0] for op in ops]
        op_a = [op[1] for op in ops]
        op_b = [op[2] for op in ops]
        expected = [item[0] for item in results]
        expected_ok = [item[1] for item in results]
        lines.append(
            '        {{ "{0}", {1}u, {{ {2} }}, {{ {3} }}, {4}, {5}u, {{ {6} }}, {{ {7} }}, {{ {8} }}, {{ {9} }}, {{ {10} }} }},'.format(
                name, len(parent),
                emit_array(list(parent) + [0] * (MAX_NODES - len(parent))),
                emit_array(list(weights) + [0] * (MAX_NODES - len(weights))),
                1 if build_ok else 0,
                len(ops) if build_ok else 0,
                emit_array(op_type + [0] * (MAX_OPS - len(op_type))),
                emit_array(op_a + [0] * (MAX_OPS - len(op_a))),
                emit_array(op_b + [0] * (MAX_OPS - len(op_b))),
                emit_array(expected + [0] * (MAX_OPS - len(expected))),
                emit_array(expected_ok + [0] * (MAX_OPS - len(expected_ok)))))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round237TextCase Round237UniqueCases[] = {")
    for name, text in UNIQUE_CASES:
        lines.append('        {{ "{0}", "{1}", {2}ull }},'.format(
            name, text, longest_unique(text)))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round237PermCase Round237PermCases[] = {")
    for name, text, pattern in PERM_CASES:
        lines.append('        {{ "{0}", "{1}", "{2}", {3} }},'.format(
            name, text, pattern, 1 if contains_permutation(text, pattern) else 0))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round237OnesCase Round237OnesCases[] = {")
    for name, bits, k in ONES_CASES:
        lines.append('        {{ "{0}", {1}u, {{ {2} }}, {3}u, {4}ull }},'.format(
            name, len(bits),
            emit_array(bits + [0] * (16 - len(bits))), k, longest_ones(bits, k)))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round237NimCase Round237NimCases[] = {")
    for name, piles in NIM_CASES:
        lines.append('        {{ "{0}", {1}u, {{ {2} }}, {3} }},'.format(
            name, len(piles),
            emit_array(piles + [0] * (16 - len(piles))),
            1 if nim_wins(piles) else 0))
    lines.append("    };")
    lines.append("")

    lines.append("    inline constexpr Round237StoneCase Round237StoneCases[] = {")
    for name, piles in STONE_CASES:
        value = 1 if (piles and len(piles) % 2 == 0 and stone_wins(piles)) else 0
        lines.append('        {{ "{0}", {1}u, {{ {2} }}, {3} }},'.format(
            name, len(piles),
            emit_array(piles + [0] * (16 - len(piles))), value))
    lines.append("    };")
    lines.append("}")
    lines.append("")

    with open("tests/Round237Vectors.h", "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines))
    print("已生成 tests/Round237Vectors.h")


if __name__ == "__main__":
    main()
