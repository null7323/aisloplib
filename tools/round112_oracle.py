#!/usr/bin/env python3
"""
第 112 轮独立 oracle：为 5 个新模块生成对拍向量。
真值来源全部是 Python 朴素算法 / 标准库。
生成 tests/Round112Vectors.h。
"""
import random

random.seed(1122026)

out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round112_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python 朴素算法 / 标准库，与 C++ 实现完全独立。")
emit("// 重新生成：python tools/round112_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) PersistentUnionFind：版本化 Union，历史版本查连通性。
#    真值：Python 保存每版 parent 数组副本，find 朴素实现。
# ---------------------------------------------------------------------------
emit("    // 可持久化并查集")
emit("    struct PufUnion { int base; int a; int b; };")
emit("    struct PufQuery { int version; int a; int b; int connected; };")
emit("    struct PufCase {")
emit("        int n;")
emit("        int unionCount;")
emit("        PufUnion unions[24];")
emit("        int queryCount;")
emit("        PufQuery queries[96];")
emit("    };")
emit("    inline constexpr PufCase PufCases[] = {")

def puf_find(parent, x):
    while parent[x] != x:
        x = parent[x]
    return x

puf_cases = []
for case_i in range(4):
    n = random.randint(5, 10)
    versions = [list(range(n))]  # version 0
    unions = []
    queries = []
    for _ in range(14):
        base = random.randrange(len(versions))
        a = random.randrange(n)
        b = random.randrange(n)
        new = versions[base][:]
        ra, rb = puf_find(new, a), puf_find(new, b)
        if ra != rb:
            new[ra] = rb
        versions.append(new)
        unions.append((base, a, b))
    for _ in range(60):
        v = random.randrange(len(versions))
        a = random.randrange(n)
        b = random.randrange(n)
        connected = 1 if puf_find(versions[v], a) == puf_find(versions[v], b) else 0
        queries.append((v, a, b, connected))
    puf_cases.append((n, unions, queries))
    emit("        {")
    emit(f"            {n}, {len(unions)}, {{")
    for base, a, b in unions:
        emit(f"                {{ {base}, {a}, {b} }},")
    emit("            },")
    emit(f"            {len(queries)}, {{")
    for v, a, b, c in queries:
        emit(f"                {{ {v}, {a}, {b}, {c} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) WaveletMatrix：序列上的区间第 k 小（1 基 k）与区间值计数。
#    真值：Python 直接排序 / 计数。
# ---------------------------------------------------------------------------
emit("    // 小波矩阵：区间第 k 小 + 区间≤值计数")
emit("    struct WmCase {")
emit("        int n;")
emit("        int values[32];")
emit("        int maxValue;")
emit("        int queryCount;")
emit("        int queryLeft[96];")
emit("        int queryRight[96];   // 闭区间")
emit("        int queryK[96];")
emit("        int queryKth[96];")
emit("        int queryValue[96];   // ≤ 计数的阈值")
emit("        int queryLessEqual[96];")
emit("    };")
emit("    inline constexpr WmCase WmCases[] = {")

wm_case_count = 0
for case_i in range(4):
    n = random.randint(8, 20)
    values = [random.randint(0, 63) for _ in range(n)]
    max_value = max(values) if values else 0
    lq, rq, kq, kth, vq, leq = [], [], [], [], [], []
    for _ in range(60):
        l = random.randrange(n)
        r = random.randrange(l, n)
        seg = sorted(values[l:r + 1])
        k = random.randint(1, len(seg))
        lq.append(l); rq.append(r); kq.append(k); kth.append(seg[k - 1])
        threshold = random.randint(-1, max_value + 1)
        vq.append(threshold)
        leq.append(sum(1 for x in values[l:r + 1] if x <= threshold))
    wm_case_count += 1
    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(x) for x in values)} }}, {max_value},")
    emit(f"            {len(lq)}, {{ {', '.join(str(x) for x in lq)} }},")
    emit(f"            {{ {', '.join(str(x) for x in rq)} }},")
    emit(f"            {{ {', '.join(str(x) for x in kq)} }},")
    emit(f"            {{ {', '.join(str(x) for x in kth)} }},")
    emit(f"            {{ {', '.join(str(x) for x in vq)} }},")
    emit(f"            {{ {', '.join(str(x) for x in leq)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) SparseTable2D：子矩阵最小值。真值：Python 暴力 min。
# ---------------------------------------------------------------------------
emit("    // 二维稀疏表：子矩阵最小值")
emit("    struct St2Case {")
emit("        int rows;")
emit("        int cols;")
emit("        int data[8][8];")
emit("        int queryCount;")
emit("        int r1[48], c1[48], r2[48], c2[48];  // 闭区间")
emit("        int expected[48];")
emit("    };")
emit("    inline constexpr St2Case St2Cases[] = {")

st2_cases = []
for case_i in range(3):
    rows = random.randint(2, 6)
    cols = random.randint(2, 6)
    data = [[random.randint(-50, 50) for _ in range(cols)] for _ in range(rows)]
    queries = []
    for _ in range(30):
        r1 = random.randrange(rows)
        r2 = random.randrange(r1, rows)
        c1 = random.randrange(cols)
        c2 = random.randrange(c1, cols)
        expected = min(data[r][c] for r in range(r1, r2 + 1) for c in range(c1, c2 + 1))
        queries.append((r1, c1, r2, c2, expected))
    st2_cases.append((rows, cols, data, queries))
    emit("        {")
    emit(f"            {rows}, {cols}, {{")
    for row in data:
        emit("                { " + ", ".join(str(x) for x in row) + " },")
    emit("            },")
    emit(f"            {len(queries)}, {{ {', '.join(str(q[0]) for q in queries)} }},")
    emit(f"            {{ {', '.join(str(q[1]) for q in queries)} }},")
    emit(f"            {{ {', '.join(str(q[2]) for q in queries)} }},")
    emit(f"            {{ {', '.join(str(q[3]) for q in queries)} }},")
    emit(f"            {{ {', '.join(str(q[4]) for q in queries)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) Fenwick2D：点加 + 子矩阵和。真值：Python 暴力。
# ---------------------------------------------------------------------------
emit("    // 二维树状数组：点加 + 子矩阵和（闭区间）")
emit("    struct Fw2Op { int kind; int r1; int c1; int r2; int c2; long long value; };")
emit("    struct Fw2Case {")
emit("        int rows;")
emit("        int cols;")
emit("        int opCount;")
emit("        Fw2Op ops[64];")
emit("        long long results[64];")
emit("    };")
emit("    inline constexpr Fw2Case Fw2Cases[] = {")

fw2_cases = []
for case_i in range(3):
    rows = random.randint(2, 6)
    cols = random.randint(2, 6)
    grid = [[0] * cols for _ in range(rows)]
    ops = []
    results = []
    for _ in range(48):
        if random.random() < 0.5:
            r = random.randrange(rows)
            c = random.randrange(cols)
            val = random.randint(-20, 20)
            grid[r][c] += val
            ops.append((0, r, c, r, c, val))
        else:
            a = random.randrange(rows); b = random.randrange(rows)
            u = random.randrange(cols); v = random.randrange(cols)
            rlo, rhi = min(a, b), max(a, b)
            clo, chi = min(u, v), max(u, v)
            s = sum(grid[r][c] for r in range(rlo, rhi + 1) for c in range(clo, chi + 1))
            ops.append((1, rlo, clo, rhi, chi, 0))
            results.append(s)
    fw2_cases.append((rows, cols, ops, results))
    emit("        {")
    emit(f"            {rows}, {cols}, {len(ops)}, {{")
    for k, r1, c1, r2, c2, v in ops:
        emit(f"                {{ {k}, {r1}, {c1}, {r2}, {c2}, {v}LL }},")
    emit("            },")
    emit(f"            {{ {', '.join(str(x) + 'LL' for x in results)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 5) Eertree（回文树）：不同回文子串个数 + 每个不同回文的出现次数。
#    真值：Python 暴力枚举所有子串，判断回文。
# ---------------------------------------------------------------------------
emit("    // 回文树：不同回文子串计数")
emit("    struct EertreeCase {")
emit("        const char* text;")
emit("        int distinctCount;")
emit("        int totalOccurrences;  // 所有不同回文串出现次数之和")
emit("        int maxLength;         // 最长回文子串长度")
emit("    };")
emit("    inline constexpr EertreeCase EertreeCases[] = {")

eertree_strings = ["a", "aa", "ab", "aba", "abba", "abcba", "aaaa", "abacaba",
                   "aabb", "racecar", "level", "xxyyxx", "abababa", "topcoder",
                   "z", "aabbaa"]
# 再加几组随机串
for _ in range(6):
    length = random.randint(1, 10)
    eertree_strings.append("".join(random.choice("abc") for _ in range(length)))

eertree_data = []
for text in eertree_strings:
    n = len(text)
    distinct = {}
    for i in range(n):
        for j in range(i + 1, n + 1):
            sub = text[i:j]
            if sub == sub[::-1]:
                distinct[sub] = distinct.get(sub, 0) + 1
    distinct_count = len(distinct)
    total_occ = sum(distinct.values())
    max_len = max((len(k) for k in distinct), default=0)
    eertree_data.append((text, distinct_count, total_occ, max_len))
    emit(f'        {{ "{text}", {distinct_count}, {total_occ}, {max_len} }},')
emit("    };")
emit("")

emit("}  // namespace ASL::Test")

with open("tests/Round112Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

print("Generated tests/Round112Vectors.h")
print(f"PUF={len(puf_cases)} WM={wm_case_count} ST2={len(st2_cases)} "
      f"FW2={len(fw2_cases)} EERTREE={len(eertree_data)}")
