#!/usr/bin/env python3
"""第 166 轮 oracle：TOML 子集 / JSONPath / Brainfuck / Pratt 表达式。"""
import json
import random

random.seed(1662026)
out = []
def emit(s=""):
    assert isinstance(s, str), repr(s)
    out.append(s)

def cq(text):
    """C++ 字符串字面量（转义内部双引号）"""
    return chr(34) + text.replace(chr(34), chr(92)+chr(34)) + chr(34)

emit("// 由 tools/round166_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) TOML 子集解析：key = value（整数/布尔/字符串）
#    kind: 0=parse(lines...) 1=getInt(key) 2=getBool 3=getString
# ---------------------------------------------------------------------------
emit("    // TOML 子集（key=value）")
emit("    struct TpOp { int kind; const char* key; int expected; };")
emit("    struct TpCase { int lineCount; const char* lines[8]; int opCount; TpOp ops[12]; };")
emit("    inline constexpr TpCase TpCases[] = {")

TOML_CASES = [
    (["port = 8080", "debug = true", 'name = "server"'],
     [(1, "port", 8080), (2, "debug", 1), (3, "name", 1)]),
    (["count = 42", "flag = false", "ratio = 7"],
     [(1, "count", 42), (2, "flag", 0), (1, "missing", -1)]),
    (["x = 1", "y = 2", "z = 3"],
     [(1, "x", 1), (1, "y", 2), (1, "z", 3)]),
]
for lines, ops in TOML_CASES:
    emit("        {")
    emit(f"            {len(lines)}, {{ {', '.join(cq(l) for l in lines)} }}, {len(ops)}, {{ {', '.join('{ %d, ' % o[0] + cq(o[1]) + ', %d }' % o[2] for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) JSONPath：$.a.b[0].c 简单路径求值（真值 Python 字典遍历）
# ---------------------------------------------------------------------------
emit("    // JSONPath 子集")
emit("    struct JpCase { const char* json; const char* path; int expected; };")
emit("    inline constexpr JpCase JpCases[] = {")

def jsonpath(obj, path):
    assert path.startswith('$')
    cur = obj
    rest = path[1:]
    i = 0
    while i < len(rest):
        if rest[i] == '.':
            i += 1
            start = i
            while i < len(rest) and rest[i] not in '.[':
                i += 1
            key = rest[start:i]
            if not isinstance(cur, dict) or key not in cur:
                return None
            cur = cur[key]
        elif rest[i] == '[':
            end = rest.index(']', i)
            idx = int(rest[i+1:end])
            if not isinstance(cur, list) or idx >= len(cur):
                return None
            cur = cur[idx]
            i = end + 1
        else:
            return None
    return cur if isinstance(cur, (int, float)) else None

CASES = [
    ('{"a": {"b": [10, 20]}}', '$.a.b[1]'),
    ('{"x": 5, "y": 7}', '$.y'),
    ('{"a": [{"v": 3}]}', '$.a[0].v'),
    ('{"a": 1}', '$.b'),
]
for js, path in CASES:
    val = jsonpath(json.loads(js), path)
    expected = int(val) if val is not None else -1
    emit("        {")
    emit(f'            {cq(js)}, {cq(path)}, {expected}')
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) Brainfuck 解释器：简单程序输出字节和
# ---------------------------------------------------------------------------
emit("    // Brainfuck 解释器")
emit("    struct BfCase { const char* program; const char* input; int expectedChecksum; };")
emit("    inline constexpr BfCase BfCases[] = {")

def bf(program, inp):
    tape = [0] * 64
    ptr = 0
    ip = 0
    out = []
    # 括号配对
    pairs = {}
    stack = []
    for i, c in enumerate(program):
        if c == '[': stack.append(i)
        elif c == ']':
            j = stack.pop(); pairs[i] = j; pairs[j] = i
    inp_idx = 0
    steps = 0
    while ip < len(program) and steps < 10000:
        steps += 1
        c = program[ip]
        if c == '+': tape[ptr] = (tape[ptr] + 1) % 256
        elif c == '-': tape[ptr] = (tape[ptr] - 1) % 256
        elif c == '>': ptr = (ptr + 1) % 64
        elif c == '<': ptr = (ptr - 1) % 64
        elif c == '.': out.append(tape[ptr])
        elif c == ',':
            tape[ptr] = ord(inp[inp_idx]) if inp_idx < len(inp) else 0
            inp_idx += 1
        elif c == '[':
            if tape[ptr] == 0: ip = pairs[ip]
        elif c == ']':
            if tape[ptr] != 0: ip = pairs[ip]
        ip += 1
    return sum(out), out

PROGRAMS = [
    ('+++.>++++.<<.', ''),
    ('++++[>++<-]>.', ''),
    ('++[>+++<-]>+.', ''),
    ('>,.<.', 'AB'),
]
for prog, inp in PROGRAMS:
    checksum, byte_out = bf(prog, inp)
    emit("        {")
    emit(f'            "{prog}", "{inp}", {checksum}')
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) Pratt 表达式求值：+ - * / 与括号
# ---------------------------------------------------------------------------
emit("    // Pratt 表达式求值")
emit("    struct PrCase { const char* expr; int expected; };")
emit("    inline constexpr PrCase PrCases[] = {")

EXPRS = ["1+2*3", "(1+2)*3", "10-3-2", "2*3+4*5", "8/2+1", "((7))"]
for expr in EXPRS:
    # Python eval 作为独立真值（整数除法）
    val = eval(expr.replace('/', '//'))
    emit("        {")
    emit(f'            "{expr}", {val}')
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round166Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round166Vectors.h")
