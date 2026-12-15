#!/usr/bin/env python3
"""
第 113 轮独立 oracle：为 4 个新模块生成对拍向量。
真值来源全部是 Python 朴素算法。
生成 tests/Round113Vectors.h。
"""
import random

random.seed(1132026)

out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round113_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python 朴素算法，与 C++ 实现完全独立。")
emit("// 重新生成：python tools/round113_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

NEG = -10**18

# ---------------------------------------------------------------------------
# 1) LiChaoTree：插入直线 y=kx+b，查询离散点集上各点的最大值。
#    真值：Python 对所有直线在每点暴力求 max。
# ---------------------------------------------------------------------------
emit("    // 李超树：插入直线 + 单点最大值")
emit("    struct LcLine { int k; int b; };")
emit("    struct LcPoint { int x; long long expected; };")
emit("    struct LcCase {")
emit("        int xCount;")
emit("        int xs[16];")
emit("        int lineCount;")
emit("        LcLine lines[16];")
emit("        int pointCount;")
emit("        LcPoint points[48];")
emit("    };")
emit("    inline constexpr LcCase LcCases[] = {")

for case_i in range(4):
    xcount = random.randint(3, 8)
    xs = sorted(random.sample(range(-10, 11), xcount))
    linecount = random.randint(1, 8)
    lines = [(random.randint(-10, 10), random.randint(-30, 30)) for _ in range(linecount)]
    points = []
    for _ in range(20):
        x = random.choice(xs)
        best = max(k * x + b for k, b in lines)
        points.append((x, best))
    emit("        {")
    emit(f"            {xcount}, {{ {', '.join(str(x) for x in xs)} }},")
    emit(f"            {linecount}, {{ {', '.join('{ %d, %d }' % (k, b) for k, b in lines)} }},")
    emit(f"            {len(points)}, {{ {', '.join('{ %d, %dLL }' % (x, e) for x, e in points)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) RollingHash：子串哈希相等判断 + 最长公共前缀。
#    真值：Python 直接比较子串。
# ---------------------------------------------------------------------------
emit("    // 多项式滚动哈希：子串相等 + 最长公共前缀")
emit("    struct RhCompare { int s1; int l1; int s2; int l2; int equal; };")
emit("    struct RhLcp { int s1; int s2; int expected; };")
emit("    struct RhCase {")
emit("        const char* text;")
emit("        int compareCount;")
emit("        RhCompare compares[40];")
emit("        int lcpCount;")
emit("        RhLcp lcps[40];")
emit("    };")
emit("    inline constexpr RhCase RhCases[] = {")

for case_i in range(5):
    n = random.randint(6, 20)
    text = "".join(random.choice("abc") for _ in range(n))
    compares = []
    for _ in range(16):
        l1 = random.randint(1, 4)
        s1 = random.randint(0, n - l1)
        l2 = random.randint(1, 4)
        s2 = random.randint(0, n - l2)
        eq = 1 if text[s1:s1 + l1] == text[s2:s2 + l2] else 0
        compares.append((s1, l1, s2, l2, eq))
    lcps = []
    for _ in range(16):
        s1 = random.randint(0, n - 1)
        s2 = random.randint(0, n - 1)
        # 最长公共前缀长度
        limit = min(n - s1, n - s2)
        p = 0
        while p < limit and text[s1 + p] == text[s2 + p]:
            p += 1
        lcps.append((s1, s2, p))
    emit("        {")
    emit(f'            "{text}",')
    emit(f"            {len(compares)}, {{ {', '.join('{ %d, %d, %d, %d, %d }' % c for c in compares)} }},")
    emit(f"            {len(lcps)}, {{ {', '.join('{ %d, %d, %d }' % c for c in lcps)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) MoAlgorithm：离线区间"不同元素个数"查询。
#    真值：Python 对每个查询用 set 计数。
# ---------------------------------------------------------------------------
emit("    // 莫队：区间不同元素个数")
emit("    struct MoQuery { int left; int right; int expected; };  // 闭区间")
emit("    struct MoCase {")
emit("        int n;")
emit("        int values[40];")
emit("        int queryCount;")
emit("        MoQuery queries[48];")
emit("    };")
emit("    inline constexpr MoCase MoCases[] = {")

for case_i in range(3):
    n = random.randint(10, 30)
    values = [random.randint(0, 8) for _ in range(n)]
    queries = []
    for _ in range(30):
        l = random.randrange(n)
        r = random.randrange(l, n)
        expected = len(set(values[l:r + 1]))
        queries.append((l, r, expected))
    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(x) for x in values)} }},")
    emit(f"            {len(queries)}, {{ {', '.join('{ %d, %d, %d }' % q for q in queries)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) BinaryTrie：插入非负整数，查询与给定值异或的最大值。
#    真值：Python 暴力枚举所有已插入的数。
# ---------------------------------------------------------------------------
emit("    // 二进制字典树：最大异或查询")
emit("    struct TrieOp { int kind; int value; };  // 0=insert 1=query(x) 返回 max(x^yi)")
emit("    struct TrieCase {")
emit("        int opCount;")
emit("        TrieOp ops[48];")
emit("        long long results[48];")
emit("    };")
emit("    inline constexpr TrieCase TrieCases[] = {")

for case_i in range(4):
    ops = []
    results = []
    inserted = []
    for _ in range(40):
        if random.random() < 0.5:
            v = random.randint(0, 255)
            inserted.append(v)
            ops.append((0, v))
        else:
            x = random.randint(0, 255)
            best = max(x ^ y for y in inserted) if inserted else -1
            ops.append((1, x))
            results.append(best)
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d }' % o for o in ops)} }},")
    emit(f"            {{ {', '.join(str(r) + 'LL' for r in results)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")

with open("tests/Round113Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

print("Generated tests/Round113Vectors.h")
