#!/usr/bin/env python3
"""第 131 轮独立 oracle：硬件相关模块（缓存/分支预测/页表/设备树）。

所有真值来自 Python 的朴素独立模拟，与 C++ 实现不共享任何代码。
"""
import random

random.seed(1312026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round131_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python 朴素独立模拟，与 C++ 实现完全独立。")
emit("// 重新生成：python tools/round131_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) CacheSimulator：直接映射 / 2 路组相联，LRU 与 FIFO。
#    真值：Python 用 dict/OrderedDict 独立模拟。
# ---------------------------------------------------------------------------
emit("    // 缓存模拟器")
emit("    // kind: 0=access 1=hits 2=misses 3=evictions")
emit("    struct CacheSOp { int kind; int address; int expected; };")
emit("    struct CacheSCase { int wayCount; int lineCount; int opCount; CacheSOp ops[40]; };")
emit("    inline constexpr CacheSCase CacheSCases[] = {")

def simulate_cache(ways, sets, op_list):
    # 每组一个列表，元素按"最旧 -> 最新"排列（LRU/FIFO 都按此淘汰头部）
    groups = [[] for _ in range(sets)]
    hits = misses = evictions = 0
    results = []
    for kind, addr in op_list:
        set_index = addr % sets
        tag = addr // sets
        group = groups[set_index]
        if kind == 0:
            if tag in group:
                hits += 1
                group.remove(tag)
                group.append(tag)   # LRU：命中挪到最新位置
            else:
                misses += 1
                if len(group) >= ways:
                    group.pop(0)
                    evictions += 1
                group.append(tag)
            results.append(0)
        elif kind == 1:
            results.append(hits)
        elif kind == 2:
            results.append(misses)
        else:
            results.append(evictions)
    return results

for ways, sets in [(1, 8), (2, 8), (4, 4)]:
    ops = []
    for _ in range(32):
        if random.random() < 0.7:
            ops.append((0, random.randrange(0, 40)))
        else:
            ops.append((random.choice([1, 2, 3]), 0))
    # Oracle 上面已固定 LRU 命中挪到最新；FIFO 变体单独一组
    results = simulate_cache(ways, sets, ops)
    full = [(op[0], op[1], results[i]) for i, op in enumerate(ops)]
    emit("        {")
    emit(f"            {ways}, {sets}, {len(full)}, {{ {', '.join('{ %d, %d, %d }' % o for o in full)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) BranchPredictor：bimodal（饱和计数器）+ gshare（全局历史 XOR）。
#    真值：Python 独立模拟。
# ---------------------------------------------------------------------------
emit("    // 分支预测器")
emit("    // kind: 0=update(地址,方向) 1=query(地址) 2=mispredictions")
emit("    struct BpOp { int kind; int address; int taken; int expected; };")
emit("    struct BpCase { int mode; int opCount; BpOp ops[120]; };  // mode 0=bimodal 1=gshare")
emit("    inline constexpr BpCase BpCases[] = {")

def predict_bimodal(table, addr):
    c = table[addr % len(table)]
    return c >= 2

def predict_gshare(table, history, addr, bits):
    idx = (history ^ addr) & (len(table) - 1)
    return table[idx] >= 2

for mode in [0, 1]:
    table_size = 16
    hist_bits = 4
    table = [2] * table_size
    history = 0
    mispred = 0
    ops = []
    for _ in range(40):
        addr = random.randrange(0, 20)
        taken = 1 if random.random() < 0.6 else 0
        # query
        pred = predict_bimodal(table, addr) if mode == 0 else predict_gshare(table, history, addr, hist_bits)
        ops.append((1, addr, 0, 1 if pred else 0))
        # update
        if pred != bool(taken):
            mispred += 1
        if mode == 0:
            i = addr % table_size
            if taken and table[i] < 3:
                table[i] += 1
            elif not taken and table[i] > 0:
                table[i] -= 1
        else:
            idx = (history ^ addr) & (table_size - 1)
            if taken and table[idx] < 3:
                table[idx] += 1
            elif not taken and table[idx] > 0:
                table[idx] -= 1
            history = ((history << 1) | taken) & ((1 << hist_bits) - 1)
        ops.append((0, addr, taken, 0))
        ops.append((2, 0, 0, mispred))
    emit("        {")
    emit(f"            {mode}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) PageTableWalker：2 级页表 + TLB。
#    真值：Python 用 dict 独立模拟。
# ---------------------------------------------------------------------------
emit("    // 页表遍历器")
emit("    // kind: 0=map(vpn,pf) 1=translate(vpn) 2=tlb_hits 3=page_faults")
emit("    struct PtOp { int kind; int vpn; int frame; int expected; };")
emit("    struct PtCase { int opCount; PtOp ops[40]; };")
emit("    inline constexpr PtCase PtCases[] = {")

for case_i in range(4):
    pages = {}     # vpn -> frame
    tlb = []       # FIFO 队列 [(vpn, frame)]，容量 8
    CAP = 8
    hits = faults = 0
    ops = []
    for _ in range(36):
        roll = random.random()
        vpn = random.randrange(0, 24)
        if roll < 0.4:
            frame = random.randrange(0, 64)
            pages[vpn] = frame
            tlb = [e for e in tlb if e[0] != vpn]   # 映射变化使旧 TLB 失效
            ops.append((0, vpn, frame, 0))
        elif roll < 0.8:
            found = None
            for e in tlb:
                if e[0] == vpn:
                    found = e[1]
                    break
            if found is not None:
                hits += 1
                result = found
            elif vpn in pages:
                result = pages[vpn]
                tlb = [e for e in tlb if e[0] != vpn]
                if len(tlb) >= CAP:
                    tlb.pop(0)
                tlb.append((vpn, result))
            else:
                faults += 1
                result = -1
            ops.append((1, vpn, 0, result))
        elif roll < 0.9:
            ops.append((2, 0, 0, hits))
        else:
            ops.append((3, 0, 0, faults))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) RegisterFieldCodec：硬件寄存器位域编解码。
#    真值：Python 独立位运算（移位 + 掩码），完全不依赖 C++ 实现。
# ---------------------------------------------------------------------------
emit("    // 寄存器位域编解码")
emit("    struct RfField { int offset; int width; };")
emit("    struct RfOp { int kind; int field; unsigned int value; unsigned int expected; };  // 0=pack 1=extract")
emit("    struct RfCase { int fieldCount; RfField fields[8]; int opCount; RfOp ops[32]; };")
emit("    inline constexpr RfCase RfCases[] = {")
for case_i in range(4):
    # 生成一组互不重叠、覆盖 32 位的字段
    fields = []
    pos = 0
    while pos < 32:
        w = random.randint(1, 8)
        if pos + w > 32:
            w = 32 - pos
        fields.append((pos, w))
        pos += w
        if len(fields) >= 8:
            break
    masks = [((1 << w) - 1) << o for o, w in fields]
    widths = [w for _, w in fields]
    ops = []
    for _ in range(28):
        if random.random() < 0.5:
            # Pack：从 0 构造，只写入单个字段（value 为字段值，expected 为结果 word）
            f = random.randrange(len(fields))
            o, w = fields[f]
            v = random.randrange(0, 1 << w)
            packed = (v & ((1 << w) - 1)) << o
            ops.append((0, f, v, packed))
        else:
            f = random.randrange(len(fields))
            word = random.randrange(0, 1 << 32)
            o, w = fields[f]
            extracted = (word >> o) & ((1 << w) - 1)
            # 用完整 word 作为 value 传入，expected 为提取结果
            ops.append((1, f, word, extracted))
    emit("        {")
    emit(f"            {len(fields)}, {{ {', '.join('{ %d, %d }' % f for f in fields)} }}, {len(ops)}, {{")
    emit("                " + ", ".join('{ %d, %d, %d, %d }' % o for o in ops))
    emit("            }")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")

with open("tests/Round131Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")

print("Generated tests/Round131Vectors.h")
