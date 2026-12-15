#!/usr/bin/env python3
"""第 298 轮 oracle：重叠保留（overlap-save）分块卷积。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round298_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Os298Case { int signalLength; int kernelLength; int blockSize; int outputLength;")
emit("                       float signal[32]; float kernel[8]; float expected[40]; };")
emit("    inline constexpr Os298Case Os298Cases[] = {")
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

CASES=[
 ([1,2,3,4,5,6,7,8],[1,1,1,1],4),
 ([1,0,-1,2,0,3,-2,1,0,4],[0.25,0.5,0.25],4),
 ([float(i%5)-2 for i in range(20)],[1,-2,3],8),
]
for sig,ker,B in CASES:
    L,K=len(sig),len(ker)
    n=L+K-1
    exp=[]
    for i in range(n):
        s=0.0
        for k in range(K):
            if 0<=i-k<L: s+=sig[i-k]*ker[k]
        exp.append(s)
    emit("        {")
    emit(f"            {L}, {K}, {B}, {n},")
    emit(f"            {{ {', '.join(f(v) for v in pad(sig,32))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(ker,8))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(exp,40))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round298Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round298Vectors.h")
