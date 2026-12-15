#!/usr/bin/env python3
"""第 130 轮独立 oracle：DaryHeap / EwahBitmap / SkewHeap / BucketQueue。"""
import random
import heapq

random.seed(1302026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round130_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python 集合 / heapq，与 C++ 实现完全独立。")
emit("// 重新生成：python tools/round130_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) DaryHeap：d 叉堆，Push/Pop/Top + Update(id)。对拍 heapq。
# ---------------------------------------------------------------------------
emit("    // d 叉堆（支持 Update）")
emit("    struct DhOp { int kind; int id; long long value; int hasResult; long long result; };")
emit("    struct DhCase { int arity; int opCount; DhOp ops[48]; };")
emit("    inline constexpr DhCase DhCases[] = {")
for arity in [2, 3, 4, 8]:
    heap = []          # (value, seq, id)
    current = {}       # id -> (value, seq)
    seq = 0
    ops = []
    def prune():
        while heap:
            v, _, i = heap[0]
            if i not in current or current[i][0] != v:
                heapq.heappop(heap)
            else:
                break
    ids = list(range(12))
    for _ in range(40):
        roll = random.random()
        if roll < 0.45:
            i = random.choice(ids)
            v = random.randint(-50, 50)
            seq += 1
            current[i] = (v, seq)
            heapq.heappush(heap, (v, seq, i))
            ops.append((0, i, v, 0, 0))
        elif roll < 0.65:
            live = [i for i in ids if i in current]
            if not live:
                continue
            i = random.choice(live)
            v = random.randint(-80, 80)
            seq += 1
            current[i] = (v, seq)
            heapq.heappush(heap, (v, seq, i))
            ops.append((1, i, v, 0, 0))   # Update
        elif roll < 0.85:
            prune()
            if not heap:
                continue
            v, _, i = heapq.heappop(heap)
            current.pop(i, None)
            ops.append((2, 0, 0, 1, v))
        else:
            prune()
            v = heap[0][0] if heap else 0
            ops.append((3, 0, 0, 1 if heap else 0, v))
    emit("        {")
    emit(f"            {arity}, {len(ops)}, {{ {', '.join('{ %d, %d, %dLL, %d, %dLL }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) EwahBitmap：位集合 Set/Get/Count + And/Or。对拍 Python set。
# ---------------------------------------------------------------------------
emit("    // EWAH 压缩位图")
emit("    struct EwOp { int kind; int bit; int expected; };  // 0=set 1=get 2=count")
emit("    struct EwCase { int capacity; int opCount; EwOp ops[40]; int finalCount; };")
emit("    inline constexpr EwCase EwCases[] = {")
for case_i in range(4):
    cap = 128
    bits = set()
    ops = []
    for _ in range(36):
        roll = random.random()
        bit = random.randrange(cap)
        if roll < 0.55:
            bits.add(bit)
            ops.append((0, bit, 0))
        elif roll < 0.8:
            ops.append((1, bit, 1 if bit in bits else 0))
        else:
            ops.append((2, 0, len(bits)))
    emit("        {")
    emit(f"            {cap}, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}, {len(bits)}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) SkewHeap：可并堆，Push/Pop/Top。对拍 Python heapq。
# ---------------------------------------------------------------------------
emit("    // 斜堆（可并堆）")
emit("    struct ShOp { int kind; long long value; int hasResult; long long result; };")
emit("    struct ShCase { int opCount; ShOp ops[48]; };")
emit("    inline constexpr ShCase ShCases[] = {")
for case_i in range(4):
    heap = []
    ops = []
    for _ in range(40):
        roll = random.random()
        if roll < 0.55 or not heap:
            v = random.randint(-100, 100)
            heapq.heappush(heap, v)
            ops.append((0, v, 0, 0))
        elif roll < 0.85:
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
# 4) BucketQueue：桶队列（整数键分桶，按键升序 FIFO）。对拍 heapq。
# ---------------------------------------------------------------------------
emit("    // 桶队列（整数键优先队列）")
emit("    struct BqOp { int kind; long long value; int hasResult; long long result; };")
emit("    struct BqCase { int opCount; BqOp ops[48]; };")
emit("    inline constexpr BqCase BqCases[] = {")
for case_i in range(4):
    heap = []
    ops = []
    for _ in range(40):
        roll = random.random()
        if roll < 0.6 or not heap:
            v = random.randint(0, 40)
            heapq.heappush(heap, v)
            ops.append((0, v, 0, 0))
        elif roll < 0.85:
            v = heapq.heappop(heap)
            ops.append((1, 0, 1, v))
        else:
            ops.append((2, 0, 1, heap[0]))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %dLL, %d, %dLL }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")

with open("tests/Round130Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

print("Generated tests/Round130Vectors.h")
