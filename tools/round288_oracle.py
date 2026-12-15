#!/usr/bin/env python3
"""第 288 轮 oracle：窗函数（矩形/Hann/Hamming/Blackman/Blackman-Harris）+ 相干增益。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round288_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Wn288Case { int kind; int count; float coef[16]; float data[16]; float applied[16];")
emit("                       float coherentGain; };")
emit("    inline constexpr Wn288Case Wn288Cases[] = {")
import math
PI=math.pi
def coef(kind,i,n):
    if n<=1: return 1.0
    x=2.0*PI*i/(n-1)
    if kind==0: return 1.0
    if kind==1: return 0.5*(1-math.cos(x))
    if kind==2: return 0.54-0.46*math.cos(x)
    if kind==3: return 0.42-0.5*math.cos(x)+0.08*math.cos(2*x)
    return 0.35875-0.48829*math.cos(x)+0.14128*math.cos(2*x)-0.01168*math.cos(3*x)
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

CASES=[
 (1,8,[1.0]*8),
 (2,8,[1.0]*8),
 (3,8,[float(i+1) for i in range(8)]),
 (4,8,[float(i%3) for i in range(8)]),
 (0,8,[float(i) for i in range(8)]),
 (1,1,[2.0]),
]
for kind,n,data in CASES:
    cs=[coef(kind,i,n) for i in range(n)]
    applied=[data[i]*cs[i] for i in range(n)]
    gain=sum(cs)/n
    emit("        {")
    emit(f"            {kind}, {n},")
    emit(f"            {{ {', '.join(f(x) for x in pad(cs,16))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(data,16))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(applied,16))} }},")
    emit(f"            {f(gain)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round288Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round288Vectors.h")
