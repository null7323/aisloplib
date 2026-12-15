#!/usr/bin/env python3
"""第 325 批 oracle（三）：树的重心分解（重心树 parent/depth）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round325c_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Cd325Case { int vertices; int edgeCount; unsigned int edges[32];")
emit("                       unsigned int parent[16]; unsigned int depth[16]; };")
emit("    inline constexpr Cd325Case Cd325Cases[] = {")

def decompose(n,adj):
    removed=[False]*n;parent=[0xFFFFFFFF]*n;depth=[0]*n
    def collect(start):
        stack=[(start,-1,0)];order=[]
        while stack:
            u,p,state=stack.pop()
            if state==0:
                order.append((u,p));stack.append((u,p,1))
                for v in adj[u]:
                    if v!=p and not removed[v]: stack.append((v,u,0))
        size={}
        for u,p in reversed(order):
            size[u]=1+sum(size[v] for v in adj[u] if v!=p and not removed[v] and v in size)
        return order,size
    def rec(start,par,d):
        order,size=collect(start)
        best=None;bestScore=None
        for u,p in order:
            parts=[n-size[u]]+[size[v] for v in adj[u] if v!=p and not removed[v] and v in size]
            score=max(parts) if parts else 0
            if bestScore is None or score<bestScore:
                best=u;bestScore=score
        parent[best]=par;depth[best]=d;removed[best]=True
        for v in adj[best]:
            if not removed[v]: rec(v,best,d+1)
    if n: rec(0,0xFFFFFFFF,0)
    return parent,depth

CASES=[
 (5,[(0,1),(1,2),(2,3),(3,4)]),
 (7,[(0,1),(0,2),(1,3),(1,4),(2,5),(2,6)]),
 (4,[(0,1),(1,2),(1,3)]),
 (1,[]),
]
for n,pairs in CASES:
    adj=[[] for _ in range(n)]
    for u,v in pairs: adj[u].append(v);adj[v].append(u)
    par,dep=decompose(n,adj)
    flat=[v for e in pairs for v in e]
    emit("        {")
    emit(f"            {n}, {len(pairs)},")
    emit(f"            {{ {', '.join(str(v) for v in flat+[0]*(32-len(flat)))} }},")
    emit(f"            {{ {', '.join(('4294967295' if v==0xFFFFFFFF else str(v))+'u' for v in par+[0xFFFFFFFF]*(16-len(par)))} }},")
    emit(f"            {{ {', '.join(str(v)+'u' for v in dep+[0]*(16-len(dep)))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round325cVectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round325cVectors.h")
