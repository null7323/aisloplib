#!/usr/bin/env python3
"""第 279 轮 oracle：矩阵乘内核（朴素 / 分块 / SSE2 axpy 结果一致）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round279_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Mm279Case { int m; int k; int n; float a[36]; float b[36]; float c[36]; };")
emit("    inline constexpr Mm279Case Mm279Cases[] = {")

def mul(a,b,m,k,n):
    return [sum(a[i*k+p]*b[p*n+j] for p in range(k)) for i in range(m) for j in range(n)]
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

CASES=[
 (3,3,3,[float(i+1) for i in range(9)],[float((i*2)%7) for i in range(9)]),
 (4,6,4,[float((i*5)%11) for i in range(24)],[float((i*3)%13) for i in range(24)]),
 (6,4,6,[float((i*7)%17)-8 for i in range(24)],[float((i*11)%19)-9 for i in range(24)]),
]
for m,k,n,a,b in CASES:
    c=mul(a,b,m,k,n)
    emit("        {")
    emit(f"            {m}, {k}, {n},")
    emit(f"            {{ {', '.join(f(x) for x in pad(a,36))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(b,36))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(c,36))} }},")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round279Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round279Vectors.h")
