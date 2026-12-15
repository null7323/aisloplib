#!/usr/bin/env python3
"""第 132 轮附加扩展：GrayCode / ConvexHullTrick / PersistentStack 的独立 oracle。"""
import random

random.seed(1322026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round132_algo_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python 位运算 / 暴力最大值 / 版本快照，与 C++ 实现完全独立。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) GrayCode：二进制 <-> 格雷码
emit("    // 格雷码")
emit("    struct GcCase { int count; unsigned int values[32]; unsigned int gray[32]; };")
emit("    inline constexpr GcCase GcCases[] = {")
for case_i in range(4):
    vals = [random.randrange(0, 1 << 20) for _ in range(28)]
    grays = [v ^ (v >> 1) for v in vals]
    emit("        {")
    emit(f"            {len(vals)}, {{ {', '.join(str(v) for v in vals)} }}, {{ {', '.join(str(g) for g in grays)} }}")
    emit("        },")
emit("    };")
emit("")

# 2) ConvexHullTrick：y = m*x + b 的最大值查询（递增斜率、递增查询）
emit("    // 凸包 trick（最大值，整数斜率）")
emit("    struct ChLine { long long m; long long b; };")
emit("    struct ChCase { int lineCount; ChLine lines[16]; int queryCount; int xs[32]; long long expected[32]; };")
emit("    inline constexpr ChCase ChCases[] = {")
for case_i in range(4):
    slopes = sorted(random.sample(range(-10, 11), 6))
    lines = [(m, random.randint(-30, 30)) for m in slopes]
    xs = [random.randint(-20, 20) for _ in range(24)]
    exp = [max(m * x + b for m, b in lines) for x in xs]
    emit("        {")
    emit(f"            {len(lines)}, {{ {', '.join('{ %d, %d }' % l for l in lines)} }},")
    emit(f"            {len(xs)}, {{ {', '.join(str(x) for x in xs)} }}, {{ {', '.join(str(e) for e in exp)} }}")
    emit("        },")
emit("    };")
emit("")

# 3) PersistentStack：每次 Push 生成新版本，任意版本只读栈顶与 Count
emit("    // 持久化栈")
emit("    struct PsOp { int kind; int version; int value; int expected; };  // 0=push(from,val)->new  1=top 2=count")
emit("    struct PsCase { int opCount; PsOp ops[40]; };")
emit("    inline constexpr PsCase PsCases[] = {")
for case_i in range(4):
    versions = [[]]   # version index -> list of values
    ops = []
    for _ in range(32):
        roll = random.random()
        if roll < 0.5 or len(versions) == 1:
            src = random.randrange(len(versions))
            v = random.randint(0, 100)
            newv = list(versions[src]) + [v]
            versions.append(newv)
            ops.append((0, src, v, len(versions) - 1))
        elif roll < 0.75:
            ver = random.randrange(len(versions))
            top = versions[ver][-1] if versions[ver] else 0
            ops.append((1, ver, 0, top))
        else:
            ver = random.randrange(len(versions))
            ops.append((2, ver, 0, len(versions[ver])))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")

with open("tests/Round132AlgoVectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

print("Generated tests/Round132AlgoVectors.h")
