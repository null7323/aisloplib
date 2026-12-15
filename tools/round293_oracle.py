#!/usr/bin/env python3
"""第 293 轮 oracle：信号统计（RMS、峰值、peak-to-peak、过零率、dBFS、包络）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round293_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Sg293Case { int count; int window; float samples[16]; float rms; float peak;")
emit("                       float peakToPeak; float zcr; float dbfs; float envelope[16]; };")
emit("    inline constexpr Sg293Case Sg293Cases[] = {")
import math
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

CASES=[
 ([1,-1,1,-1,1,-1,1,-1],2),
 ([0.5,0.5,-0.5,-0.5,0.0,1.0,-1.0,0.25],3),
 ([0.0]*8,2),
 ([0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8],4),
]
for x,window in CASES:
    n=len(x)
    rms=math.sqrt(sum(v*v for v in x)/n)
    peak=max(abs(v) for v in x)
    ptp=max(x)-min(x)
    zc=sum(1 for i in range(1,n) if (x[i-1]<0<=x[i]) or (x[i-1]>=0>x[i]))
    zcr=zc/(n-1) if n>1 else 0.0
    dbfs=20*math.log10(peak) if peak>0 else -120.0
    env=[]
    half=window//2
    for i in range(n):
        lo=max(0,i-half); hi=min(n-1,i+half)
        env.append(max(abs(x[j]) for j in range(lo,hi+1)))
    emit("        {")
    emit(f"            {n}, {window},")
    emit(f"            {{ {', '.join(f(v) for v in pad(x,16))} }},")
    emit(f"            {f(rms)}, {f(peak)}, {f(ptp)}, {f(zcr)}, {f(dbfs)},")
    emit(f"            {{ {', '.join(f(v) for v in pad(env,16))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round293Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round293Vectors.h")
