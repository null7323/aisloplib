#!/usr/bin/env python3
"""第 158 轮独立 oracle：MergeSortTree / OrderStatisticTree / SegmentTree2D /
PersistentTrie。真值全部来自 Python 暴力实现。"""
import random
from collections import Counter

random.seed(1582026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round158_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python 暴力排序/矩阵/字典快照，与 C++ 实现完全独立。")
emit("// 重新生成：python tools/round158_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) MergeSortTree：静态区间 <= x 计数
#    kind: 0=countLE(l,r,x) 1=countRange(l,r,lo,hi)
# ---------------------------------------------------------------------------
emit("    // 归并排序树：区间计数")
emit("    struct MstOp { int kind; int a; int b; int c; int d; int expected; };")
emit("    struct MstCase { int count; int values[24]; int opCount; MstOp ops[20]; };")
emit("    inline constexpr MstCase MstCases[] = {")

for case_i in range(4):
    n = random.randint(8, 20)
    values = [random.randint(0, 40) for _ in range(n)]
    ops = []
    for _ in range(16):
        l = random.randrange(n)
        r = random.randrange(l, n)
        kind = random.choice([0, 1])
        if kind == 0:
            x = random.randint(0, 40)
            expected = sum(1 for v in values[l:r + 1] if v <= x)
            ops.append((kind, l, r, x, 0, expected))
        else:
            lo = random.randint(0, 40)
            hi = lo + random.randint(0, 10)
            expected = sum(1 for v in values[l:r + 1] if lo <= v <= hi)
            ops.append((kind, l, r, lo, hi, expected))
    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(v) for v in values)} }}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) OrderStatisticTree：动态插入/删除、第 k 小、rank
#    kind: 0=insert(v) 1=erase(v) 2=kth(k)->值 3=rank(v)-><=v 的数量
# ---------------------------------------------------------------------------
emit("    // 顺序统计树（值域压缩 + Fenwick）")
emit("    struct OstOp { int kind; int value; int expected; };")
emit("    struct OstCase { int domain; int opCount; OstOp ops[32]; };")
emit("    inline constexpr OstCase OstCases[] = {")

for case_i in range(4):
    domain = 24
    present = Counter()   # 多重集：与 C++ 的 Fenwick 计数语义一致
    def total_count():
        return sum(present.values())
    def sorted_values():
        result = []
        for value in sorted(present):
            result.extend([value] * present[value])
        return result
    ops = []
    for _ in range(28):
        r = random.random()
        if r < 0.45:
            v = random.randrange(domain)
            present[v] += 1
            ops.append((0, v, 0))
        elif r < 0.7:
            v = random.randrange(domain)
            if present[v] > 0:
                present[v] -= 1
            ops.append((1, v, 0))
        elif r < 0.85:
            if total_count() == 0:
                ops.append((2, 0, -1))
            else:
                k = random.randrange(total_count())
                expected = sorted_values()[k]
                ops.append((2, k, expected))
        else:
            v = random.randrange(domain)
            expected = sum(cnt for val, cnt in present.items() if val <= v)
            ops.append((3, v, expected))
    emit("        {")
    emit(f"            {domain}, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) SegmentTree2D：点更新 + 矩形和查询
#    kind: 0=add(x,y,delta) 1=query(x1,y1,x2,y2)
# ---------------------------------------------------------------------------
emit("    // 二维线段树：点更新 + 矩形和")
emit("    struct Seg2DOp { int kind; int a; int b; int c; int d; long long expected; };")
emit("    struct Seg2DCase { int rowCount; int colCount; int opCount; Seg2DOp ops[24]; };")
emit("    inline constexpr Seg2DCase Seg2DCases[] = {")

for rows, cols in [(8, 8), (16, 4), (10, 10)]:
    grid = [[0] * cols for _ in range(rows)]
    ops = []
    for _ in range(20):
        if random.random() < 0.5:
            x = random.randrange(rows)
            y = random.randrange(cols)
            delta = random.randint(-10, 10)
            grid[x][y] += delta
            ops.append((0, x, y, delta, 0, 0))
        else:
            x1 = random.randrange(rows)
            x2 = random.randrange(x1, rows)
            y1 = random.randrange(cols)
            y2 = random.randrange(y1, cols)
            total = sum(grid[i][j] for i in range(x1, x2 + 1) for j in range(y1, y2 + 1))
            ops.append((1, x1, y1, x2, y2, total))
    emit("        {")
    emit(f"            {rows}, {cols}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d, %d, %dLL }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) PersistentTrie：二进制持久化 trie（32 位键 -> Int64 值）
#    kind: 0=set(fromVersion,key,value)->newVersion 1=get(version,key)
# ---------------------------------------------------------------------------
emit("    // 持久化二进制 Trie")
emit("    struct PtrieOp { int kind; int version; unsigned int key; long long value; long long expected; };")
emit("    struct PtrieCase { int opCount; PtrieOp ops[32]; };")
emit("    inline constexpr PtrieCase PtrieCases[] = {")

for case_i in range(4):
    versions = [{}]   # version -> dict
    ops = []
    for _ in range(28):
        if random.random() < 0.55:
            ver = random.randrange(len(versions))
            key = random.randrange(1 << 16)
            val = random.randint(-100, 100)
            new = dict(versions[ver])
            new[key] = val
            versions.append(new)
            ops.append((0, ver, key, val, len(versions) - 1))
        else:
            ver = random.randrange(len(versions))
            key = random.randrange(1 << 16)
            ops.append((1, ver, key, 0, versions[ver].get(key, -999999)))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %du, %dLL, %dLL }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round158Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round158Vectors.h")
