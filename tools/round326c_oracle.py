#!/usr/bin/env python3
"""第 326 批 oracle（三）：反向自动微分（解析梯度，独立于磁带实现）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round326c_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Ad326Case { int kind; double x; double y; double value; double dx; double dy; };")
emit("    inline constexpr Ad326Case Ad326Cases[] = {")
import math
def f(v): return ('%.8f' % v)

def value_grad(kind,x,y):
    if kind==0:
        # exp(x*y) + sin(x) - log(y)
        v=math.exp(x*y)+math.sin(x)-math.log(y)
        return v, y*math.exp(x*y)+math.cos(x), x*math.exp(x*y)-1.0/y
    if kind==1:
        # (x+y)*(x-y) = x^2-y^2
        return x*x-y*y, 2*x, -2*y
    # x/(y+1)+log(x) - cos(y)
    return x/(y+1)+math.log(x)-math.cos(y), 1.0/(y+1)+1.0/x, -x/((y+1)*(y+1))+math.sin(y)

for kind,x,y in [(0,0.5,1.5),(1,3.0,2.0),(2,2.0,1.0),(0,-0.3,2.5),(2,1.5,0.5)]:
    v,dx,dy=value_grad(kind,x,y)
    emit(f"        {{ {kind}, {f(x)}, {f(y)}, {f(v)}, {f(dx)}, {f(dy)} }},")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round326cVectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round326cVectors.h")
