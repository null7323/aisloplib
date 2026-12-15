#!/usr/bin/env python3
"""第 144 轮独立 oracle：DramSimulator / SmbiosParser。"""
import random

random.seed(1442026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round144_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python 独立状态机 / 手工按 SMBIOS 规范拼装的字节。")
emit("// 重新生成：python tools/round144_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) DramSimulator：bank/row 行缓冲。
#    rowIndex = addr / rowSize；bank = rowIndex % bankCount；row = rowIndex / bankCount
#    状态：每 bank 的 openRow（-1 未打开）。
# ---------------------------------------------------------------------------
emit("    // DRAM 行缓冲模拟")
emit("    struct DramOp { int kind; unsigned int address; int expected; };  // 0=access 1=hits 2=misses 3=conflicts")
emit("    struct DramCase { int bankCount; int rowSize; int opCount; DramOp ops[40]; };")
emit("    inline constexpr DramCase DramCases[] = {")

def sim_dram(banks, row_size, adds):
    open_row = [-1] * banks
    hits = misses = conflicts = 0
    results = []
    for a in adds:
        row_index = a // row_size
        bank = row_index % banks
        row = row_index // banks
        if open_row[bank] == row:
            hits += 1
            results.append(0)   # row hit
        elif open_row[bank] == -1:
            misses += 1
            open_row[bank] = row
            results.append(1)   # open (miss)
        else:
            conflicts += 1
            open_row[bank] = row
            results.append(2)   # conflict
    return results, hits, misses, conflicts

for banks, row_size in [(4, 64), (8, 128), (2, 256)]:
    adds = []
    ops = []
    for _ in range(30):
        # 带局部性的地址：70% 在最近 4 行内
        if adds and random.random() < 0.7:
            base_row = adds[-1] // row_size
            row_index = base_row + random.randint(-1, 2)
            if row_index < 0:
                row_index = 0
            adds.append(row_index * row_size + random.randrange(row_size))
        else:
            adds.append(random.randrange(0, 64 * row_size))
        ops.append((0, adds[-1], 0))
    results, h, m, c = sim_dram(banks, row_size, adds)
    # 追加统计查询
    for i, r in enumerate(results):
        ops[i] = (0, adds[i], r)
    ops.append((1, 0, h))
    ops.append((2, 0, m))
    ops.append((3, 0, c))
    emit("        {")
    emit(f"            {banks}, {row_size}, {len(ops)}, {{ {', '.join('{ %d, %du, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) SmbiosParser：解析 structure table 字节。
#    每条结构：type(1) + length(1) + handle(2 LE) + 格式化区 + 双 NUL 结尾字符串表。
#    真值：Python 按规范手工拼装并解析，与 C++ 实现无关。
# ---------------------------------------------------------------------------
emit("    // SMBIOS 结构表解析")
emit("    struct SmbiosStruct { unsigned char type; unsigned short handle; int stringCount; };")
emit("    struct SmbiosCase { int byteCount; unsigned char data[256]; int structCount; SmbiosStruct structs[8]; };")
emit("    inline constexpr SmbiosCase SmbiosCases[] = {")

def build_smbios(structs):
    """structs: list of (type, handle, [strings]). 返回字节。"""
    blob = bytearray()
    for (t, h, strs) in structs:
        fmt_len = 4 + 2  # type + len + handle + 1 字节格式化示例
        blob.append(t)
        blob.append(fmt_len)
        blob += bytes([h & 0xFF, (h >> 8) & 0xFF])
        blob += bytes([0x00, 0x00])  # 2 字节格式化内容
        if strs:
            for s in strs:
                blob += s.encode() + b"\x00"
            blob.append(0)          # 末尾额外一个 NUL，构成双 NUL 结尾
        else:
            blob += b"\x00\x00"     # 无字符串：直接双 NUL
    return bytes(blob)

SETS = [
    [(0, 0x0000, ["BIOS", "Vendor1"]), (1, 0x0100, ["SysVendor"]), (4, 0x0400, ["CPU", "Intel", "Rev1"])],
    [(2, 0x0200, ["Board"]), (17, 0x1100, ["DIMM0", "Micron", "8GB"])],
    [(0, 0x0000, [])],  # 无字符串
]
for structs in SETS:
    blob = build_smbios(structs)
    emit("        {")
    emit(f"            {len(blob)}, {{ {', '.join(str(b) for b in blob)} }},")
    emit(f"            {len(structs)}, {{ {', '.join('{ %d, %d, %d }' % (t, h, len(s)) for t, h, s in structs)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")

with open("tests/Round144Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

print("Generated tests/Round144Vectors.h")
