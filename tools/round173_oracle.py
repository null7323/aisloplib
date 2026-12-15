#!/usr/bin/env python3
"""第 173 批 oracle：TST / RadixTree / TarjanSCC / Kosaraju / BronKerbosch /
HopcroftKarp / StoerWagner / GomoryHu。"""
import random
random.seed(1732026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round173_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---- 1) Ternary Search Trie: 插入/查找/前缀计数 ----
emit("    // 三叉搜索树")
emit("    struct TstNOp { int kind; const char* key; int expected; };")
emit("    struct TstNCase { int opCount; TstNOp ops[16]; };")
emit("    inline constexpr TstNCase TstNCases[] = {")
for _ in range(2):
    keys=set(); ops=[]
    for _ in range(12):
        r=random.random()
        k=random.choice(["cat","car","card","dog","do","a","ab","abc"])
        if r<0.55:
            keys.add(k); ops.append((0,k,0))
        elif r<0.8:
            ops.append((1,k,1 if k in keys else 0))
        else:
            cnt=sum(1 for x in keys if x.startswith(k))
            ops.append((2,k,cnt))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, ' % o[0] + cq(o[1]) + ', %d }' % o[2] for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---- 2) RadixTree（压缩前缀树）：插入/查找/最长前缀 ----
emit("    // 基数树")
emit("    struct RdxNOp { int kind; const char* key; int expected; };")
emit("    struct RdxNCase { int opCount; RdxNOp ops[14]; };")
emit("    inline constexpr RdxNCase RdxNCases[] = {")
for _ in range(2):
    keys=set(); ops=[]
    for _ in range(10):
        r=random.random()
        k=random.choice(["romane","romanus","romulus","rubens","ruber","rubicon","rubicundus"])
        if r<0.6:
            keys.add(k); ops.append((0,k,0))
        elif r<0.85:
            ops.append((1,k,1 if k in keys else 0))
        else:
            # 最长前缀长度（在所有 key 中）
            best=0
            for x in keys:
                n=0
                while n<len(k) and n<len(x) and k[n]==x[n]: n+=1
                best=max(best,n)
            ops.append((2,k,best))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, ' % o[0] + cq(o[1]) + ', %d }' % o[2] for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---- 3) Tarjan SCC ----
emit("    // Tarjan 强连通分量")
emit("    struct SccTCase { int n; int edgeCount; int from[14]; int to[14]; int componentCount; int componentOf[6]; };")
emit("    inline constexpr SccTCase SccTCases[] = {")
def tarjan(n, edges):
    adj=[[] for _ in range(n)]
    for u,v in edges: adj[u].append(v)
    idx=[-1]*n; low=[0]*n; on=[False]*n; st=[]; comp=[-1]*n; timer=[0]; cc=[0]
    def dfs(u):
        idx[u]=low[u]=timer[0]; timer[0]+=1; st.append(u); on[u]=True
        for v in adj[u]:
            if idx[v]==-1: dfs(v); low[u]=min(low[u],low[v])
            elif on[v]: low[u]=min(low[u],idx[v])
        if low[u]==idx[u]:
            while True:
                w=st.pop(); on[w]=False; comp[w]=cc[0]
                if w==u: break
            cc[0]+=1
    for u in range(n):
        if idx[u]==-1: dfs(u)
    return cc[0], comp
for _ in range(3):
    n=6
    edges=[]
    for _ in range(8):
        u=random.randrange(n); v=random.randrange(n)
        if u!=v: edges.append((u,v))
    cnt,comp=tarjan(n,edges)
    fr=[e[0] for e in edges]+[0]*(14-len(edges)); to=[e[1] for e in edges]+[0]*(14-len(edges))
    emit("        {")
    emit(f"            {n}, {len(edges)}, {{ {', '.join(str(x) for x in fr)} }}, {{ {', '.join(str(x) for x in to)} }}, {cnt}, {{ {', '.join(str(comp[i]) for i in range(n))} }}")
    emit("        },")
emit("    };")
emit("")

