#!/usr/bin/env python3
"""第 325 批 oracle：Tarjan 割点与桥。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round325_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Ab325Case { int vertices; int edgeCount; unsigned int edges[24];")
emit("                       unsigned int articulation[8]; int artCount;")
emit("                       unsigned int bridges[16]; int bridgeCount; };")
emit("    inline constexpr Ab325Case Ab325Cases[] = {")
def f(v): return ('%.6ff' % v)

def analyze(n,edges):
    adj=[[] for _ in range(n)]
    for u,v in edges:
        adj[u].append(v);adj[v].append(u)
    disc=[-1]*n;low=[0]*n;art=set();bridges=[];timer=[0]
    def dfs(u,parent):
        disc[u]=low[u]=timer[0];timer[0]+=1
        children=0
        for v in adj[u]:
            if v==parent: continue
            if disc[v]<0:
                children+=1
                dfs(v,u)
                low[u]=min(low[u],low[v])
                if parent<0 and children>1: art.add(u)
                if parent>=0 and low[v]>=disc[u]: art.add(u)
                if low[v]>disc[u]: bridges.append((min(u,v),max(u,v)))
            else:
                low[u]=min(low[u],disc[v])
    for u in range(n):
        if disc[u]<0: dfs(u,-1)
    return sorted(art),sorted(bridges)

CASES=[
 (5,[(0,1),(1,2),(2,0),(2,3),(3,4)]),
 (6,[(0,1),(1,2),(2,3),(3,1),(3,4),(4,5)]),
 (4,[(0,1),(1,2),(2,3)]),
 (4,[]),
]
for n,edges in CASES:
    art,br=analyze(n,edges)
    flat=[v for e in edges for v in e]
    emit("        {")
    emit(f"            {n}, {len(edges)},")
    emit(f"            {{ {', '.join(str(v) for v in flat+[0]*(24-len(flat)))} }},")
    emit(f"            {{ {', '.join(str(v)+'u' for v in art+[0]*(8-len(art)))} }}, {len(art)},")
    bflat=[v for e in br for v in e]
    emit(f"            {{ {', '.join(str(v)+'u' for v in bflat+[0]*(16-len(bflat)))} }}, {len(br)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round325Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round325Vectors.h")
