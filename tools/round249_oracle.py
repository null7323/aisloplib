#!/usr/bin/env python3
"""第 249 轮 oracle：Roofline 性能模型（算术强度、瓶颈判定、下界、达成率）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round249_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=分析(flops,bytes,峰值GFLOPs,带宽GBps) 1=计算耗时 2=访存耗时")
emit("    //       3=下界 4=瓶颈(0平衡/1算力/2带宽) 5=算术强度(x1000) 6=达成率")
emit("    struct Rf249Op { int kind; long long a; long long b; int c; int d; long long expected; };")
emit("    struct Rf249Case { int opCount; Rf249Op ops[12]; };")
emit("    inline constexpr Rf249Case Rf249Cases[] = {")

def analyze(flops,byte_count,peak,bw):
    comp = flops//(peak*1000) if peak else 0
    mem = byte_count//(bw*1000) if bw else 0
    mini = max(comp,mem)   # 下界取两者较大值：谁慢谁决定耗时
    if comp==mem: bound=0
    elif comp>mem: bound=1
    else: bound=2
    intensity = (flops*1000)//byte_count if byte_count else 0
    return comp,mem,mini,bound,intensity

def simulate(ops):
    res=[]; cur=(0,0,0,0,0)
    for kind,a,b,c,d in ops:
        if kind==0: cur=analyze(a,b,c,d); res.append(0)
        elif kind==1: res.append(cur[0])
        elif kind==2: res.append(cur[1])
        elif kind==3: res.append(cur[2])
        elif kind==4: res.append(cur[3])
        elif kind==5: res.append(cur[4])
        else: res.append((cur[2]*10000)//a if a else 0)
    return res

CASES=[
 [(0,1000000,4000000,10,1000),(1,0,0,0,0),(2,0,0,0,0),(3,0,0,0,0),(4,0,0,0,0),(5,0,0,0,0),(6,1000,0,0,0)],
 [(0,5000000,1000000,20,500),(1,0,0,0,0),(2,0,0,0,0),(3,0,0,0,0),(4,0,0,0,0),(5,0,0,0,0)],
 [(0,2000000,2000000,10,200),(1,0,0,0,0),(2,0,0,0,0),(4,0,0,0,0),(5,0,0,0,0),(6,2500,0,0,0)],
 [(0,1000,0,10,100),(1,0,0,0,0),(2,0,0,0,0),(3,0,0,0,0),(4,0,0,0,0),(5,0,0,0,0)],
 [(0,0,1000,10,100),(1,0,0,0,0),(2,0,0,0,0),(3,0,0,0,0),(4,0,0,0,0),(5,0,0,0,0)],
 [(0,1000000,1000,0,0),(1,0,0,0,0),(2,0,0,0,0),(4,0,0,0,0),(6,0,0,0,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,a,b,c,d),exp in zip(ops,res):
        emit(f"                {{ {kind}, {a}LL, {b}LL, {c}, {d}, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round249Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round249Vectors.h")
