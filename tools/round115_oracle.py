#!/usr/bin/env python3
"""
第 115 轮独立 oracle：为 5 个新模块生成对拍向量。
真值来源全部是 Python 朴素算法 / 标准库。
生成 tests/Round115Vectors.h。
"""
import random
from collections import deque

random.seed(1152026)

out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round115_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python 朴素算法 / 标准库，与 C++ 实现完全独立。")
emit("// 重新生成：python tools/round115_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) MinMaxStack：随机 push/pop/top/min/max，逐操作记录结果。
# ---------------------------------------------------------------------------
emit("    // O(1) 最值栈")
emit("    struct MmsOp { int kind; long long value; int hasResult; long long result; };")
emit("    struct MmsCase { int opCount; MmsOp ops[48]; };")
emit("    inline constexpr MmsCase MmsCases[] = {")

for case_i in range(4):
    stack = []
    ops = []
    for _ in range(40):
        roll = random.random()
        if roll < 0.45 or not stack:
            v = random.randint(-50, 50)
            stack.append(v)
            ops.append((0, v, 0, 0))
        elif roll < 0.6:
            stack.pop()
            ops.append((1, 0, 0, 0))
        elif roll < 0.72:
            ops.append((2, 0, 1, stack[-1]))
        elif roll < 0.86:
            ops.append((3, 0, 1, min(stack)))
        else:
            ops.append((4, 0, 1, max(stack)))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %dLL, %d, %dLL }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) MinMaxQueue：enqueue/dequeue/front/min/max。
# ---------------------------------------------------------------------------
emit("    // O(1) 最值队列")
emit("    struct MmqOp { int kind; long long value; int hasResult; long long result; };")
emit("    struct MmqCase { int opCount; MmqOp ops[48]; };")
emit("    inline constexpr MmqCase MmqCases[] = {")

for case_i in range(4):
    q = deque()
    ops = []
    for _ in range(40):
        roll = random.random()
        if roll < 0.45 or not q:
            v = random.randint(-50, 50)
            q.append(v)
            ops.append((0, v, 0, 0))
        elif roll < 0.6:
            q.popleft()
            ops.append((1, 0, 0, 0))
        elif roll < 0.72:
            ops.append((2, 0, 1, q[0]))
        elif roll < 0.86:
            ops.append((3, 0, 1, min(q)))
        else:
            ops.append((4, 0, 1, max(q)))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %dLL, %d, %dLL }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) LeftistHeap：最小堆，push/pop/top，对拍 Python heapq。
# ---------------------------------------------------------------------------
emit("    // 左偏堆（可并堆）")
emit("    struct LhOp { int kind; long long value; int hasResult; long long result; };")
emit("    struct LhCase { int opCount; LhOp ops[48]; };")
emit("    inline constexpr LhCase LhCases[] = {")

import heapq
for case_i in range(4):
    heap = []
    ops = []
    for _ in range(40):
        roll = random.random()
        if roll < 0.55 or not heap:
            v = random.randint(-50, 50)
            heapq.heappush(heap, v)
            ops.append((0, v, 0, 0))
        elif roll < 0.8:
            v = heapq.heappop(heap)
            ops.append((1, 0, 1, v))
        else:
            ops.append((2, 0, 1, heap[0]))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %dLL, %d, %dLL }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) ZOrderMorton：32 位坐标交织成 64 位 Morton 码 + 反解。
#    真值：Python 位交织。
# ---------------------------------------------------------------------------
emit("    // Morton 码（Z-order）")
emit("    struct MortonPoint { unsigned int x; unsigned int y; unsigned long long code; };")
emit("    struct MortonCase { int count; MortonPoint points[48]; };")
emit("    inline constexpr MortonCase MortonCases[] = {")

def part1by1(n):
    n &= 0xFFFFFFFF
    n = (n | (n << 16)) & 0x0000FFFF0000FFFF
    n = (n | (n << 8)) & 0x00FF00FF00FF00FF
    n = (n | (n << 4)) & 0x0F0F0F0F0F0F0F0F
    n = (n | (n << 2)) & 0x3333333333333333
    n = (n | (n << 1)) & 0x5555555555555555
    return n

def morton(x, y):
    return (part1by1(x) | (part1by1(y) << 1)) & 0xFFFFFFFFFFFFFFFF

for case_i in range(3):
    points = []
    for _ in range(40):
        x = random.randint(0, 0xFFFF)
        y = random.randint(0, 0xFFFF)
        points.append((x, y, morton(x, y)))
    emit("        {")
    emit(f"            {len(points)}, {{ {', '.join('{ %du, %du, %dULL }' % p for p in points)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 5) HilbertCurve：order 阶希尔伯特曲线，xy <-> d 可逆。
#    真值：Python 标准 xy2d / d2xy。
# ---------------------------------------------------------------------------
emit("    // Hilbert 曲线")
emit("    struct HilbertPoint { unsigned int x; unsigned int y; unsigned int order; unsigned long long code; };")
emit("    struct HilbertCase { int count; HilbertPoint points[48]; };")
emit("    inline constexpr HilbertCase HilbertCases[] = {")

def xy2d(n, x, y):
    d = 0
    s = n // 2
    while s > 0:
        rx = 1 if (x & s) > 0 else 0
        ry = 1 if (y & s) > 0 else 0
        d += s * s * ((3 * rx) ^ ry)
        if ry == 0:
            if rx == 1:
                x = n - 1 - x
                y = n - 1 - y
            x, y = y, x
        s //= 2
    return d

for case_i in range(3):
    points = []
    order = random.randint(2, 6)
    n = 1 << order
    for _ in range(40):
        x = random.randint(0, n - 1)
        y = random.randint(0, n - 1)
        points.append((x, y, order, xy2d(n, x, y)))
    emit("        {")
    emit(f"            {len(points)}, {{ {', '.join('{ %du, %du, %du, %dULL }' % p for p in points)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")

with open("tests/Round115Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

print("Generated tests/Round115Vectors.h")
