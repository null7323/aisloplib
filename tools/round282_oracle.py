#!/usr/bin/env python3
"""第 282 轮 oracle：归一化内核（稳定 softmax / layer norm）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round282_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Nn282Case { int dims; float eps; float input[8]; float gamma[8]; float beta[8];")
emit("                       float softmax[8]; float layerNorm[8]; float mean; float variance; };")
emit("    inline constexpr Nn282Case Nn282Cases[] = {")

import math
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

CASES=[
 (8,[1,2,3,4,5,6,7,8],[1,1,1,1,1,1,1,1],[0,0,0,0,0,0,0,0],1e-5),
 (8,[1000,1001,999,1002,998,1000,1003,997],[1,2,3,4,5,6,7,8],[0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8],1e-5),
 (4,[-1.5,0.5,2.5,-0.5],[2,2,2,2],[1,1,1,1],1e-5),
]
for dims,x,gamma,beta,eps in CASES:
    m=max(x[:dims])
    ex=[math.exp(v-m) for v in x[:dims]]
    s=sum(ex)
    soft=[v/s for v in ex]
    mean=sum(x[:dims])/dims
    var=sum((v-mean)**2 for v in x[:dims])/dims
    ln=[(x[i]-mean)/math.sqrt(var+eps)*gamma[i]+beta[i] for i in range(dims)]
    emit("        {")
    emit(f"            {dims}, {f(eps)},")
    emit(f"            {{ {', '.join(f(v) for v in pad(x,8))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(gamma,8))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(beta,8))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(soft,8))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(ln,8))} }},")
    emit(f"            {f(mean)}, {f(var)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round282Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round282Vectors.h")
