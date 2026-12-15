#!/usr/bin/env python3
"""第 294 轮 oracle：DCT-II / DCT-III（正交归一化）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round294_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Dc294Case { int n; float input[16]; float dct[16]; };")
emit("    inline constexpr Dc294Case Dc294Cases[] = {")
import math
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

def dct2(x):
    n=len(x)
    out=[]
    for k in range(n):
        s=0.0
        for i in range(n):
            s+=x[i]*math.cos(math.pi*(i+0.5)*k/n)
        scale=math.sqrt(1.0/n) if k==0 else math.sqrt(2.0/n)
        out.append(scale*s)
    return out

CASES=[
 [1,2,3,4],
 [1,0,0,0,0,0,0,0],
 [float((i*3)%7)-3 for i in range(8)],
 [0.5]*4,
]
for x in CASES:
    emit("        {")
    emit(f"            {len(x)},")
    emit(f"            {{ {', '.join(f(v) for v in pad(x,16))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(dct2(x),16))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round294Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round294Vectors.h")
