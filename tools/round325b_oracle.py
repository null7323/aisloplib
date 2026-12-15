#!/usr/bin/env python3
"""第 325 批 oracle（二）：最小费用最大流（SPFA 连续最短路）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round325b_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Fm325Case { int vertices; int edgeCount; int source; int sink; int maxFlow;")
emit("                       unsigned int edges[24]; int caps[12]; int costs[12];")
emit("                       int flow; int cost; };")
emit("    inline constexpr Fm325Case Fm325Cases[] = {")
import collections
def f(v): return ('%.6ff' % v)

def solve(n,edges,caps,costs,s,t,limit):
    adj=[[] for _ in range(n)]
    for i,(u,v) in enumerate(edges):
        adj[u].append((v,i,1)); adj[v].append((u,i,0))
    used=[0]*len(edges)
    flow=0;cost=0
    while flow<limit:
        dist=[10**9]*n;dist[s]=0;prev=[None]*n;inq=[False]*n
        dq=collections.deque([s]);inq[s]=True
        while dq:
            u=dq.popleft();inq[u]=False
            for v,eidx,forward in adj[u]:
                cap=(caps[eidx]-used[eidx]) if forward else used[eidx]
                if cap<=0: continue
                c=costs[eidx] if forward else -costs[eidx]
                if dist[u]+c<dist[v]:
                    dist[v]=dist[u]+c;prev[v]=(u,eidx,forward)
                    if not inq[v]: dq.append(v);inq[v]=True
        if dist[t]==10**9: break
        d=limit-flow;v=t
        while v!=s:
            u,eidx,forward=prev[v]
            d=min(d,(caps[eidx]-used[eidx]) if forward else used[eidx])
            v=u
        v=t
        while v!=s:
            u,eidx,forward=prev[v]
            used[eidx]+= d if forward else -d
            cost+=d*(costs[eidx] if forward else -costs[eidx])
            v=u
        flow+=d
    return flow,cost

CASES=[
 (4,[(0,1),(0,2),(1,3),(2,3)],[2,3,1,2],[1,2,3,1],0,3,3),
 (3,[(0,1),(1,2),(0,2)],[1,1,1],[5,5,20],0,2,2),
 (4,[(0,1),(1,2),(2,3)],[1,1,1],[1,1,1],0,3,5),
]
for n,edges,caps,costs,s,t,lim in CASES:
    flow,cost=solve(n,edges,list(caps),list(costs),s,t,lim)
    flat=[v for e in edges for v in e]
    emit("        {")
    emit(f"            {n}, {len(edges)}, {s}, {t}, {lim},")
    emit(f"            {{ {', '.join(str(v) for v in flat+[0]*(24-len(flat)))} }},")
    emit(f"            {{ {', '.join(str(v) for v in caps+[0]*(12-len(caps)))} }},")
    emit(f"            {{ {', '.join(str(v) for v in costs+[0]*(12-len(costs)))} }},")
    emit(f"            {flow}, {cost}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round325bVectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round325bVectors.h")
