#!/usr/bin/env python3
"""第 162 轮 oracle：BWT / MoveToFront / DeltaEncoding / RandomAccessList。"""
import random

random.seed(1622026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round162_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) BWT：带唯一哨兵 '$' 的 Burrows-Wheeler 变换与逆变换
# ---------------------------------------------------------------------------
emit("    // BWT 变换")
emit("    struct BwCase { int length; unsigned char text[16]; unsigned char transformed[17]; };")
emit("    inline constexpr BwCase BwCases[] = {")

def bwt(s):
    t = s + '$'
    rotations = sorted(t[i:] + t[:i] for i in range(len(t)))
    return ''.join(r[-1] for r in rotations)

for case_i in range(4):
    s = ''.join(random.choice('abc') for _ in range(random.randint(5, 12)))
    transformed = bwt(s)
    padded_s = s + '\0' * (16 - len(s))
    padded_t = transformed + '\0' * (17 - len(transformed))
    sb = [ord(c) for c in s] + [0] * (16 - len(s))
    tb = [ord(c) for c in transformed] + [0] * (17 - len(transformed))
    emit("        {")
    emit(f"            {len(s)}, {{ {', '.join(str(b) for b in sb)} }}, {{ {', '.join(str(b) for b in tb)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) MoveToFront：字节序列 MTF 编码（索引 0..255）
# ---------------------------------------------------------------------------
emit("    // Move-To-Front 编码")
emit("    struct MfCase { int length; unsigned char data[16]; unsigned char codes[16]; };")
emit("    inline constexpr MfCase MfCases[] = {")

for case_i in range(4):
    data = [random.randrange(0, 8) for _ in range(14)]   # 小字母表便于重复
    table = list(range(256))
    codes = []
    for byte in data:
        index = table.index(byte)
        codes.append(index)
        if index > 0:
            table.pop(index)
            table.insert(0, byte)
    padded_d = data + [0] * (16 - len(data))
    padded_c = codes + [0] * (16 - len(codes))
    emit("        {")
    emit(f"            {len(data)}, {{ {', '.join(str(x) for x in padded_d)} }}, {{ {', '.join(str(x) for x in padded_c)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) DeltaEncoding：整数序列的一阶差分编解码
# ---------------------------------------------------------------------------
emit("    // 一阶差分编码")
emit("    struct DlCase { int count; int values[12]; int deltas[12]; };")
emit("    inline constexpr DlCase DlCases[] = {")

for case_i in range(4):
    values = []
    v = random.randint(-50, 50)
    for _ in range(10):
        values.append(v)
        v += random.randint(-20, 20)
    deltas = [values[0]] + [values[i] - values[i - 1] for i in range(1, len(values))]
    emit("        {")
    emit(f"            {len(values)}, {{ {', '.join(str(x) for x in values)} }}, {{ {', '.join(str(x) for x in deltas)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) RandomAccessList：函数式随机访问列表（二进制完整树）
#    kind: 0=cons(v)->newVersion 1=lookup(version,index) 2=length(version)
# ---------------------------------------------------------------------------
emit("    // 随机访问列表")
emit("    struct RaOp { int kind; int version; int index; int expected; };")
emit("    struct RaCase { int opCount; RaOp ops[28]; };")
emit("    inline constexpr RaCase RaCases[] = {")

for case_i in range(3):
    versions = [[]]
    ops = []
    for _ in range(24):
        r = random.random()
        if r < 0.55:
            ver = random.randrange(len(versions))
            v = random.randint(0, 100)
            # 头插：新列表 = [v] + old
            versions.append([v] + versions[ver])
            ops.append((0, ver, v, len(versions) - 1))
        elif r < 0.85:
            ver = random.randrange(len(versions))
            if versions[ver]:
                idx = random.randrange(len(versions[ver]))
                ops.append((1, ver, idx, versions[ver][idx]))
            else:
                ops.append((1, ver, 0, -1))
        else:
            ver = random.randrange(len(versions))
            ops.append((2, ver, 0, len(versions[ver])))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round162Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round162Vectors.h")
