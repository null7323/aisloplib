#!/usr/bin/env python3
"""第 163 轮 oracle：x86 指令解码 / 微码 ROM / EFLAGS / 记分板冒险。"""
import random

random.seed(1632026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round163_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) x86-64 指令解码（子集）：前缀/REX/opcode/ModRM/SIB/disp/imm
#    真值：Python 独立实现的定长解码器
# ---------------------------------------------------------------------------
emit("    // x86-64 指令解码")
emit("    struct XdCase { int byteCount; unsigned char bytes[12]; int length; int opcode; int hasModrm; int mod; int reg; int rm; int hasSib; int sibBase; int sibIndex; int sibScale; int dispSize; int immSize; };")
emit("    inline constexpr XdCase XdCases[] = {")

def decode_x86(b):
    pos = 0
    n = len(b)
    # 前缀
    while pos < n and b[pos] in (0x66, 0x67, 0xF2, 0xF3):
        pos += 1
    rex = 0
    if pos < n and 0x40 <= b[pos] <= 0x4F:
        rex = b[pos]
        pos += 1
    if pos >= n:
        return None
    op = b[pos]
    pos += 1
    # 二级 opcode
    if op == 0x0F and pos < n:
        op = 0x0F00 | b[pos]
        pos += 1
    has_modrm = False
    mod = reg = rm = 0
    has_sib = False
    sib_base = sib_index = sib_scale = 0
    disp_size = 0
    imm_size = 0
    if op in (0x89, 0x8B, 0x03, 0x2B, 0x83, 0x8D):
        has_modrm = True
        if pos >= n:
            return None
        m = b[pos]; pos += 1
        mod = (m >> 6) & 3
        reg = (m >> 3) & 7
        rm = m & 7
        if mod != 3 and rm == 4:
            has_sib = True
            if pos >= n:
                return None
            sib = b[pos]; pos += 1
            sib_scale = 1 << (sib >> 6)
            sib_index = (sib >> 3) & 7
            sib_base = sib & 7
            if mod == 0 and sib_base == 5:
                disp_size = 4
        if mod == 0 and rm == 5:
            disp_size = 4
        if mod == 1:            # 独立判断：有 SIB 时上面的 if 已执行，不能用 elif
            disp_size = 1
        elif mod == 2:
            disp_size = 4
        pos += disp_size
        if op == 0x83:
            imm_size = 1
    elif op in (0x50, 0x58, 0xC3, 0x90):
        pass
    elif op == 0xB8:
        imm_size = 4
    elif op == 0xEB:
        imm_size = 1
    elif op == 0xE8:
        imm_size = 4
    elif op == 0x0F1F:
        has_modrm = True
        if pos < n:
            m = b[pos]; pos += 1
            mod = (m >> 6) & 3; reg = (m >> 3) & 7; rm = m & 7
            if mod != 3 and rm == 4:
                has_sib = True
                sib = b[pos]; pos += 1
                sib_scale = 1 << (sib >> 6); sib_index = (sib >> 3) & 7; sib_base = sib & 7
            if mod == 0 and rm == 5: disp_size = 4
            elif mod == 0 and rm == 4 and sib_base == 5: disp_size = 4
            if mod == 1: disp_size = 1
            elif mod == 2: disp_size = 4
            pos += disp_size
    else:
        return None
    pos += imm_size
    if pos > n:
        return None
    return dict(length=pos, opcode=op, hasModrm=1 if has_modrm else 0, mod=mod, reg=reg, rm=rm,
                hasSib=1 if has_sib else 0, sibBase=sib_base, sibIndex=sib_index, sibScale=sib_scale,
                dispSize=disp_size, immSize=imm_size)

def make_insn(op, modrm=None, sib=None, disp=0, imm=0):
    b = bytearray()
    b.append(op)
    if modrm is not None:
        b.append(modrm)
    if sib is not None:
        b.append(sib)
    for _ in range(disp):
        b.append(0x10)
    for _ in range(imm):
        b.append(0x20)
    return bytes(b)