# ---- 4) Kosaraju SCC（独立实现，结果应与 Tarjan 同划分） ----
emit("    // Kosaraju 强连通分量")
emit("    struct KosNCase { int n; int edgeCount; int from[14]; int to[14]; int componentCount; };")
emit("    inline constexpr KosNCase KosNCases[] = {")
for _ in range(3):
    n=6; edges=[]
    for _ in range(8):
        u=random.randrange(n); v=random.randrange(n)
        if u!=v: edges.append((u,v))
    cnt,_=tarjan(n,edges)
    fr=[e[0] for e in edges]+[0]*(14-len(edges)); to=[e[1] for e in edges]+[0]*(14-len(edges))
    emit("        {")
    emit(f"            {n}, {len(edges)}, {{ {', '.join(str(x) for x in fr)} }}, {{ {', '.join(str(x) for x in to)} }}, {cnt}")
    emit("        },")
emit("    };")
emit("")

# ---- 5) Bron-Kerbosch 极大团计数 ----
emit("    // Bron-Kerbosch 极大团")
emit("    struct BkClCase { int n; int edgeCount; int from[16]; int to[16]; int maxCliqueCount; };")
emit("    inline constexpr BkClCase BkClCases[] = {")
def bron_kerbosch(n, edges):
    adj=[set() for _ in range(n)]
    for u,v in edges: adj[u].add(v); adj[v].add(u)
    best=[0]
    def bk(R,P,X):
        if not P and not X:
            best[0]=max(best[0],len(R)); return
        for v in list(P):
            bk(R|{v}, P&adj[v], X&adj[v])
            P.remove(v); X.add(v)
    bk(set(), set(range(n)), set())
    return best[0]
for _ in range(3):
    n=6; edges=[]
    for u in range(n):
        for v in range(u+1,n):
            if random.random()<0.5: edges.append((u,v))
    mx=bron_kerbosch(n,edges)
    fr=[e[0] for e in edges]+[0]*(16-len(edges)); to=[e[1] for e in edges]+[0]*(16-len(edges))
    emit("        {")
    emit(f"            {n}, {len(edges)}, {{ {', '.join(str(x) for x in fr)} }}, {{ {', '.join(str(x) for x in to)} }}, {mx}")
    emit("        },")
emit("    };")
emit("")

# ---- 6) 二分图最大匹配（Kuhn，小规模真值） ----
emit("    // 二分图最大匹配")
emit("    struct BmMCase { int leftCount; int rightCount; int edgeCount; int from[16]; int to[16]; int maxMatching; };")
emit("    inline constexpr BmMCase BmMCases[] = {")
def kuhn(L,R,edges):
    adj=[[] for _ in range(L)]
    for u,v in edges: adj[u].append(v)
    matchR=[-1]*R
    def try_k(u,vis):
        for v in adj[u]:
            if not vis[v]:
                vis[v]=True
                if matchR[v]==-1 or try_k(matchR[v],vis):
                    matchR[v]=u; return True
        return False
    res=0
    for u in range(L):
        if try_k(u,[False]*R): res+=1
    return res
for _ in range(3):
    L=3;R=3;edges=[]
    for u in range(L):
        for v in range(R):
            if random.random()<0.6: edges.append((u,v))
    m=kuhn(L,R,edges)
    fr=[e[0] for e in edges]+[0]*(16-len(edges)); to=[e[1] for e in edges]+[0]*(16-len(edges))
    emit("        {")
    emit(f"            {L}, {R}, {len(edges)}, {{ {', '.join(str(x) for x in fr)} }}, {{ {', '.join(str(x) for x in to)} }}, {m}")
    emit("        },")
emit("    };")
emit("")

