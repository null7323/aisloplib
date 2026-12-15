#!/usr/bin/env python3
"""第 299 轮 oracle：噪声生成（xorshift32、白噪声、粉噪声、RMS 归一化）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round299_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Nz299Case { unsigned int seed; int count; float amplitude;")
emit("                       float white[16]; float pink[16]; float normalized[16]; float rmsAfter; };")
emit("    inline constexpr Nz299Case Nz299Cases[] = {")
def f(v): return ('%.6ff' % v)
MASK=0xFFFFFFFF
def next_state(x):
    x ^= (x << 13) & MASK
    x ^= (x >> 17)
    x ^= (x << 5) & MASK
    return x & MASK
def uniform(x): return ((x >> 8) & 0xFFFFFF) / 16777216.0
def white_seq(seed,n,amp):
    x=seed;out=[]
    for _ in range(n):
        x=next_state(x)
        out.append((2.0*uniform(x)-1.0)*amp)
    return out,x
def pink_seq(seed,n,amp):
    x=seed;b0=b1=b2=0.0;out=[]
    for _ in range(n):
        x=next_state(x)
        w=2.0*uniform(x)-1.0
        b0=0.99765*b0+w*0.0990460
        b1=0.96300*b1+w*0.2965164
        b2=0.57000*b2+w*1.0526913
        out.append((b0+b1+b2+w*0.1848)*amp)
    return out
def rms(x): return (sum(v*v for v in x)/len(x))**0.5

CASES=[(12345,16,1.0),(1,16,0.5),(0xDEADBEEF,16,2.0)]
for seed,n,amp in CASES:
    w,_=white_seq(seed,n,amp)
    p=pink_seq(seed,n,amp)
    r=rms(w)
    norm=[v/r if r>0 else 0.0 for v in w]
    emit("        {")
    emit(f"            {seed}u, {n}, {f(amp)},")
    emit(f"            {{ {', '.join(f(v) for v in w)} }},")
    emit(f"            {{ {', '.join(f(v) for v in p)} }},")
    emit(f"            {{ {', '.join(f(v) for v in norm)} }},")
    emit(f"            {f(rms(norm))}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round299Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round299Vectors.h")
