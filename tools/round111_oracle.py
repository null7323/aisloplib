#!/usr/bin/env python3
"""
第 111 轮独立 oracle：为 5 个新模块生成对拍向量。
真值来源全部是 Python 朴素算法 / 标准库，与 C++ 实现完全独立。
生成 tests/Round111Vectors.h。
"""
import random

random.seed(1112026)

out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round111_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python 朴素算法 / 标准库，与 C++ 实现完全独立。")
emit("// 重新生成：python tools/round111_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) PersistentSegmentTree：初始 n 个值，点更新（每次基于指定版本），
#    每个版本若干区间求和查询。真值用 Python 数组副本朴素求和。
# ---------------------------------------------------------------------------
emit("    // 持久化线段树：版本化点更新 + 区间和")
emit("    struct PstUpdate { int base; int index; long long value; };")
emit("    struct PstQuery { int version; int left; int right; long long expected; };")
emit("    struct PstCase {")
emit("        int n;")
emit("        long long initial[16];")
emit("        int updateCount;")
emit("        PstUpdate updates[24];")
emit("        int queryCount;")
emit("        PstQuery queries[96];")
emit("    };")
emit("    inline constexpr PstCase PstCases[] = {")

pst_cases = []
for case_i in range(4):
    n = random.randint(5, 12)
    initial = [random.randint(-50, 50) for _ in range(n)]
    versions = [initial[:]]  # version 0
    updates = []
    queries = []
    for _ in range(16):
        base = random.randrange(len(versions))
        idx = random.randrange(n)
        val = random.randint(-100, 100)
        new = versions[base][:]
        new[idx] = val
        versions.append(new)
        updates.append((base, idx, val))
    for _ in range(60):
        v = random.randrange(len(versions))
        l = random.randrange(n)
        r = random.randrange(l, n)  # 闭区间
        expected = sum(versions[v][l:r + 1])
        queries.append((v, l, r, expected))
    pst_cases.append((n, initial, updates, queries))

    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(x) for x in initial)} }},")
    emit(f"            {len(updates)}, {{")
    for b, i, val in updates:
        emit(f"                {{ {b}, {i}, {val}LL }},")
    emit("            },")
    emit(f"            {len(queries)}, {{")
    for v, l, r, e in queries:
        emit(f"                {{ {v}, {l}, {r}, {e}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) SqrtDecomposition：区间加 + 区间和。真值用 Python 数组暴力。
# ---------------------------------------------------------------------------
emit("    // 平方根分解：区间加 + 区间和")
emit("    struct SqrtOp { int kind; int left; int right; long long value; };  // kind 0=add 1=sum")
emit("    struct SqrtCase {")
emit("        int n;")
emit("        long long initial[16];")
emit("        int opCount;")
emit("        SqrtOp ops[80];")
emit("        long long results[80];  // 仅 sum 操作的结果")
emit("    };")
emit("    inline constexpr SqrtCase SqrtCases[] = {")

sqrt_data = []
for case_i in range(4):
    n = random.randint(5, 12)
    initial = [random.randint(-30, 30) for _ in range(n)]
    arr = initial[:]
    ops = []
    results = []
    for _ in range(48):
        l = random.randrange(n)
        r = random.randrange(l, n)
        if random.random() < 0.5:
            val = random.randint(-20, 20)
            ops.append((0, l, r, val))
            for i in range(l, r + 1):
                arr[i] += val
        else:
            s = sum(arr[l:r + 1])
            ops.append((1, l, r, 0))
            results.append(s)
    sqrt_data.append((n, initial, ops, results))

    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(x) for x in initial)} }},")
    emit(f"            {len(ops)}, {{")
    for k, l, r, val in ops:
        emit(f"                {{ {k}, {l}, {r}, {val}LL }},")
    emit("            },")
    emit(f"            {{ {', '.join(str(x) + 'LL' for x in results)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) CartesianTree：柱状图最大矩形。真值用 Python 单调栈。
# ---------------------------------------------------------------------------
emit("    // 笛卡尔树：柱状图最大矩形")
emit("    struct CartCase {")
emit("        int n;")
emit("        int heights[16];")
emit("        long long expectedArea;")
emit("        int expectedLeft;")
emit("        int expectedRight;  // 闭区间")
emit("    };")
emit("    inline constexpr CartCase CartCases[] = {")

cart_data = []
for case_i in range(10):
    n = random.randint(1, 14)
    heights = [random.randint(0, 20) for _ in range(n)]
    best_area, best_l, best_r = 0, 0, -1
    stack = []
    for i, h in enumerate(heights + [0]):
        start = i
        while stack and stack[-1][1] > h:
            pos, height = stack.pop()
            start = pos
            area = height * (i - pos)
            if area > best_area:
                best_area, best_l, best_r = area, pos, i - 1
        stack.append((start, h))
    if best_r < 0:
        best_l, best_r = 0, 0
    cart_data.append((n, heights, best_area, best_l, best_r))
    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(x) for x in heights)} }}, {best_area}LL, {best_l}, {best_r}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) BerlekampMassey：给定输出序列，返回最短线性递推系数 C（C[0]=1，
