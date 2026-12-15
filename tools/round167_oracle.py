#!/usr/bin/env python3
"""第 167 轮 oracle：LEB128 / WASM 模块解码 / 校验 / 解释器。"""
import random

random.seed(1672026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round167_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) LEB128 无符号/有符号编解码
# ---------------------------------------------------------------------------
emit("    // LEB128 编解码")
emit("    struct LbCase { int count; unsigned int values[10]; int byteCounts[10]; unsigned char bytes[10][6]; };")
emit("    inline constexpr LbCase LbCases[] = {")

def uleb(v):
    b = bytearray()
    while True:
        x = v & 0x7f
        v >>= 7
        if v: b.append(x | 0x80)
        else: b.append(x); break
    return bytes(b)

for case_i in range(3):
    vals = [0, 1, 127, 128, 300, 16384, 100000, 0x7fffffff, random.randrange(0, 1 << 20), random.randrange(0, 1 << 24)]
    encs = [uleb(v) for v in vals]
    padded = [list(e) + [0] * (6 - len(e)) for e in encs]
    emit("        {")
    emit(f"            {len(vals)}, {{ {', '.join(str(v) for v in vals)} }}, {{ {', '.join(str(len(e)) for e in encs)} }},")
    emit("            { " + ", ".join("{ " + ", ".join(str(x) for x in e) + " }" for e in padded) + " }")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) WASM 最小模块解码：magic/version/type/func/code
#    手工构造 4 个模块字节序列
# ---------------------------------------------------------------------------
emit("    // WASM 模块头解码")
emit("    struct WasmModCase { int byteCount; unsigned char bytes[48]; int valid; int funcCount; int typeCount; };")
emit("    inline constexpr WasmModCase WasmModCases[] = {")

def leb(v):
    b = bytearray()
    while True:
        x = v & 0x7f; v >>= 7
        if v: b.append(x | 0x80)
        else: b.append(x); break
    return bytes(b)

def module(func_count):
    # magic + version + type section(1 func ()->i32) + func section + code section
    m = bytearray(b'\x00asm\x01\x00\x00\x00')
    # type section: id=1, size=7? payload: count=1, 0x60,0,1,0x7f
    payload = bytes([1, 0x60, 0, 1, 0x7f])
    m += bytes([1]) + leb(len(payload)) + payload
    # func section: count N, each typeidx 0
    fp = bytes([func_count]) + bytes([0] * func_count)
    m += bytes([3]) + leb(len(fp)) + fp
    # code section
    body = bytes([0, 0x41, 0x2a, 0x0b])  # locals=0, i32.const 42, end
    cp = bytes([func_count]) + b''.join(leb(len(body)) + body for _ in range(func_count))
    m += bytes([10]) + leb(len(cp)) + cp
    return bytes(m)

for num in [1, 2, 3]:
    m = module(num)
    padded = list(m) + [0] * (48 - len(m))
    emit("        {")
    emit(f"            {len(m)}, {{ {', '.join(str(b) for b in padded)} }}, 1, {num}, 1")
    emit("        },")
# 非法 magic
emit("        { 8, { 1, 2, 3, 4, 1, 0, 0, 0 }, 0, 0, 0 },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) WASM 校验：栈深度规则（i32.const + i32.add + end）
#    kind: 0=const 1=add 2=end -> 期望操作后的栈深度
# ---------------------------------------------------------------------------
emit("    // WASM 栈校验")
emit("    struct WvOp { int kind; int expectedDepth; int expectedValid; };")
emit("    struct WvCase { int opCount; WvOp ops[10]; };")
emit("    inline constexpr WvCase WvCases[] = {")

def wasm_stack(spec):
    depth = 0
    valid = True
    results = []
    for k in spec:
        if k == 0: depth += 1
        elif k == 1:
            if depth < 2: valid = False
            else: depth -= 1
        else:  # end
            pass
        results.append((depth, valid))
    return results

SPECS = [
    [0, 0, 1, 2],
    [0, 1, 2],
    [1, 0, 2],
    [0, 0, 0, 1, 1, 2],
]
for spec in SPECS:
    res = wasm_stack(spec)
    ops = [(spec[i], res[i][0], 1 if res[i][1] else 0) for i in range(len(spec))]
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) WASM 迷你解释器：仅 i32.const / i32.add / i32.sub / end
# ---------------------------------------------------------------------------
emit("    // WASM 迷你解释器")
emit("    struct WiCase { int byteCount; unsigned char bytes[12]; int expected; };")
emit("    inline constexpr WiCase WiCases[] = {")

def code(*ops):
    b = bytearray([0])  # locals=0
    for op in ops:
        if isinstance(op, tuple):
            b += bytes([op[0]]) + uleb(op[1])
        else:
            b.append(op)
    b.append(0x0b)
    return bytes(b)

PROGS = [
    code((0x41, 40), (0x41, 2), 0x6a),          # 42
    code((0x41, 10), (0x41, 3), 0x6b),          # 7
    code((0x41, 5), (0x41, 6), 0x6a, (0x41, 1), 0x6b),  # 10
]
def wasm_interp(b):
    stack = []
    i = 0
    # skip locals decl
    while i < len(b) and b[i] == 0: i += 1
    while i < len(b):
        op = b[i]; i += 1
        if op == 0x0b: break
        if op == 0x41:
            val = 0; shift = 0
            while i < len(b):
                x = b[i]; i += 1
                val |= (x & 0x7f) << shift
                if not (x & 0x80): break
                shift += 7
            stack.append(val)
        elif op == 0x6a:
            rhs = stack.pop(); lhs = stack.pop(); stack.append(lhs + rhs)
        elif op == 0x6b:
            rhs = stack.pop(); lhs = stack.pop(); stack.append(lhs - rhs)
    return stack[0] if stack else 0

for program in PROGS:
    padded = list(program) + [0] * (12 - len(program))
    emit("        {")
    emit(f"            {len(program)}, {{ {', '.join(str(b) for b in padded)} }}, {wasm_interp(program)}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round167Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round167Vectors.h")
