#!/usr/bin/env python3
"""第 324 批 oracle（三）：学习率调度（常量/阶梯/指数/余弦/预热）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round324c_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Lr324Case { int kind; unsigned long long step; double base; double minRate;")
emit("                       unsigned int stepSize; double gamma; unsigned long long warmup; double rate; };")
emit("    inline constexpr Lr324Case Lr324Cases[] = {")
import math
def f(v): return ('%.8f' % v)

def rate(kind,step,base,minimum,stepSize,gamma,warmup):
    if kind==0: return base
    if kind==1: return base*(gamma**(step//stepSize))
    if kind==2: return max(minimum,base*(gamma**step))
    if kind==3: return minimum+0.5*(base-minimum)*(1+math.cos(math.pi*min(step,1000)/1000))
    if kind==4:
        if warmup and step<warmup: return base*(step+1)/warmup
        return base
    if warmup and step<warmup: return base*(step+1)/warmup
    p=min(step-warmup,1000)/1000
    return minimum+0.5*(base-minimum)*(1+math.cos(math.pi*p))

CASES=[]
for kind in range(6):
    for step in (0,1,5,10,100):
        CASES.append((kind,step,0.1,0.001,10,0.5,5))
for kind,step,base,mini,ss,gamma,warm in CASES:
    emit("        {")
    emit(f"            {kind}, {step}ull, {f(base)}, {f(mini)}, {ss}, {f(gamma)}, {warm}ull, {f(rate(kind,step,base,mini,ss,gamma,warm))}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round324cVectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round324cVectors.h")
