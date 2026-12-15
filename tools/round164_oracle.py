#!/usr/bin/env python3
"""第 164 轮 oracle：MIPS 解码 / Thumb 解码 / RVC 压缩指令 / RISC 流水线冒险。"""
import random

random.seed(1642026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round164_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) MIPS32 解码：R/I/J 三类指令字段提取
# ---------------------------------------------------------------------------
emit("    // MIPS32 指令解码")
emit("    struct MpCase { unsigned int word; int format; int opcode; int rs; int rt; int rd; int shamt; int funct; int imm; int target; };")
emit("    inline constexpr MpCase MpCases[] = {")

def mips_decode(w):
    op = (w >> 26) & 0x3f
    fmt = 0 if op == 0 else (2 if op in (2, 3) else 1)
    if fmt == 0:
        return (fmt, op, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31,
                (w >> 6) & 31, w & 63, 0, 0)
    elif fmt == 1:
        imm = w & 0xffff
        if imm & 0x8000: imm -= 0x10000
        return (fmt, op, (w >> 21) & 31, (w >> 16) & 31, 0, 0, 0, imm, 0)
    else:
        return (fmt, op, 0, 0, 0, 0, 0, 0, w & 0x3ffffff)

words = []
# R 型
words += [((0 << 26) | (3 << 21) | (4 << 16) | (5 << 11) | (0 << 6) | 0x20)]
words += [((0 << 26) | (1 << 21) | (2 << 16) | (3 << 11) | (2 << 6) | 0x22)]
# I 型
words += [((0x23 << 26) | (4 << 21) | (5 << 16) | 0xFFF8)]
words += [((0x0C << 26) | (1 << 21) | (2 << 16) | 0x8000)]
words += [((0x08 << 26) | (4 << 21) | (5 << 16) | 0x0004)]
# J 型
words += [((2 << 26) | 0x1234567)]
for _ in range(6):
    w = random.getrandbits(32)
    words.append(w)