specs = []
# MOV r/m<-r 各种 mod
for modrm in [0xC0, 0x01, 0x84, 0x05, 0x8D]:
    sib = 0x4C if (modrm & 7) == 4 and ((modrm >> 6) & 3) != 3 else None
    disp = 1 if ((modrm >> 6) & 3) == 1 else (4 if ((modrm >> 6) & 3) == 2 else (4 if (modrm & 7) == 5 and ((modrm >> 6) & 3) == 0 else (4 if sib and (sib & 7) == 5 and ((modrm >> 6) & 3) == 0 else 0)))
    specs.append(make_insn(0x89, modrm, sib, disp))
specs.append(make_insn(0x8B, 0x44, 0x24, 1))   # mov eax,[rsp+0x10]
specs.append(make_insn(0x03, 0xC3))            # add eax,ebx
specs.append(make_insn(0x2B, 0xCB))            # sub ecx,ebx
specs.append(make_insn(0x83, 0xC0, imm=1))     # add eax,imm8
specs.append(make_insn(0x8D, 0x04, 0x8B))      # lea eax,[rbx+rcx*4]
specs.append(make_insn(0xB8, imm=4))           # mov eax,imm32
specs.append(make_insn(0x50))                  # push rax
specs.append(make_insn(0x58))                  # pop rax
specs.append(make_insn(0xC3))                  # ret
specs.append(make_insn(0xEB, imm=1))           # jmp rel8
specs.append(make_insn(0xE8, imm=4))           # call rel32
specs.append(make_insn(0x0F, 0x1F, 0x00))      # nop [rax]
# 带前缀
for prefix in [0x66, 0x67, 0xF2, 0xF3]:
    specs.append(bytes([prefix]) + make_insn(0x89, 0xC0))
specs.append(bytes([0x48]) + make_insn(0x89, 0xC0))  # REX.W

