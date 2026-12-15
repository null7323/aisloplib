#!/usr/bin/env python3
"""第 276 轮 oracle：量化内核（int8 对称量化、反量化、参数计算、批量 SSE2）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round276_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=计算参数(最小,最大)→量化值的浮点形式 1=标量量化 2=反量化")
emit("    //       3=批量量化校验和 4=批量反量化校验和 5=超出范围被夹取")
emit("    struct Qk276Op { int kind; float a,b; float expected; };")
emit("    struct Qk276Case { int opCount; Qk276Op ops[12]; float values[32]; };")
emit("    inline constexpr Qk276Case Qk276Cases[] = {")

def clamp(v,lo,hi): return lo if v<lo else (hi if v>hi else v)
def params(lo,hi):
    if lo>hi: lo,hi=hi,lo
    span=hi-lo
    if span<=0: return 1.0
    return span/255.0
def quant(v,s): return int(clamp(round(v/s),-128,127))
def dequant(q,s): return q*s

CASES=[
 ([(0,0,0,0),(0,-10,10,0),(0,1,1,0),(1,3,0,0),(1,-3,0,0),(2,5,0,0),(5,999,0,0)],
  [float(i) for i in range(32)]),
 ([(0,-128,127,0),(1,0.5,0,0),(1,-0.5,0,0),(2,-100,0,0),(2,100,0,0)],
  [(i-16)/8.0 for i in range(32)]),
 ([(0,0,1,0),(3,0,0,0),(4,0,0,0),(1,2,0,0),(2,-2,0,0)],
  [float((i*7)%13) for i in range(32)]),
]
def f(v): return ('%.6ff' % v)
for ops,values in CASES:
    res=[];s=1.0
    for item in ops:
        kind,a,b = item[0],item[1],item[2]
        if kind==0: s=params(a,b);res.append(s)
        elif kind==1: res.append(float(quant(a,s)))
        elif kind==2: res.append(dequant(a,s))
        elif kind==3: res.append(float(sum(quant(v,s) for v in values)))
        elif kind==4: res.append(sum(dequant(quant(v,s),s) for v in values))
        else: res.append(float(quant(a,s)))
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for op,exp in zip(ops,res):
        emit(f"                {{ {op[0]}, {f(op[1])}, {f(op[2])}, {f(exp)} }},")
    emit("            }, {")
    emit("                " + ', '.join(f(v) for v in values))
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round276Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round276Vectors.h")