# ---- 7) Stoer-Wagner 全局最小割（无向带权，小规模） ----
emit("    // Stoer-Wagner 全局最小割")
emit("    struct SwCutCase { int n; int edgeCount; int u[12]; int v[12]; int w[12]; int minCut; };")
emit("    inline constexpr SwCutCase SwCutCases[] = {")
def stoer_wagner(n, edges):
    # edges: (u,v,w) 无向
    g=[[0]*n for _ in range(n)]
    for u,v,w in edges: g[u][v]+=w; g[v][u]+=w
    vertices=list(range(n))
    best=10**9
    while len(vertices)>1:
        m=len(vertices)
        weights=[0]*m
        added=[False]*m
        prev=-1
        for _ in range(m):
            sel=-1
            for i in range(m):
                if not added[i] and (sel==-1 or weights[i]>weights[sel]): sel=i
            added[sel]=True
            if _==m-1:
                best=min(best,weights[sel])
                # 合并
                u=vertices[sel]; v=vertices[prev]
                for k in range(n):
                    if k!=u and k!=v:
                        g[v][k]+=g[u][k]; g[k][v]=g[v][k]
                vertices.remove(u)
                break
            prev=sel
            for i in range(m):
                if not added[i]: weights[i]+=g[vertices[sel]][vertices[i]]
    return best
for _ in range(2):
    n=4; edges=[]
    for u in range(n):
        for v in range(u+1,n):
            if random.random()<0.7: edges.append((u,v,random.randint(1,5)))
    mc=stoer_wagner(n,edges)
    us=[e[0] for e in edges]+[0]*(12-len(edges)); vs=[e[1] for e in edges]+[0]*(12-len(edges)); ws=[e[2] for e in edges]+[0]*(12-len(edges))
    emit("        {")
    emit(f"            {n}, {len(edges)}, {{ {', '.join(str(x) for x in us)} }}, {{ {', '.join(str(x) for x in vs)} }}, {{ {', '.join(str(x) for x in ws)} }}, {mc}")
    emit("        },")
emit("    };")
emit("")

# ---- 8) Gomory-Hu 树：验证"树上路径最小边权 == 原图两点最小割" ----
# oracle 只给出所有点对的最小割矩阵（暴力枚举子集），由 C++ 侧用 GH 树求路径最小边权比对
emit("    // Gomory-Hu 树：点对最小割矩阵")
emit("    struct GhTCase { int n; int edgeCount; int u[12]; int v[12]; int w[12]; int pairCount; int pairA[8]; int pairB[8]; int pairCut[8]; };")
emit("    inline constexpr GhTCase GhTCases[] = {")
for _ in range(2):
    n = 4
    edges = []
    for u in range(n):
        for v in range(u + 1, n):
            if random.random() < 0.8:
                edges.append((u, v, random.randint(1, 6)))
    g = [[0] * n for _ in range(n)]
    for u, v, w in edges:
        g[u][v] += w
        g[v][u] += w
    def mincut(s, t):
        best = 10 ** 9
        others = [i for i in range(n) if i != s and i != t]
        for mask in range(1 << len(others)):
            S = {s}
            for k, o in enumerate(others):
                if mask >> k & 1:
                    S.add(o)
            cut = 0
            for a in range(n):
                for b in range(a + 1, n):
                    if (a in S) != (b in S):
                        cut += g[a][b]
            best = min(best, cut)
        return best
    pairs = [(a, b) for a in range(n) for b in range(a + 1, n)]
    pa = [p[0] for p in pairs] + [0] * (8 - len(pairs))
    pb = [p[1] for p in pairs] + [0] * (8 - len(pairs))
    pc = [mincut(p[0], p[1]) for p in pairs] + [0] * (8 - len(pairs))
    us = [e[0] for e in edges] + [0] * (12 - len(edges))
    vs = [e[1] for e in edges] + [0] * (12 - len(edges))
    ws = [e[2] for e in edges] + [0] * (12 - len(edges))
    emit("        {")
    emit(f"            {n}, {len(edges)}, {{ {', '.join(str(x) for x in us)} }}, {{ {', '.join(str(x) for x in vs)} }}, {{ {', '.join(str(x) for x in ws)} }}, {len(pairs)}, {{ {', '.join(str(x) for x in pa)} }}, {{ {', '.join(str(x) for x in pb)} }}, {{ {', '.join(str(x) for x in pc)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round173Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round173Vectors.h")
