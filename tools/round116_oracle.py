#!/usr/bin/env python3
"""第 116 轮独立 oracle：RobinHoodHash / IntervalUnion / DisjointSparseTable。"""
import random

random.seed(1162026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round116_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python dict / 集合 / 暴力 min，与 C++ 实现完全独立。")
emit("// 重新生成：python tools/round116_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) RobinHoodHash：put/get/remove/contains，逐操作记录结果。
# ---------------------------------------------------------------------------
emit("    // 罗宾汉开放地址哈希")
emit("    struct RhhOp { int kind; int key; int value; int hasResult; int result; };")
emit("    struct RhhCase { int opCount; RhhOp ops[48]; };")
emit("    inline constexpr RhhCase RhhCases[] = {")

for case_i in range(4):
    d = {}
    ops = []
    for _ in range(40):
        roll = random.random()
        key = random.randrange(20)
        if roll < 0.5:
            val = random.randint(0, 999)
            is_new = 1 if key not in d else 0
            d[key] = val
            ops.append((0, key, val, 1, is_new))
        elif roll < 0.7:
            existed = 1 if key in d else 0
            d.pop(key, None)
            ops.append((1, key, 0, 1, existed))
        elif roll < 0.85:
            # get：存在返回值，不存在返回 -1（值域 0..999，-1 可安全作哨兵）
            val = d.get(key, -1)
            ops.append((2, key, 0, 1, val))
        else:
            has = 1 if key in d else 0
            ops.append((3, key, 0, 1, has))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) IntervalUnion：添加闭区间，查询覆盖长度 / 包含 / 区间列表。
# ---------------------------------------------------------------------------
emit("    // 区间并集")
emit("    struct IuOp { int kind; long long lo; long long hi; int hasResult; long long result; };")
emit("    struct IuCase { int opCount; IuOp ops[48]; int finalRanges; long long coverage; };")
emit("    inline constexpr IuCase IuCases[] = {")

for case_i in range(4):
    covered = set()
    ops = []
    for _ in range(30):
        roll = random.random()
        if roll < 0.55:
            lo = random.randint(-30, 30)
            hi = lo + random.randint(0, 10)
            for x in range(lo, hi + 1):
                covered.add(x)
            ops.append((0, lo, hi, 0, 0))
        elif roll < 0.8:
            x = random.randint(-30, 40)
            ops.append((1, x, 0, 1, 1 if x in covered else 0))
        else:
            # 覆盖长度（不同整数点个数）
            ops.append((2, 0, 0, 1, len(covered)))
    # 不同区间的个数（合并相邻后）
    ranges = 0
    prev = None
    for x in sorted(covered):
        if prev is None or x != prev + 1:
            ranges += 1
        prev = x
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d, %d }' % o for o in ops)} }},")
    emit(f"            {ranges}, {len(covered)}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) DisjointSparseTable：区间最小值（闭区间）。
# ---------------------------------------------------------------------------
emit("    // 不相交稀疏表：区间最小值")
emit("    struct DstCase {")
emit("        int n;")
emit("        int values[32];")
emit("        int queryCount;")
emit("        int queryLeft[64];")
emit("        int queryRight[64];")
emit("        int expected[64];")
emit("    };")
emit("    inline constexpr DstCase DstCases[] = {")

for case_i in range(3):
    n = random.randint(8, 24)
    values = [random.randint(-50, 50) for _ in range(n)]
    lq, rq, exp = [], [], []
    for _ in range(40):
        l = random.randrange(n)
        r = random.randrange(l, n)
        lq.append(l); rq.append(r); exp.append(min(values[l:r + 1]))
    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(x) for x in values)} }},")
    emit(f"            {len(lq)}, {{ {', '.join(str(x) for x in lq)} }},")
    emit(f"            {{ {', '.join(str(x) for x in rq)} }},")
    emit(f"            {{ {', '.join(str(x) for x in exp)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")

with open("tests/Round116Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

print("Generated tests/Round116Vectors.h")
