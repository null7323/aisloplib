#!/usr/bin/env python3
"""第 248 轮 oracle：帧图编译（拓扑序 + 生命周期 + 别名峰值 + 屏障）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round248_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=加资源(大小,对齐,常驻) 1=加 pass(读掩码,写掩码) 2=编译→1/0")
emit("    //       3=屏障数 4=峰值 5=资源 a 的偏移 6=序中第 a 位 7=资源 a 首次使用")
emit("    //       8=资源 a 最后使用 9=pass 数")
emit("    struct Fg248Op { int kind; long long a; long long b; long long c; long long expected; };")
emit("    struct Fg248Case { int opCount; Fg248Op ops[24]; };")
emit("    inline constexpr Fg248Case Fg248Cases[] = {")

def roundup(v,a): return (v+a-1)//a*a if a else v

class G:
    def __init__(self):
        self.res=[]   # (size, align, persistent)
        self.passes=[]  # (reads, writes)
        self.order=[]; self.ok=False; self.offsets=[]; self.peak=0
        self.first=[]; self.last=[]
    def add_res(self,size,align,persistent):
        if len(self.res)>=8: return -1
        self.res.append((size,align,persistent)); return len(self.res)-1
    def add_pass(self,reads,writes):
        if len(self.passes)>=16: return -1
        self.passes.append((reads&0xFF,writes&0xFF)); return len(self.passes)-1
    def edges(self):
        n=len(self.passes); adj=[[] for _ in range(n)]
        for i in range(n):
            ri,wi=self.passes[i]
            for j in range(n):
                if i==j: continue
                rj,wj=self.passes[j]
                if (wi&rj) or (wi&wj) or (i<j and (ri&wj)): adj[i].append(j)
        return adj
    def compile(self):
        n=len(self.passes); adj=self.edges(); indeg=[0]*n
        for u in range(n):
            for v in adj[u]: indeg[v]+=1
        ready=[i for i in range(n) if indeg[i]==0]; order=[]
        while ready:
            ready.sort(); u=ready.pop(0); order.append(u)
            for v in sorted(adj[u]):
                indeg[v]-=1
                if indeg[v]==0: ready.append(v)
        if len(order)!=n:
            self.ok=False; return 0
        self.order=order; self.ok=True
        m=len(self.res)
        pos={p:k for k,p in enumerate(order)}
        self.first=[10**9]*m; self.last=[-1]*m
        for k,p in enumerate(order):
            reads,writes=self.passes[p]
            for r in range(m):
                if (reads>>r)&1 or (writes>>r)&1:
                    self.first[r]=min(self.first[r],k); self.last[r]=max(self.last[r],k)
        for r in range(m):
            if self.res[r][2]:
                self.first[r]=0; self.last[r]=n-1
            if self.last[r]<0: self.first[r]=0; self.last[r]=0
        # 别名
        order2=sorted(range(m),key=lambda i:(self.first[i],i))
        offs=[None]*m; placed=[]
        for i in order2:
            size,align,_=self.res[i]
            al=align or 1
            cur=0
            while True:
                conflict=False
                for j in placed:
                    js,jal,_p=self.res[j]
                    jf,jl=self.first[j],self.last[j]
                    if not (self.last[i]<jf or jl<self.first[i]):
                        if cur<offs[j]+js and offs[j]<cur+size:
                            cur=roundup(offs[j]+js,al); conflict=True; break
                if not conflict: break
            offs[i]=cur; placed.append(i)
        end=max((offs[i]+self.res[i][0]) for i in range(m)) if m else 0
        self.peak=roundup(end,16); self.offsets=offs
        return 1
    def barriers(self):
        c=0
        for k in range(len(self.order)-1):
            w=self.passes[self.order[k]][1]
            r2,w2=self.passes[self.order[k+1]]
            if w&(r2|w2): c+=1
        return c

def simulate(ops):
    g=G(); res=[]
    for item in ops:
        kind,a,b=item[0],item[1],item[2]
        c=item[3] if len(item)>3 else 0
        if kind==0: res.append(g.add_res(a,b,c))
        elif kind==1: res.append(g.add_pass(a,b))
        elif kind==2: res.append(g.compile())
        elif kind==3: res.append(g.barriers() if g.ok else 0)
        elif kind==4: res.append(g.peak)
        elif kind==5: res.append(g.offsets[a] if g.ok and a<len(g.offsets) else -1)
        elif kind==6: res.append(g.order[a] if a<len(g.order) else -1)
        elif kind==7: res.append(g.first[a] if g.ok and a<len(g.first) else -1)
        elif kind==8: res.append(g.last[a] if g.ok and a<len(g.last) else -1)
        else: res.append(len(g.passes))
    return res

CASES=[
 [(0,256,16,0),(0,256,16,0),(0,512,16,0),
  (1,0,1),(1,1,2),(1,2,0),
  (2,0,0,0),(3,0,0,0),(4,0,0,0),(5,0,0,0),(5,1,0,0),(5,2,0,0),(6,0,0,0),(6,1,0,0),(6,2,0,0)],
 [(0,128,16,0),(0,128,16,0),
  (1,0,1),(1,0,2),(1,0,4),
  (2,0,0,0),(3,0,0,0),(4,0,0,0),(7,0,0,0),(8,0,0,0),(5,0,0,0),(5,1,0,0),(5,2,0,0)],
 [(0,64,16,1),(0,64,16,0),
  (1,0,1),(1,1,2),(2,0,0,0),(4,0,0,0),(5,0,0,0),(5,1,0,0),(7,0,0,0),(8,0,0,0),(9,0,0,0)],
 [(0,100,32,0),(0,100,16,0),
  (1,0,1),(1,1,2),(1,2,0),(2,0,0,0),(4,0,0,0),(5,0,0,0),(5,1,0,0),(3,0,0,0)],
 [(0,32,16,0),(0,32,16,0),
  (1,1,0),(1,0,1),(2,0,0,0),(6,0,0,0),(6,1,0,0),(3,0,0,0)],
 [(0,32,16,0),(0,32,16,0),
  (1,0,2),(1,2,3),(1,3,0),(2,0,0,0),(4,0,0,0),(3,0,0,0),(9,0,0,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for item,exp in zip(ops,res):
        kind,a,b=item[0],item[1],item[2]
        c=item[3] if len(item)>3 else 0
        emit(f"                {{ {kind}, {a}LL, {b}LL, {c}LL, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round248Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round248Vectors.h")
