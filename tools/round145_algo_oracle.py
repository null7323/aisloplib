#!/usr/bin/env python3
"""第 145 轮附加：LyndonFactorization / ContinuedFraction / BitSet2D 独立 oracle。"""
import random
from fractions import Fraction

random.seed(1452027)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round145_algo_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) Lyndon 分解（Duval）
def duval(s):
    n = len(s)
    i = 0
    parts = []
    while i < n:
        j = i + 1
        k = i
        while j < n and s[k] <= s[j]:
            if s[k] < s[j]:
                k = i
            else:
                k += 1
            j += 1
        while i <= k:
            parts.append(s[i:i + (j - k)])
            i += (j - k)
    return parts

emit("    // Lyndon 分解")
emit("    struct LyCase { const char* text; int partCount; const char* parts[8]; };")
emit("    inline constexpr LyCase LyCases[] = {")
TEXTS = ["banana", "abacaba", "aaaa", "cba", "abcdef", "mississippi", "aabaaab"]
for t in TEXTS:
    parts = duval(t)
    assert "".join(parts) == t, (t, parts)
    emit("        {")
    emit(f'            "{t}", {len(parts)}, {{ {", ".join(chr(34)+p+chr(34) for p in parts)} }}')
    emit("        },")
emit("    };")
emit("")

# 2) 连分数
emit("    // 连分数的连分数展开与收敛子")
emit("    struct CfCase { long long num; long long den; int termCount; long long terms[12]; int convCount; long long convNum[12]; long long convDen[12]; };")
emit("    inline constexpr CfCase CfCases[] = {")

def cf_terms(p, q):
    terms = []
    while q != 0:
        a = p // q
        terms.append(a)
        p, q = q, p - a * q
    return terms

def convergents(terms):
    res = []
    h_prev, h_cur = 0, 1
    k_prev, k_cur = 1, 0
    for a in terms:
        h_next = a * h_cur + h_prev
        k_next = a * k_cur + k_prev
        res.append((h_next, k_next))
        h_prev, h_cur = h_cur, h_next
        k_prev, k_cur = k_cur, k_next
    return res

for _ in range(4):
    den = random.randint(1, 500)
    num = random.randint(-1000, 1000)
    if num == 0:
        num = 1
    terms = cf_terms(num, den)
    if len(terms) > 12:
        continue
    convs = convergents(terms)
    emit("        {")
    emit(f"            {num}, {den}, {len(terms)}, {{ {', '.join(str(x) for x in terms)} }},")
    emit(f"            {len(convs)}, {{ {', '.join(str(c[0]) for c in convs)} }}, {{ {', '.join(str(c[1]) for c in convs)} }}")
    emit("        },")
emit("    };")
emit("")

# 3) BitSet2D
emit("    // 二维位图")
emit("    struct B2Op { int kind; int row; int col; int expected; };  // 0=set 1=get 2=count 3=rowcount 4=colcount")
emit("    struct B2Case { int rows; int cols; int opCount; B2Op ops[32]; };")
emit("    inline constexpr B2Case B2Cases[] = {")
for rows, cols in [(8, 8), (16, 4), (5, 16)]:
    grid = set()
    ops = []
    for _ in range(28):
        roll = random.random()
        r = random.randrange(rows)
        c = random.randrange(cols)
        if roll < 0.5:
            grid.add((r, c))
            ops.append((0, r, c, 0))
        elif roll < 0.7:
            ops.append((1, r, c, 1 if (r, c) in grid else 0))
        elif roll < 0.8:
            ops.append((2, 0, 0, len(grid)))
        elif roll < 0.9:
            ops.append((3, r, 0, sum(1 for (rr, _) in grid if rr == r)))
        else:
            ops.append((4, 0, c, sum(1 for (_, cc) in grid if cc == c)))
    emit("        {")
    emit(f"            {rows}, {cols}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round145AlgoVectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round145AlgoVectors.h")
