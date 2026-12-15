#!/usr/bin/env python3
"""第 287 轮 oracle：FFT 卷积（重叠相加）与直算卷积对拍。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round287_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Fc287Case { int signalLength; int kernelLength; int outputLength;")
emit("                       float signal[24]; float kernel[8]; float expected[32]; };")
emit("    inline constexpr Fc287Case Fc287Cases[] = {")
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

CASES=[
 ([1,2,3,4,5,6,7,8],[1,1,1,1]),
 ([1,0,-1,2,0,3,-2,1,0,4],[0.25,0.5,0.25]),
 ([float(i%5)-2 for i in range(20)],[1,-2,3]),
]
for sig,ker in CASES:
    L,K=len(sig),len(ker)
    n=L+K-1
    exp=[]
    for i in range(n):
        s=0.0
        for k in range(K):
            if 0<=i-k<L: s+=sig[i-k]*ker[k]
        exp.append(s)
    emit("        {")
    emit(f"            {L}, {K}, {n},")
    emit(f"            {{ {', '.join(f(x) for x in pad(sig,24))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(ker,8))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(exp,32))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round287Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round287Vectors.h")
