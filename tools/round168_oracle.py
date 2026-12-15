#!/usr/bin/env python3
"""第 168 批 oracle：CountDownLatch / CyclicBarrier / BoundedQueue / HazardPointer。"""
import random

random.seed(1682026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round168_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) CountDownLatch：countDown / isReady / await 计数逻辑（单线程语义）
#    kind: 0=countDown 1=ready 2=count
# ---------------------------------------------------------------------------
emit("    // 倒计数闩")
emit("    struct LatchOp { int kind; int expected; };")
emit("    struct LatchCase { int initial; int opCount; LatchOp ops[20]; };")
emit("    inline constexpr LatchCase LatchCases[] = {")

for case_i in range(3):
    initial = random.randint(1, 6)
    count = initial
    ops = []
    for _ in range(14):
        r = random.random()
        if r < 0.6:
            if count > 0: count -= 1
            ops.append((0, 0))
        elif r < 0.85:
            ops.append((1, 1 if count == 0 else 0))
        else:
            ops.append((2, count))
    emit("        {")
    emit(f"            {initial}, {len(ops)}, {{ {', '.join('{ %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) CyclicBarrier：n 个参与方，每 n 次 arrive 归零并 +1 代
#    kind: 0=arrive->代(0 表示未触发) 1=generation 2=waiting
# ---------------------------------------------------------------------------
emit("    // 循环栅栏")
emit("    struct CycOp { int kind; int expected; };")
emit("    struct CycCase { int parties; int opCount; CycOp ops[20]; };")
emit("    inline constexpr CycCase CycCases[] = {")

for case_i in range(3):
    parties = random.randint(2, 4)
    waiting = 0
    generation = 0
    ops = []
    for _ in range(14):
        r = random.random()
        if r < 0.6:
            waiting += 1
            triggered = 0
            if waiting >= parties:
                waiting = 0
                generation += 1
                triggered = generation
            ops.append((0, triggered))
        elif r < 0.85:
            ops.append((1, generation))
        else:
            ops.append((2, waiting))
    emit("        {")
    emit(f"            {parties}, {len(ops)}, {{ {', '.join('{ %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) BoundedQueue：容量固定的 FIFO，满则拒绝，空则失败
#    kind: 0=push(v)->0/-1 1=pop->value/-1 2=size 3=empty
# ---------------------------------------------------------------------------
emit("    // 有界队列")
emit("    struct BndOp { int kind; int value; int expected; };")
emit("    struct BndCase { int capacity; int opCount; BndOp ops[24]; };")
emit("    inline constexpr BndCase BndCases[] = {")

for case_i in range(3):
    capacity = random.randint(2, 5)
    queue = []
    ops = []
    for _ in range(20):
        r = random.random()
        if r < 0.55:
            v = random.randint(0, 100)
            if len(queue) < capacity:
                queue.append(v); ops.append((0, v, 0))
            else:
                ops.append((0, v, -1))
        elif r < 0.9:
            if queue: ops.append((1, 0, queue.pop(0)))
            else: ops.append((1, 0, -1))
        else:
            ops.append((2, 0, len(queue)))
    emit("        {")
    emit(f"            {capacity}, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) HazardPointer：危险指针记录/清除与退休列表回收判定
#    kind: 0=protect(slot,ptr) 1=clear(slot) 2=retire(ptr) 3=scan()->回收数 4=hazardCount
# ---------------------------------------------------------------------------
emit("    // 危险指针")
emit("    struct HzpOp { int kind; int slot; int ptr; int expected; };")
emit("    struct HzpCase { int slotCount; int opCount; HzpOp ops[24]; };")
emit("    inline constexpr HzpCase HzpCases[] = {")

for case_i in range(3):
    slots = 3
    hazards = [0] * slots     # 0 表示空
    retired = []
    ops = []
    for _ in range(18):
        r = random.random()
        s = random.randrange(slots)
        if r < 0.4:
            p = random.randint(1, 20)
            hazards[s] = p
            ops.append((0, s, p, 0))
        elif r < 0.55:
            hazards[s] = 0
            ops.append((1, s, 0, 0))
        elif r < 0.75:
            p = random.randint(1, 20)
            retired.append(p)
            ops.append((2, 0, p, 0))
        elif r < 0.9:
            # scan：回收不在 hazard 中的退休指针
            active = set(h for h in hazards if h != 0)
            remaining = []
            reclaimed = 0
            for p in retired:
                if p in active: remaining.append(p)
                else: reclaimed += 1
            retired = remaining
            ops.append((3, 0, 0, reclaimed))
        else:
            ops.append((4, 0, 0, sum(1 for h in hazards if h != 0)))
    emit("        {")
    emit(f"            {slots}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round168Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round168Vectors.h")
