#!/usr/bin/env python3
"""第 165 轮 oracle：FibonacciHeap / MinMaxHeap / IntervalMap / FixedPointDecimal。"""
import random
from fractions import Fraction

random.seed(1652026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round165_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) FibonacciHeap：插入/最小值/删除最小值（真值 Python 排序列表）
#    kind: 0=insert(v) 1=minimum 2=popMin 3=size
# ---------------------------------------------------------------------------
emit("    // 斐波那契堆")
emit("    struct FhOp { int kind; int value; int expected; };")
emit("    struct FhCase { int opCount; FhOp ops[28]; };")
emit("    inline constexpr FhCase FhCases[] = {")

for case_i in range(3):
    heap = []
    ops = []
    for _ in range(24):
        r = random.random()
        if r < 0.5:
            v = random.randint(0, 100)
            heap.append(v)
            ops.append((0, v, 0))
        elif r < 0.75:
            ops.append((1, 0, min(heap) if heap else -1))
        elif r < 0.9:
            if heap:
                v = min(heap); heap.remove(v)
                ops.append((2, 0, v))
            else:
                ops.append((2, 0, -1))
        else:
            ops.append((3, 0, len(heap)))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) MinMaxHeap：双端堆（最小/最大）
#    kind: 0=insert(v) 1=min 2=max 3=popMin 4=popMax
# ---------------------------------------------------------------------------
emit("    // 最小最大堆")
emit("    struct MmOp { int kind; int value; int expected; };")
emit("    struct MmCase { int opCount; MmOp ops[28]; };")
emit("    inline constexpr MmCase MmCases[] = {")

for case_i in range(3):
    heap = []
    ops = []
    for _ in range(24):
        r = random.random()
        if r < 0.5:
            v = random.randint(0, 100)
            heap.append(v)
            ops.append((0, v, 0))
        elif r < 0.65:
            ops.append((1, 0, min(heap) if heap else -1))
        elif r < 0.8:
            ops.append((2, 0, max(heap) if heap else -1))
        elif r < 0.9:
            if heap:
                v = min(heap); heap.remove(v); ops.append((3, 0, v))
            else:
                ops.append((3, 0, -1))
        else:
            if heap:
                v = max(heap); heap.remove(v); ops.append((4, 0, v))
            else:
                ops.append((4, 0, -1))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) IntervalMap：不重叠区间映射，插入时合并/覆盖，查询点值
#    kind: 0=insert(lo,hi,value) 1=query(point)
# ---------------------------------------------------------------------------
emit("    // 区间映射")
emit("    struct ImOp { int kind; int lo; int hi; int value; int expected; };")
emit("    struct ImCase { int opCount; ImOp ops[20]; };")
emit("    inline constexpr ImCase ImCases[] = {")

for case_i in range(3):
    intervals = []   # list of (lo, hi, value)，保持不重叠
    ops = []
    for _ in range(18):
        if random.random() < 0.55:
            lo = random.randrange(0, 30)
            hi = lo + random.randrange(0, 8)
            value = random.randint(0, 50)
            # 删除与新区间相交的所有区间
            intervals = [(a, b, v) for a, b, v in intervals if b < lo or a > hi]
            intervals.append((lo, hi, value))
            intervals.sort()
            ops.append((0, lo, hi, value, 0))
        else:
            p = random.randrange(0, 40)
            found = -1
            for a, b, v in intervals:
                if a <= p <= b:
                    found = v
                    break
            ops.append((1, p, 0, 0, found))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) FixedPointDecimal：Q16.16 定点数加减乘除（真值 Fraction）
#    kind: 0=add(a,b) 1=sub 2=mul 3=div；输入输出为 raw 定点整数
# ---------------------------------------------------------------------------
emit("    // Q16.16 定点数")
emit("    struct FpOp { int kind; int a; int b; int expected; };\n    struct FpCase { int opCount; FpOp ops[16]; };")
emit("    inline constexpr FpCase FpCases[] = {")

SCALE = 1 << 16
def to_frac(raw):
    return Fraction(raw, SCALE)
def to_raw(fr):
    # 向零截断
    return int(fr * SCALE)

for case_i in range(4):
    ops = []
    for _ in range(16):
        kind = random.randrange(4)
        a = random.randint(-4 * SCALE, 4 * SCALE)
        b = random.randint(1, 4 * SCALE)
        fa, fb = to_frac(a), to_frac(b)
        if kind == 0: fr = fa + fb
        elif kind == 1: fr = fa - fb
        elif kind == 2: fr = fa * fb
        else: fr = fa / fb
        ops.append((kind, a, b, to_raw(fr)))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round165Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round165Vectors.h")
