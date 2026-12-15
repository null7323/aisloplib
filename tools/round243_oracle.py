#!/usr/bin/env python3
"""第 243 轮 oracle：GPU 内核图（读写依赖 / 拓扑序 / 环 / 屏障）。"""
from collections import deque
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round243_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=加 pass(read=a, write=b) 1=构建拓扑序 2=序中第 a 位 3=是否有环 ")
emit("    //       4=屏障数 5=pass 数 6=读掩码 7=写掩码")
emit("    struct KgOp { int kind; int a; int b; int c; long long expected; };")
emit("    struct KgCase { int opCount; KgOp ops[16]; };")
emit("    inline constexpr KgCase KgCases[] = {")
def simulate(ops):
    passes=[]; order=[]; result=[]
    def edges():
        n=len(passes); adj=[[] for _ in range(n)]
        for i in range(n):
            for j in range(n):
                if i==j: continue
                wi,ri=passes[i][1],passes[i][0]
                wj,rj=passes[j][1],passes[j][0]
                if (wi&rj) or (wi&wj) or (i<j and (ri&wj)): adj[i].append(j)
        return adj
    def topo():
        n=len(passes); adj=edges(); indeg=[0]*n
        for u in range(n):
            for v in adj[u]: indeg[v]+=1
        ready=[i for i in range(n) if indeg[i]==0]; res=[]
        while ready:
            ready.sort(); u=ready.pop(0); res.append(u)
            for v in sorted(adj[u]):
                indeg[v]-=1
                if indeg[v]==0: ready.append(v)
        return res if len(res)==n else None
    def has_cycle():
        n=len(passes); adj=edges(); color=[0]*n
        def dfs(u):
            color[u]=1
            for v in adj[u]:
                if color[v]==1: return True
                if color[v]==0 and dfs(v): return True
            color[u]=2; return False
        return any(color[i]==0 and dfs(i) for i in range(n))
    for kind,a,b in ops:
        if kind==0:
            ok=(a&0xFF) is not None and b>=0
            passes.append((a&0xFF,b&0xFF)); result.append(1)
        elif kind==1:
            t=topo(); order=t or []; result.append(1 if t is not None else 0)
        elif kind==2:
            result.append(order[a] if a<len(order) else -1)
        elif kind==3: result.append(1 if has_cycle() else 0)
        elif kind==4:
            count=0
            for k in range(len(order)-1):
                w=passes[order[k]][1]; nxt=passes[order[k+1]][0]|passes[order[k+1]][1]
                if w&nxt: count+=1
            result.append(count)
        elif kind==5: result.append(len(passes))
        elif kind==6: result.append(passes[a][0] if a<len(passes) else -1)
        else: result.append(passes[a][1] if a<len(passes) else -1)
    return result

CASES=[
 [(0,0,1),(0,1,2),(0,2,0),(1,0,0),(2,0,0),(2,1,0),(2,2,0),(4,0,0),(5,0,0)],
 [(0,0,1),(0,1,2),(1,0,0),(2,0,0),(2,1,0),(4,0,0)],
 [(0,1,0),(0,0,1),(1,0,0),(3,0,0),(5,0,0)],
 [(0,0,1),(0,2,4),(1,0,0),(2,0,0),(2,1,0),(4,0,0),(6,0,0),(7,1,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,a,b),exp in zip(ops,res):
        emit(f"                {{ {kind}, {a}, {b}, 0, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round243Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round243Vectors.h")
