#!/usr/bin/env python3
"""第 290 轮 oracle：实数 FFT（N 点实信号 → N/2+1 复数谱）与逆变换。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round290_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Rf290Case { int n; float input[16]; float outReal[9]; float outImag[9]; };")
emit("    inline constexpr Rf290Case Rf290Cases[] = {")
import cmath, math
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))
CASES=[
 (8,[1,2,3,4,5,6,7,8]),
 (8,[1,0,0,0,0,0,0,0]),
 (16,[float((i*3)%7)-3 for i in range(16)]),
 (8,[0.5,-0.5,0.5,-0.5,0.5,-0.5,0.5,-0.5]),
]
for n,x in CASES:
    bins=n//2+1
    R=[];I=[]
    for k in range(bins):
        s=0j
        for t in range(n): s+=x[t]*cmath.exp(-2j*math.pi*k*t/n)
        R.append(s.real);I.append(s.imag)
    emit("        {")
    emit(f"            {n},")
    emit(f"            {{ {', '.join(f(v) for v in pad(x,16))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(R,9))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(I,9))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round290Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round290Vectors.h")