#    s[n] = -sum_{i=1}^{L} C[i]*s[n-i]），并预测第 m 项。真值用 Python 独立 BM。
# ---------------------------------------------------------------------------
emit("    // Berlekamp-Massey：最短线性递推")
emit("    struct BmCase {")
emit("        int seqLen;")
emit("        long long seq[24];")
emit("        int expectedComplexity;")
emit("        long long expectedC[24];  // 长度 = complexity+1，C[0]=1")
emit("        int predictIndex;")
emit("        long long expectedPredict;")
emit("    };")
emit("    inline constexpr BmCase BmCases[] = {")

def bm_mod(s, mod):
    C = [1]; B = [1]
    L = 0; m = 1; b = 1
    for n in range(len(s)):
        d = s[n] % mod
        for i in range(1, L + 1):
            if i < len(C):
                d = (d + C[i] * s[n - i]) % mod
        if d == 0:
            m += 1
        elif 2 * L <= n:
            T = C[:]
            coef = (d * pow(b, mod - 2, mod)) % mod
            if len(C) < len(B) + m:
                C += [0] * (len(B) + m - len(C))
            for i in range(len(B)):
                C[i + m] = (C[i + m] - coef * B[i]) % mod
            L = n + 1 - L
            B = T
            b = d
            m = 1
        else:
            coef = (d * pow(b, mod - 2, mod)) % mod
            if len(C) < len(B) + m:
                C += [0] * (len(B) + m - len(C))
            for i in range(len(B)):
                C[i + m] = (C[i + m] - coef * B[i]) % mod
            m += 1
    return C[:L + 1]

MOD = 1000000007
bm_data = []
for case_i in range(8):
    L = random.randint(1, 4)
    a = [random.randint(-3, 3) for _ in range(L)]
    # 序列在模域上生成，避免整数溢出
    seq = [random.randint(1, 9) for _ in range(L)]
    for n in range(L, 24):
        v = sum(a[i - 1] * seq[n - i] for i in range(1, L + 1)) % MOD
        seq.append(v)
    # 独立 BM 在模域求最短递推，系数与复杂度都取自它
    Cbm = bm_mod(seq, MOD)
    complexity = len(Cbm) - 1
    predictIndex = random.randint(24, 30)
    # 用 BM 得到的 C 在模域预测第 predictIndex 项
    full = seq[:]
    for n in range(len(full), predictIndex + 1):
        v = (-sum(Cbm[i] * full[n - i] for i in range(1, len(Cbm)))) % MOD
        full.append(v)
    expectedPredict = full[predictIndex] % MOD
    bm_data.append((seq, complexity, Cbm, predictIndex, expectedPredict))
    emit("        {")
    emit(f"            {len(seq)}, {{ {', '.join(str(x) for x in seq)} }},")
    emit(f"            {complexity}, {{ {', '.join(str(x) for x in Cbm)} }},")
    emit(f"            {predictIndex}, {expectedPredict}LL")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 5) LinkedHashMap：插入顺序保序。真值用 Python dict（插入顺序）。
# ---------------------------------------------------------------------------
emit("    // 保序哈希表：删除后重插顺序")
emit("    struct LhmOp { int kind; int key; int value; };  // 0=put 1=remove")
emit("    struct LhmCase {")
emit("        int opCount;")
emit("        LhmOp ops[40];")
emit("        int finalCount;")
emit("        int finalKeys[40];")
emit("        int finalValues[40];")
emit("    };")
emit("    inline constexpr LhmCase LhmCases[] = {")

lhm_data = []
for case_i in range(6):
    d = {}
    ops = []
    for _ in range(28):
        key = random.randrange(12)
        if random.random() < 0.3:
            ops.append((1, key, 0))
            d.pop(key, None)
        else:
            val = random.randint(0, 999)
            ops.append((0, key, val))
            d[key] = val
    final_keys = list(d.keys())
    final_values = [d[k] for k in final_keys]
    lhm_data.append((ops, final_keys, final_values))
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for k, key, val in ops:
        emit(f"                {{ {k}, {key}, {val} }},")
    emit("            },")
    emit(f"            {len(final_keys)}, {{ {', '.join(str(x) for x in final_keys)} }},")
    emit(f"            {{ {', '.join(str(x) + 'LL' for x in final_values)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")

with open("tests/Round111Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

print("Generated tests/Round111Vectors.h")
print(f"PST={len(pst_cases)} sqrt={len(sqrt_data)} cart={len(cart_data)} "
      f"bm={len(bm_data)} lhm={len(lhm_data)}")
