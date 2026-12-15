#!/usr/bin/env python3
"""第 232 轮 oracle：GPU 工作负载规划（tile / 归约层 / 扫描步 / 占用率 / 带宽）。"""
import math
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round232_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=Tile1D(a=总量,b=块大小)->块数*1000+尾部 1=归约层数 2=2的幂 ")
emit("    //       3=扫描步数 4=每SM最大组数 5=占用率(基点) 6=微秒")
emit("    struct WpOp { int kind; int a; int b; int c; int d; long long expected; };")
emit("    struct WpCase { int opCount; WpOp ops[14]; };")
emit("    inline constexpr WpCase WpCases[] = {")
def tile(n,t):
    if n==0 or t==0: return (0,0)
    tail=n%t or t
    return ((n+t-1)//t, tail)
def levels(n):
    if n<=1: return 0
    return (n-1).bit_length()
def nextpow2(n):
    if n<=1: return 1
    return 1<<((n-1).bit_length())
def groups(tpg,maxthreads,shared,maxshared):
    if tpg==0: return 0
    by_thread=maxthreads//tpg
    by_shared=(maxshared//shared) if shared>0 else maxthreads
    return min(by_thread,by_shared)
def occ(active,maxthreads):
    return (active*10000)//maxthreads if maxthreads else 0
def micros(byte_count,bw):
    return (byte_count*1000)//bw if bw else 0

CASES=[
 [(0,1000,64,0,0,0),(0,0,64,0,0,0),(0,100,1,0,0,0),(1,1024,0,0,0,0),
  (1,1,0,0,0,0),(2,1000,0,0,0,0),(3,1000,0,0,0,0)],
 [(4,256,2048,128,65536,0),(4,1024,2048,0,65536,0),(5,1024,2048,0,0,0),
  (5,512,2048,0,0,0),(6,1000000,100,0,0,0)],
 [(2,1,0,0,0,0),(2,0,0,0,0,0),(3,1,0,0,0,0),(1,0,0,0,0,0),
  (0,7,8,0,0,0),(2,1025,0,0,0,0)],
]
for ops in CASES:
    result=[]
    for kind,a,b,c,d,_ in ops:
        if kind==0:
            cnt,tail=tile(a,b); result.append(cnt*1000+tail)
        elif kind==1: result.append(levels(a))
        elif kind==2: result.append(nextpow2(a))
        elif kind==3: result.append(levels(nextpow2(a)))
        elif kind==4: result.append(groups(a,b,c,d))
        elif kind==5: result.append(occ(a,b))
        else: result.append(micros(a,b))
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,a,b,c,d,_),exp in zip(ops,result):
        emit(f"                {{ {kind}, {a}, {b}, {c}, {d}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round232Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round232Vectors.h")
