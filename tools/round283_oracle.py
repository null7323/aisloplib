#!/usr/bin/env python3
"""第 283 轮 oracle：FFT（radix-2 正变换 / 逆变换 / 幅度谱）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round283_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Fft283Case { int n; float real[16]; float imag[16];")
emit("                       float outReal[16]; float outImag[16]; float magnitude[16]; };")
emit("    inline constexpr Fft283Case Fft283Cases[] = {")

import cmath, math
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

CASES=[
 (8,[1,0,0,0,0,0,0,0],[0]*8),
 (8,[1,1,1,1,1,1,1,1],[0]*8),
 (16,[float((i*3)%7) for i in range(16)],[float((i*5)%3) for i in range(16)]),
 (4,[1,2,3,4],[0,0,0,0]),
]
for n,re,im in CASES:
    outR=[];outI=[]
    for k in range(n):
        s=0j
        for t in range(n):
            s+=(re[t]+1j*im[t])*cmath.exp(-2j*math.pi*k*t/n)
        outR.append(s.real);outI.append(s.imag)
    mag=[math.hypot(outR[i],outI[i]) for i in range(n)]
    emit("        {")
    emit(f"            {n},")
    emit(f"            {{ {', '.join(f(x) for x in pad(re,16))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(im,16))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(outR,16))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(outI,16))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(mag,16))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round283Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round283Vectors.h")
