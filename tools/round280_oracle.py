#!/usr/bin/env python3
"""第 280 轮 oracle：向量距离内核（点积 / 平方 L2 / L1 / 余弦 / 最近邻）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round280_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Vd280Case { int dims; float a[8]; float b[8]; float dataset[32];")
emit("                      float dot; float sqL2; float l1; float cosine; int nearest; };")
emit("    inline constexpr Vd280Case Vd280Cases[] = {")

import math
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

CASES=[
 (8,[1,2,3,4,5,6,7,8],[8,7,6,5,4,3,2,1],
  [1,2,3,4,5,6,7,8, 8,7,6,5,4,3,2,1, 0,0,0,0,0,0,0,0, 2,2,2,2,2,2,2,2]),
 (8,[0.5,-0.5,1.5,2.5,-1.0,0.0,3.0,1.0],[0.5,-0.5,1.5,2.5,-1.0,0.0,3.0,1.0],
  [1,1,1,1,1,1,1,1, 0,0,0,0,0,0,0,0, 0.5,-0.5,1.5,2.5,-1.0,0.0,3.0,1.0, 5,5,5,5,5,5,5,5]),
 (8,[0,0,0,0,0,0,0,0],[1,1,1,1,1,1,1,1],
  [1,0,0,0,0,0,0,0, 0,1,0,0,0,0,0,0, 0,0,1,0,0,0,0,0, 1,1,1,1,1,1,1,1]),
]
for dims,a,b,ds in CASES:
    dot=sum(x*y for x,y in zip(a,b))
    sq=sum((x-y)**2 for x,y in zip(a,b))
    l1=sum(abs(x-y) for x,y in zip(a,b))
    na=math.sqrt(sum(x*x for x in a)); nb=math.sqrt(sum(x*x for x in b))
    cos=dot/(na*nb) if na>0 and nb>0 else 0.0
    rows=4
    best=0;bestd=None
    for r in range(rows):
        row=ds[r*dims:(r+1)*dims]
        d=sum((x-y)**2 for x,y in zip(a,row))
        if bestd is None or d<bestd: bestd=d;best=r
    emit("        {")
    emit(f"            {dims},")
    emit(f"            {{ {', '.join(f(x) for x in pad(a,8))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(b,8))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(ds,32))} }},")
    emit(f"            {f(dot)}, {f(sq)}, {f(l1)}, {f(cos)}, {best}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round280Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round280Vectors.h")
