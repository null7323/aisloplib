#!/usr/bin/env python3
"""第 291 轮 oracle：自相关音高检测（归一化自相关 + 抛物线插值）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round291_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Pt291Case { int count; float sampleRate; float minHz; float maxHz;")
emit("                       float trueHz; float samples[256]; float detected; };")
emit("    inline constexpr Pt291Case Pt291Cases[] = {")
import math
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

def r_at(x,lag):
    n=len(x); s=0.0;a=0.0;b=0.0
    for i in range(n-lag):
        s+=x[i]*x[i+lag]; a+=x[i]*x[i]; b+=x[i+lag]*x[i+lag]
    den=math.sqrt(a*b)
    return s/den if den>0 else 0.0

def detect(x,fs,lo,hi):
    n=len(x)
    minLag=max(2,int(fs/hi)); maxLag=min(n-2,int(fs/lo))
    values=[r_at(x,lag) for lag in range(minLag-1,maxLag+2)]
    best=max(values)
    if best<=0: return 0.0
    threshold=best*0.9
    bestLag=minLag-1+values.index(best)
    # 取第一个达到 0.9 倍峰值的局部峰，避免选到次谐波
    for lag in range(minLag,maxLag+1):
        r=r_at(x,lag)
        if r>=threshold and r>=r_at(x,lag-1) and r>=r_at(x,lag+1):
            bestLag=lag;break
    left=r_at(x,bestLag-1);middle=r_at(x,bestLag);right=r_at(x,bestLag+1)
    denom=left-2*middle+right
    refined=float(bestLag)
    if abs(denom)>1e-12:
        shift=0.5*(left-right)/denom
        if abs(shift)<1.0: refined=bestLag+shift
    return fs/refined if refined>0 else 0.0

CASES=[]
for hz,fs,n in ((440.0,8000.0,256),(220.0,8000.0,256),(1000.0,16000.0,256)):
    x=[math.sin(2*math.pi*hz*t/fs) for t in range(n)]
    CASES.append((n,fs,80.0,2000.0,hz,x))

for n,fs,lo,hi,true,x in CASES:
    d=detect(x,fs,lo,hi)
    emit("        {")
    emit(f"            {n}, {f(fs)}, {f(lo)}, {f(hi)}, {f(true)},")
    emit(f"            {{ {', '.join(f(v) for v in pad(x,256))} }},")
    emit(f"            {f(d)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round291Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round291Vectors.h")
