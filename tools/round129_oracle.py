#!/usr/bin/env python3
"""第 129 轮独立 oracle：RadixHeap / PairingHeap / CountSketch / Sparkline。"""
import random
import heapq

random.seed(1292026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round129_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python heapq / 字典 / 格式化规则，与 C++ 实现完全独立。")
emit("// 重新生成：python tools/round129_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) RadixHeap：键单调非减插入，对拍 heapq
emit("    // 基数堆（单调键）")
emit("    struct RadixHOp { int kind; long long value; int hasResult; long long result; };")
emit("    struct RadixHCase { int opCount; RadixHOp ops[48]; };")
emit("    inline constexpr RadixHCase RadixHCases[] = {")
for case_i in range(4):
    heap = []
    ops = []
    last = 0
    for _ in range(40):
        roll = random.random()
        if roll < 0.6 or not heap:
            last += random.randint(0, 20)
            heapq.heappush(heap, last)
            ops.append((0, last, 0, 0))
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

# 2) PairingHeap：对拍 heapq
emit("    // 配对堆（可并堆）")
emit("    struct PhOp { int kind; long long value; int hasResult; long long result; };")
emit("    struct PhCase { int opCount; PhOp ops[48]; };")
emit("    inline constexpr PhCase PhCases[] = {")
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

# 3) CountSketch：无碰撞配置下估计必须精确等于真值。
#    C++ 用确定性哈希：h1(k)=k%width, h2(k)=1+((k*7+3)%(width-1))，符号 ±。
#    Python 用同一规则独立累加（只验证结果，不调用 C++ 代码）。
emit("    // CountSketch：对确定性哈希规范的独立模拟")
emit("    struct CsOp { int kind; int key; int delta; int expected; };  // 0=update 1=estimate")
emit("    struct CsCase { int width; int depth; int opCount; CsOp ops[48]; };")
emit("    inline constexpr CsCase CsCases[] = {")
import statistics
WIDTH, DEPTH = 16, 3
for case_i in range(4):
    table = [[0] * WIDTH for _ in range(DEPTH)]
    ops = []
    def h1(k): return k % WIDTH
    def h2(k): return 1 + ((k * 7 + 3) % (WIDTH - 1))
    def idx(k, row): return (h1(k) + h2(k) * (row + 1)) % WIDTH
    def sgn(k): return 1 if h2(k) % 2 == 0 else -1
    for _ in range(40):
        if random.random() < 0.6:
            k = random.randrange(8)
            d = random.randint(-5, 5)
            for row in range(DEPTH):
                table[row][idx(k, row)] += sgn(k) * d
            ops.append((0, k, d, 0))
        else:
            k = random.randrange(8)
            samples = [sgn(k) * table[row][idx(k, row)] for row in range(DEPTH)]
            exp = int(statistics.median(samples))
            ops.append((1, k, 0, exp))
    emit("        {")
    emit(f"            {WIDTH}, {DEPTH}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 4) Sparkline：数值 -> Unicode 块字符（8 档），对拍格式化规则
emit("    // Sparkline：紧凑时序文本图")
emit("    struct SpCase { int count; int values[32]; const char* expected; };")
emit("    inline constexpr SpCase SpCases[] = {")
TICKS = "▁▂▃▄▅▆▇█"
def spark(vals):
    if not vals:
        return ""
    lo, hi = min(vals), max(vals)
    if hi == lo:
        return TICKS[0] * len(vals)
    return "".join(TICKS[min(7, (v - lo) * 7 // (hi - lo))] for v in vals)
for case_i in range(6):
    n = random.randint(1, 16)
    vals = [random.randint(-20, 20) for _ in range(n)]
    exp = spark(vals)
    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(x) for x in vals)} }}, \"{exp}\"")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")

with open("tests/Round129Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

print("Generated tests/Round129Vectors.h")
