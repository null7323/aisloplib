#!/usr/bin/env python3
"""第 253 轮 oracle：描述符池（按类型独立位图、连续分配、释放与峰值）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round253_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=分配(kind,count)→基址或 -1 1=释放(kind,base)→1/0 2=已用 3=空闲数")
emit("    //       4=峰值 5=首个空闲槽 6=能否分配(kind,count)")
emit("    struct Dp253Op { int kind; int a; int b; int expected; };")
emit("    struct Dp253Case { int caps[5]; int opCount; Dp253Op ops[18]; };")
emit("    inline constexpr Dp253Case Dp253Cases[] = {")

class Pool:
    def __init__(self,caps):
        self.caps=caps; self.used=[0]*5; self.peak=[0]*5
        self.lengths=[[0]*32 for _ in range(5)]
    def allocate(self,k,n):
        cap=self.caps[k]
        if n<=0 or n>cap: return -1
        run=0
        for i in range(cap):
            if (self.used[k]>>i)&1: run=0
            else:
                run+=1
                if run==n:
                    base=i-n+1
                    for j in range(base,base+n): self.used[k]|=1<<j
                    self.lengths[k][base]=n
                    self.peak[k]=max(self.peak[k],bin(self.used[k]).count('1'))
                    return base
        return -1
    def free(self,k,base):
        if base<0 or base>=self.caps[k]: return 0
        if self.lengths[k][base]==0: return 0   # 必须是分配起点
        n=self.lengths[k][base]
        for j in range(base,min(base+n,self.caps[k])): self.used[k]&=~(1<<j)
        self.lengths[k][base]=0
        return 1
    def count(self,k): return bin(self.used[k]).count('1')
    def firstfree(self,k):
        for i in range(self.caps[k]):
            if (self.used[k]>>i)&1==0: return i
        return -1
    def can(self,k,n):
        cap=self.caps[k]
        if n<=0 or n>cap: return 0
        run=0
        for i in range(cap):
            run=0 if (self.used[k]>>i)&1 else run+1
            if run>=n: return 1
        return 0

def simulate(case):
    p=Pool(case[0]); res=[]
    for kind,a,b in case[1]:
        if kind==0: res.append(p.allocate(a,b))
        elif kind==1: res.append(p.free(a,b))
        elif kind==2: res.append(p.count(a))
        elif kind==3: res.append(p.caps[a]-p.count(a))
        elif kind==4: res.append(p.peak[a])
        elif kind==5: res.append(p.firstfree(a))
        else: res.append(p.can(a,b))
    return res

CASES=[
 ([8,4,4,2,2],[(0,0,2),(0,0,2),(0,0,1),(2,0,0),(4,0,0),(3,0,0),(5,0,0),
                (1,0,2),(0,0,3),(2,0,0),(5,0,0)]),
 ([4,4,4,4,4],[(0,2,4),(0,2,1),(1,2,0),(0,2,1),(2,2,0),(3,2,0),(4,2,0),(5,2,3)]),
 ([4,4,4,4,4],[(0,0,0),(0,0,5),(5,0,0),(1,0,99),(2,0,0),(5,0,3),(0,0,3),(2,0,0)]),
 ([8,8,8,8,8],[(0,1,2),(0,2,2),(0,3,2),(1,1,0),(0,1,2),(2,1,0),(2,2,0),(3,1,0),(4,1,0)]),
]
for case in CASES:
    res=simulate(case)
    emit("        {")
    emit(f"            {{ {', '.join(str(x) for x in case[0])} }}, {len(case[1])}, {{")
    for (kind,a,b),exp in zip(case[1],res):
        emit(f"                {{ {kind}, {a}, {b}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round253Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round253Vectors.h")
