#!/usr/bin/env python3
"""第 145 轮独立 oracle：Pipeline / ECC / MemoryInterleave / PersistentQueue /
LyndonFactorization / ContinuedFraction。"""
import random
from fractions import Fraction

random.seed(1452026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round145_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python 独立模拟 / 数学定义暴力验证，与 C++ 实现完全独立。")
emit("// 重新生成：python tools/round145_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) PipelineSimulator：5 级顺序流水线，无旁路 + taken 分支 2 周期冲刷。
#    latency: ALU=2, LOAD=3（结果到 WB 末可用）；惩罚 = max(0, latency-1-gap)
#    总周期 = n + 4 + Σ惩罚 + 2×分支数
# ---------------------------------------------------------------------------
emit("    // 5 级流水线冒险统计")
emit("    // op: 0=ALU 1=LOAD 2=STORE 3=BRANCH_TAKEN; dep = 依赖的指令下标（-1 无）")
emit("    struct PipeInsn { int op; int dep; };")
emit("    struct PipeCase { int count; PipeInsn insns[24]; int expectedCycles; int stalls; int flushes; };")
emit("    inline constexpr PipeCase PipeCases[] = {")

def sim_pipeline(insns):
    # insns: list of (op, dep)
    latency = {0: 2, 1: 3, 2: 1, 3: 1}
    issue = [0] * len(insns)
    stalls = 0
    for i, (op, dep) in enumerate(insns):
        base = issue[i - 1] + 1 if i > 0 else 1
        need = base
        if dep >= 0 and dep < i:
            ready = issue[dep] + latency[insns[dep][0]]
            if ready > need:
                stalls += ready - need
                need = ready
        issue[i] = need
    flushes = 2 * sum(1 for op, _ in insns if op == 3)
    # 最后一条走完 5 级：issue[-1] 是 ID，之后还需 EX/MEM/WB 3 级
    total = issue[-1] + 4 + 2 * sum(1 for op, _ in insns if op == 3)
    return total, stalls, flushes

for case_i in range(4):
    n = random.randint(8, 14)
    insns = []
    for i in range(n):
        op = random.choice([0, 0, 0, 1, 2, 3])
        dep = -1
        if random.random() < 0.6 and i > 0:
            dep = random.randint(max(0, i - 4), i - 1)
        insns.append((op, dep))
    total, stalls, flushes = sim_pipeline(insns)
    emit("        {")
    emit(f"            {n}, {{ {', '.join('{ %d, %d }' % x for x in insns)} }}, {total}, {stalls}, {flushes}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) EccSimulator：SECDED (32,26) 汉明码（装在 UInt32 里，避开 MSVC 无 __int128）。
#    位 0 = 整体奇偶；位 1,2,4,8,16 = 汉明校验；其余 26 位放数据。
# ---------------------------------------------------------------------------
emit("    // SECDED 32/26 汉明码")
emit("    // kind: 0=encode(data)->codeword 1=decode(codeword)->data 2=singleErr 3=doubleErr")
emit("    struct EccOp { int kind; unsigned int input; unsigned int expected; };")
emit("    struct EccCase { int opCount; EccOp ops[48]; };")
emit("    inline constexpr EccCase EccCases[] = {")

CHECK_POS = [1, 2, 4, 8, 16]

def ecc_encode(data):   # data: 26 bits
    code = 0
    di = 0
    for pos in range(1, 32):
        if pos & (pos - 1) == 0:
            continue
        if (data >> di) & 1:
            code |= (1 << pos)
        di += 1
    for p in CHECK_POS:
        parity = 0
        for pos in range(1, 32):
            if (pos & p) and pos != p:
                if (code >> pos) & 1:
                    parity ^= 1
        if parity:
            code |= (1 << p)   # p 是位置编号，需左移
    if bin(code).count("1") & 1:
        code |= 1
    return code

def ecc_decode(code):
    syndrome = 0
    for p in CHECK_POS:
        parity = 0
        for pos in range(1, 32):
            if pos & p:
                if (code >> pos) & 1:
                    parity ^= 1
        if parity:
            syndrome |= p   # p = 2^k，syndrome 直接是错误位置编号
    total_parity = bin(code).count("1") & 1
    single = (syndrome != 0 and total_parity == 1)
    double = (syndrome != 0 and total_parity == 0)
    corrected = code
    if single:
        corrected ^= (1 << syndrome)
    data = 0
    di = 0
    for pos in range(1, 32):
        if pos & (pos - 1) == 0:
            continue
        if (corrected >> pos) & 1:
            data |= (1 << di)
        di += 1
    return data, single, double

for case_i in range(3):
    ops = []
    for _ in range(18):
        data = random.getrandbits(26)
        code = ecc_encode(data)
        r = random.random()
        if r < 0.5:
            ops.append((0, data, code))
        elif r < 0.75:
            bit = random.randint(0, 31)
            corrupted = code ^ (1 << bit)
            d, single, double = ecc_decode(corrupted)
            ops.append((1, corrupted, d))
            ops.append((2, corrupted, 1 if single else 0))
            ops.append((3, corrupted, 1 if double else 0))
        else:
            b1 = random.randint(0, 31)
            b2 = random.randint(0, 31)
            corrupted = code ^ (1 << b1) ^ (1 << b2)
            d, single, double = ecc_decode(corrupted)
            ops.append((2, corrupted, 1 if single else 0))
            ops.append((3, corrupted, 1 if double else 0))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %du, %du }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) MemoryInterleave：低位交织拆分 channel/rank/offset。
# ---------------------------------------------------------------------------
emit("    // 地址交织拆分")
emit("    struct MiCase { int channelBits; int rankBits; int addressCount; unsigned int addresses[24]; unsigned int channels[24]; unsigned int ranks[24]; unsigned int offsets[24]; };")
emit("    inline constexpr MiCase MiCases[] = {")
for ch_bits, rk_bits in [(1, 1), (2, 1), (2, 2)]:
    adds = [random.randrange(0, 1 << 20) for _ in range(20)]
    def split(a):
        offset = a & 0xFF
        channel = (a >> 8) & ((1 << ch_bits) - 1)
        rank = (a >> (8 + ch_bits)) & ((1 << rk_bits) - 1)
        return channel, rank, offset
    ch = [split(a)[0] for a in adds]
    rk = [split(a)[1] for a in adds]
    of = [split(a)[2] for a in adds]
    emit("        {")
    emit(f"            {ch_bits}, {rk_bits}, {len(adds)}, {{ {', '.join(str(a) for a in adds)} }},")
    emit(f"            {{ {', '.join(str(x) for x in ch)} }}, {{ {', '.join(str(x) for x in rk)} }}, {{ {', '.join(str(x) for x in of)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")

with open("tests/Round145Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round145Vectors.h")