for idx, code in enumerate(specs):
    r = decode_x86(code)
    if r is None:
        print(f"WARN skip {idx}")
        continue
    padded = list(code) + [0] * (12 - len(code))
    emit("        {")
    emit(f"            {len(code)}, {{ {', '.join(str(x) for x in padded)} }}, {r['length']}, {r['opcode']}, {r['hasModrm']}, {r['mod']}, {r['reg']}, {r['rm']}, {r['hasSib']}, {r['sibBase']}, {r['sibIndex']}, {r['sibScale']}, {r['dispSize']}, {r['immSize']}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) 微码 ROM：CISC 指令 -> 微操作序列（用 opcode 编号表示）
#    kind: 0=lookup(opcode)->微指令数 1=checksum
# ---------------------------------------------------------------------------
emit("    // 微码 ROM")
emit("    struct McCase { int count; int opcodes[8]; int counts[8]; int checksums[8]; };")
emit("    inline constexpr McCase McCases[] = {")

def microcode(op):
    table = {
        0x89: [1, 2, 4],   # FETCH, DECODE, WRITEBACK
        0x8B: [1, 2, 3, 4],
        0x03: [1, 2, 3, 4],
        0x2B: [1, 2, 3, 4],
        0x83: [1, 2, 3, 5, 4],
        0x50: [1, 2, 6],
        0x58: [1, 2, 7],
        0xC3: [1, 8],
    }
    return table.get(op, [])

for case_i in range(3):
    ops = random.sample([0x89, 0x8B, 0x03, 0x2B, 0x83, 0x50, 0x58, 0xC3], 6)
    counts = [len(microcode(o)) for o in ops]
    checksums = [sum(microcode(o)) for o in ops]
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join(str(o) for o in ops)} }}, {{ {', '.join(str(c) for c in counts)} }}, {{ {', '.join(str(c) for c in checksums)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) EFLAGS：加减法标志位（ZF/SF/CF/OF/AF/PF）
# ---------------------------------------------------------------------------
emit("    // EFLAGS 标志计算")
emit("    struct FgCase { int kind; unsigned int a; unsigned int b; int zf; int sf; int cf; int of; int af; int pf; };")
emit("    inline constexpr FgCase FgCases[] = {")

def flags_add(a, b, bits=32):
    mask = (1 << bits) - 1
    result = (a + b) & mask
    cf = 1 if (a + b) > mask else 0
    # signed overflow: 同号相加结果异号
    sa = a & (1 << (bits - 1))
    sb = b & (1 << (bits - 1))
    sr = result & (1 << (bits - 1))
    of = 1 if (sa == sb and sr != sa) else 0
    af = 1 if ((a & 0xf) + (b & 0xf)) > 0xf else 0
    low = result & 0xff
    pf = 1 if bin(low).count('1') % 2 == 0 else 0
    return result, dict(zf=int(result == 0), sf=int(sr != 0), cf=cf, of=of, af=af, pf=pf)

def flags_sub(a, b, bits=32):
    mask = (1 << bits) - 1
    result = (a - b) & mask
    cf = 1 if a < b else 0
    sa = a & (1 << (bits - 1)); sb = b & (1 << (bits - 1)); sr = result & (1 << (bits - 1))
    of = 1 if (sa != sb and sr != sa) else 0
    af = 1 if (a & 0xf) < (b & 0xf) else 0
    low = result & 0xff
    pf = 1 if bin(low).count('1') % 2 == 0 else 0
    return result, dict(zf=int(result == 0), sf=int(sr != 0), cf=cf, of=of, af=af, pf=pf)

for case_i in range(5):
    kind = random.choice([0, 1])
    a = random.choice([0, 1, 0x7fffffff, 0x80000000, 0xffffffff, random.getrandbits(32)])
    b = random.choice([0, 1, 0x7fffffff, 0x80000000, random.getrandbits(32)])
    result, f = flags_add(a, b) if kind == 0 else flags_sub(a, b)
    emit("        {")
    emit(f"            {kind}, {a}u, {b}u, {f['zf']}, {f['sf']}, {f['cf']}, {f['of']}, {f['af']}, {f['pf']}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) 记分板：RAW/WAW/WAR 冒险检测
#    kind: 0=issue(regDest, src1, src2)->stalls 1=complete(reg) 2=busy(reg)
# ---------------------------------------------------------------------------
emit("    // 记分板冒险检测")
emit("    struct SbOp { int kind; int dest; int s1; int s2; int expected; };")
emit("    struct SbCase { int regCount; int opCount; SbOp ops[24]; };")
emit("    inline constexpr SbCase SbCases[] = {")

def sim_scoreboard(n, spec):
    busy = [False] * n
    waiting = [None] * n   # 等待该寄存器写入的指令 id
    results = []
    for kind, dest, s1, s2 in spec:
        if kind == 0:
            stalls = 0
            for src in (s1, s2):
                if src >= 0 and busy[src]:
                    stalls += 1
            if busy[dest]:
                stalls += 1   # WAW
            results.append(stalls)
            busy[dest] = True
            waiting[dest] = 'pending'
        elif kind == 1:
            if dest >= 0:
                busy[dest] = False
                waiting[dest] = None
            results.append(0)
        else:
            results.append(1 if (dest >= 0 and busy[dest]) else 0)
    return results

for case_i in range(3):
    spec = []
    for _ in range(20):
        r = random.random()
        dest = random.randrange(8)
        s1 = random.randrange(8) if random.random() < 0.7 else -1
        s2 = random.randrange(8) if random.random() < 0.5 else -1
        if r < 0.6:
            spec.append((0, dest, s1, s2))
        elif r < 0.85:
            spec.append((1, dest, -1, -1))
        else:
            spec.append((2, dest, -1, -1))
    res = sim_scoreboard(8, spec)
    ops = [(spec[i][0], spec[i][1], spec[i][2], spec[i][3], res[i]) for i in range(len(spec))]
    emit("        {")
    emit(f"            8, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round163Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round163Vectors.h")
