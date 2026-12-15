#!/usr/bin/env python3
"""第 161 轮 oracle：Bitvector rank/select / EliasFano / GammaCoding / LZSS。"""
import random

random.seed(1612026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round161_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) Bitvector rank/select：32 位字数组上的 rank1(i) / select1(k)
# ---------------------------------------------------------------------------
emit("    // 位向量 rank/select")
emit("    struct BrOp { int kind; int arg; int expected; };  // 0=rank1(pos) 1=select1(k)")
emit("    struct BrCase { int wordCount; unsigned int words[8]; int opCount; BrOp ops[24]; };")
emit("    inline constexpr BrCase BrCases[] = {")

for case_i in range(4):
    wc = random.randint(2, 6)
    words = [random.getrandbits(32) for _ in range(wc)]
    bits = []
    for w in words:
        for i in range(32):
            bits.append((w >> i) & 1)
    total = sum(bits)
    ops = []
    for _ in range(20):
        if random.random() < 0.5:
            pos = random.randrange(0, wc * 32 + 1)
            ops.append((0, pos, sum(bits[:pos])))
        else:
            if total == 0:
                ops.append((1, 0, -1))
            else:
                k = random.randrange(total)
                idx = next(i for i, v in enumerate(bits) if v == 1 and (sum(bits[:i+1]) - 1) == k)
                ops.append((1, k, idx))
    emit("        {")
    emit(f"            {wc}, {{ {', '.join(str(w)+'u' for w in words)} }}, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) Elias-Fano：单调递增序列的编码与解码
#    kind: 0=encode(values)->bitLength  1=decode()->values checksum
# ---------------------------------------------------------------------------
emit("    // Elias-Fano 单调序列")
emit("    struct EfCase { int count; unsigned int values[12]; int bitLength; unsigned int checksum; };")
emit("    inline constexpr EfCase EfCases[] = {")

for case_i in range(4):
    n = random.randint(4, 10)
    values = sorted(random.sample(range(0, 128), n))
    # Elias-Fano: l = floor(log2(u/n))，u=128
    u = max(values) + 1
    l = max(0, (u // n).bit_length() - 1)
    # 高位商 + 低位余数
    high = [v >> l for v in values]
    low = [v & ((1 << l) - 1) for v in values]
    # 高位一元编码长度 + 低位 l 位
    bit_length = (high[-1] + n) + n * l
    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(v) for v in values)} }}, {bit_length}, {sum(values)}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) GammaCoding：正整数 Elias gamma 编码
#    kind: 0=encode(v)->bitLength 1=decode(bits)->value（bits 为整数表示的位串）
# ---------------------------------------------------------------------------
emit("    // Elias gamma 编码")
emit("    struct GammaCase { int count; unsigned int values[12]; int totalBits[12]; };")
emit("    inline constexpr GammaCase GammaCases[] = {")

for case_i in range(3):
    values = [random.randint(1, 200) for _ in range(10)]
    bits_list = []
    for v in values:
        b = v.bit_length() - 1
        bits_list.append(2 * b + 1)   # b 个 0 + 1 + b 位尾数
    emit("        {")
    emit(f"            {len(values)}, {{ {', '.join(str(v) for v in values)} }}, {{ {', '.join(str(b) for b in bits_list)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) LZSS：简单滑动窗口压缩（窗口 64、最小匹配 3）
#    kind: 0=compress(data)->tokenCount 1=decompress(tokens)->checksum
# ---------------------------------------------------------------------------
emit("    // LZSS 压缩")
emit("    struct LzCase { int length; unsigned char data[32]; int tokenCount; unsigned int checksum; };")
emit("    inline constexpr LzCase LzCases[] = {")

def lzss_compress(data, window=64, min_match=3):
    tokens = []
    i = 0
    while i < len(data):
        best_len = 0
        best_pos = 0
        start = max(0, i - window)
        for j in range(start, i):
            length = 0
            while (i + length < len(data) and j + length < i
                   and data[j + length] == data[i + length]):
                length += 1
            if length > best_len:
                best_len = length
                best_pos = j
        if best_len >= min_match:
            tokens.append(('m', i - best_pos, best_len))
            i += best_len
        else:
            tokens.append(('l', data[i], 0))
            i += 1
    return tokens

for case_i in range(4):
    if case_i % 2 == 0:
        data = bytes(random.choice(b"ab") for _ in range(28))   # 高重复
    else:
        data = bytes(random.randrange(0, 256) for _ in range(28))  # 随机
    tokens = lzss_compress(data)
    padded = list(data) + [0] * (32 - len(data))
    emit("        {")
    emit(f"            {len(data)}, {{ {', '.join(str(b) for b in padded)} }}, {len(tokens)}, {sum(data)}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round161Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round161Vectors.h")
