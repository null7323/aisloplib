#!/usr/bin/env python3
"""第 169 批 oracle：RLE / LZW / Base58 / UTF-16 编解码。"""
import random

random.seed(1692026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round169_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) RLE：字节游程编码 (count, byte) 对
# ---------------------------------------------------------------------------
emit("    // 游程编码")
emit("    struct RlCase { int length; unsigned char data[24]; int pairCount; unsigned char pairs[48]; };")
emit("    inline constexpr RlCase RlCases[] = {")

def rle(data):
    pairs = []
    i = 0
    while i < len(data):
        v = data[i]
        n = 1
        while i + n < len(data) and data[i + n] == v and n < 255:
            n += 1
        pairs += [n, v]
        i += n
    return pairs

for case_i in range(4):
    if case_i % 2 == 0:
        data = [random.choice([1, 2, 3]) for _ in range(18)]
    else:
        data = [random.randrange(0, 256) for _ in range(18)]
    pairs = rle(data)
    padded = data + [0] * (24 - len(data))
    padded_pairs = pairs + [0] * (48 - len(pairs))
    emit("        {")
    emit(f"            {len(data)}, {{ {', '.join(str(b) for b in padded)} }}, {len(pairs)//2}, {{ {', '.join(str(b) for b in padded_pairs)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) LZW：字典编码，输出码序列（9 位起）
# ---------------------------------------------------------------------------
emit("    // LZW 编码")
emit("    struct LzwVCase { int length; unsigned char data[20]; int codeCount; unsigned int codes[24]; };")
emit("    inline constexpr LzwVCase LzwVCases[] = {")

def lzw(data):
    dictionary = {bytes([i]): i for i in range(256)}
    next_code = 256
    codes = []
    current = b''
    for byte in data:
        candidate = current + bytes([byte])
        if candidate in dictionary:
            current = candidate
        else:
            if current:
                codes.append(dictionary[current])
            dictionary[candidate] = next_code
            next_code += 1
            current = bytes([byte])
    if current:
        codes.append(dictionary[current])
    return codes

for case_i in range(3):
    data = [random.choice([65, 66, 67]) for _ in range(16)]
    codes = lzw(bytes(data))
    padded = data + [0] * (20 - len(data))
    padded_codes = codes + [0] * (24 - len(codes))
    emit("        {")
    emit(f"            {len(data)}, {{ {', '.join(str(b) for b in padded)} }}, {len(codes)}, {{ {', '.join(str(c) for c in padded_codes)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) Base58：比特币字母表
# ---------------------------------------------------------------------------
emit("    // Base58 编码")
emit("    struct Bs58Case { int byteCount; unsigned char bytes[16]; const char* encoded; };")
emit("    inline constexpr Bs58Case Bs58Cases[] = {")

ALPHABET = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz"
def base58(data):
    num = int.from_bytes(bytes(data), 'big')
    result = ''
    while num > 0:
        num, rem = divmod(num, 58)
        result = ALPHABET[rem] + result
    # 前导零字节转 '1'
    for b in data:
        if b == 0: result = '1' + result
        else: break
    return result or '1'

samples = [b'\x00\x01', b'hello', b'\x00\x00\x02', bytes([random.randrange(1,256) for _ in range(6)])]
for data in samples:
    enc = base58(data)
    padded = list(data) + [0] * (16 - len(data))
    emit("        {")
    emit(f'            {len(data)}, {{ {", ".join(str(b) for b in padded)} }}, "{enc}"')
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) UTF-16 编解码（代理对）
# ---------------------------------------------------------------------------
emit("    // UTF-16 编解码")
emit("    struct Utf16VCase { unsigned int codepoint; unsigned short words[2]; int wordCount; };")
emit("    inline constexpr Utf16VCase Utf16VCases[] = {")

for cp in [0x41, 0x7FF, 0x800, 0xFFFF, 0x10000, 0x1F600, 0x10FFFF]:
    if cp < 0x10000:
        words = [cp]
    else:
        v = cp - 0x10000
        words = [0xD800 + (v >> 10), 0xDC00 + (v & 0x3FF)]
    padded = words + [0] * (2 - len(words))
    emit("        {")
    emit(f"            {cp}u, {{ {', '.join(str(w) for w in padded)} }}, {len(words)}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round169Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round169Vectors.h")