for w in words:
    d = mips_decode(w)
    emit("        {")
    emit(f"            {w}u, {d[0]}, {d[1]}, {d[2]}, {d[3]}, {d[4]}, {d[5]}, {d[6]}, {d[7]}, {d[8]}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) ARM Thumb-16 解码：常见格式（移位加/立即数/ALU/分支/加载）
#    opcode 用高 4 位分组表示
# ---------------------------------------------------------------------------
emit("    // Thumb-16 指令解码")
emit("    struct ThCase { unsigned short word; int group; int rd; int rn; int rm; int imm; };")
emit("    inline constexpr ThCase ThCases[] = {")

def thumb_decode(h):
    top = (h >> 12) & 0xf
    rd = h & 7
    rn = (h >> 3) & 7
    rm = (h >> 6) & 7
    imm = h & 0xff
    if (h & 0xFC00) == 0x1C00:      # add/sub reg
        return (0, rd, rn, rm, 0)
    if (h & 0xF800) == 0x2000:      # mov imm8
        return (1, (h >> 8) & 7, 0, 0, h & 0xff)
    if (h & 0xFC00) == 0x4000:      # ALU
        return (2, rd, rd, rm, (h >> 6) & 0xf)
    if (h & 0xF000) == 0x3000:      # add/sub imm3
        return (3, (h >> 8) & 7, 0, 0, h & 0xff)
    if (h & 0xF000) == 0xE000:      # unconditional branch (11 位有符号 <<1)
        off = (h & 0x7ff) << 1
        if off & 0x800: off -= 0x1000
        return (4, 0, 0, 0, off)
    if (h & 0xF800) == 0x6800:      # ldr imm5
        return (5, (h >> 3) & 7, (h >> 6) & 7, 0, ((h >> 11) & 31) * 4)
    return (6, 0, 0, 0, 0)

halves = [0x1C08, 0x200A, 0x4018, 0x3004, 0xE7FE, 0x6808, 0xB510, 0x0000]
for _ in range(6):
    halves.append(random.getrandbits(16))
for h in halves:
    d = thumb_decode(h)
    emit("        {")
    emit(f"            {h}u, {d[0]}, {d[1]}, {d[2]}, {d[3]}, {d[4]}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) RVC（RISC-V 压缩指令）解码：常见 quadrant 0/1/2 格式
# ---------------------------------------------------------------------------
emit("    // RISC-V 压缩指令解码")
emit("    struct RcCase { unsigned short word; int group; int rd; int rs1; int rs2; int imm; };")
emit("    inline constexpr RcCase RcCases[] = {")

def rvc_decode(h):
    op = h & 3
    funct3 = (h >> 13) & 7
    if op == 0:
        if funct3 == 0:   # c.addi4spn
            imm = (((h >> 7) & 15) << 0) | (((h >> 11) & 3) << 4)
            return (0, (h >> 2) & 7, 2, 2, imm)
        if funct3 == 2:   # c.lw
            return (1, (h >> 2) & 7, (h >> 7) & 7, 0, (((h >> 10) & 7) << 2))
        if funct3 == 6:   # c.sw
            return (2, (h >> 2) & 7, (h >> 7) & 7, 0, (((h >> 10) & 7) << 2))
    elif op == 1:
        if funct3 == 0:   # c.addi
            imm = ((h >> 12) & 1) * 32 + ((h >> 2) & 31)
            if imm & 32: imm -= 64
            rd = (h >> 7) & 31
            return (3, rd, rd, 0, imm)
        if funct3 == 1:   # c.jal
            return (4, 1, 0, 0, ((h >> 12) & 1)*2048 + ((h >> 11) & 1)*1024 + ((h >> 9) & 3)*256 + ((h >> 8) & 1)*128 + ((h >> 7) & 1)*64 + ((h >> 6) & 1)*32 + ((h >> 3) & 7)*8 + ((h >> 2) & 1)*16)
        if funct3 == 2:   # c.li
            imm = ((h >> 12) & 1) * 32 + ((h >> 2) & 31)
            if imm & 32: imm -= 64
            return (5, (h >> 7) & 31, 0, 0, imm)
    elif op == 2:
        if funct3 == 0:   # c.slli
            return (6, (h >> 7) & 31, (h >> 7) & 31, 0, (h >> 2) & 31)
        if funct3 == 2:   # c.lwsp
            return (7, (h >> 7) & 31, 2, 0, (((h >> 4) & 7) << 2) | (((h >> 12) & 1) << 5))
    return (7, 0, 0, 0, 0)

words16 = [0x0000, 0x4000, 0x4008, 0x0001, 0x2001, 0x1001, 0x0002, 0x6100, 0x4002]
for _ in range(6):
    words16.append(random.getrandbits(16))
for h in words16:
    d = rvc_decode(h)
    emit("        {")
    emit(f"            {h}u, {d[0]}, {d[1]}, {d[2]}, {d[3]}, {d[4]}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) RISC 五级流水线（无旁路）手工向量：给定延迟与依赖，算总周期
#    kind: 0=add(dep,latency) 1=cycles
# ---------------------------------------------------------------------------
emit("    // RISC 流水线依赖周期")
emit("    struct RpOp { int kind; int dep; int latency; int expected; };")
emit("    struct RpCase { int opCount; RpOp ops[16]; };")
emit("    inline constexpr RpCase RpCases[] = {")

for case_i in range(3):
    spec = []
    issue = []
    latencies = []
    total = 0
    for i in range(12):
        dep = random.randint(-1, i - 1) if i > 0 and random.random() < 0.6 else -1
        lat = random.choice([2, 3, 4])
        base = issue[-1] + 1 if issue else 1
        need = base
        if dep >= 0:
            ready = issue[dep] + latencies[dep]   # 用生产者（被依赖指令）的延迟
            if ready > need:
                need = ready
        issue.append(need)
        latencies.append(lat)
        spec.append((0, dep, lat, 0))
    total = issue[-1] + 4
    spec.append((1, 0, 0, total))
    emit("        {")
    emit(f"            {len(spec)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in spec)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round164Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round164Vectors.h")
