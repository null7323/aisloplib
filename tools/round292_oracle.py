#!/usr/bin/env python3
"""第 292 轮 oracle：重采样（线性 / 加窗 sinc）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round292_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Rs292Case { int inCount; int outCount; int taps;")
emit("                       float input[16]; float linear[32]; float sinc[32]; };")
emit("    inline constexpr Rs292Case Rs292Cases[] = {")
import math
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

def linear(x,n,m):
    out=[]
    for j in range(m):
        pos=j*(n-1)/(m-1) if m>1 else 0.0
        i0=int(math.floor(pos)); i1=min(i0+1,n-1); t=pos-i0
        out.append(x[i0]*(1-t)+x[i1]*t)
    return out
def sinc_filter(x,n,m,taps):
    out=[]
    half=taps//2
    for j in range(m):
        pos=j*(n-1)/(m-1) if m>1 else 0.0
        i0=int(math.floor(pos)); t=pos-i0
        s=0.0; wsum=0.0
        for k in range(-half+1,half+1):
            idx=i0+k
            if idx<0: idx=0
            if idx>=n: idx=n-1
            d=t-k
            sinc=1.0 if abs(d)<1e-9 else math.sin(math.pi*d)/(math.pi*d)
            w=0.5+0.5*math.cos(math.pi*d/half) if abs(d)<=half else 0.0
            c=sinc*w
            s+=x[idx]*c; wsum+=c
        out.append(s/wsum if abs(wsum)>1e-9 else x[i0])
    return out

CASES=[
 (4,8,4,[1,2,3,4]),
 (8,16,8,[float((i*3)%7) for i in range(8)]),
 (8,4,8,[float(i) for i in range(8)]),
 (6,12,4,[1,0,-1,1,0,-1]),
]
for n,m,taps,x in CASES:
    emit("        {")
    emit(f"            {n}, {m}, {taps},")
    emit(f"            {{ {', '.join(f(v) for v in pad(x,16))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(linear(x,n,m),32))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(sinc_filter(x,n,m,taps),32))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round292Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round292Vectors.h")
