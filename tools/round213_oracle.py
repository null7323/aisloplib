#!/usr/bin/env python3
"""第 213 轮 oracle：Fenwick 树（单点加/前缀和/区间和/二分定位）、
区间加区间和（双 BIT）、二维 BIT。"""
import random
random.seed(2132026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round213_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

class Bit:
    def __init__(self,n): self.n=n; self.t=[0]*(n+1)
    def add(self,i,v):
        i+=1
        while i<=self.n: self.t[i]+=v; i+=i&-i
    def pre(self,i):
        i+=1; s=0
        while i>0: s+=self.t[i]; i-=i&-i
        return s
    def rng(self,l,r): return self.pre(r)-(self.pre(l-1) if l>0 else 0)
    def lower(self,target):
        # 最小 idx 使 pre(idx) >= target
        idx=0; bit=1<<(self.n.bit_length())
        acc=0
        while bit:
            nxt=idx+bit
            if nxt<=self.n and acc+self.t[nxt]<target:
                idx=nxt; acc+=self.t[nxt]
            bit>>=1
        return idx if idx<self.n else self.n

# 1) 单点加
emit("    // Fenwick：单点加 / 前缀和 / 区间和 / 二分定位")
emit("    struct FenwickAddOp { int kind; int a; int b; int expected; };")
emit("    struct FenwickAddCase { int size; int opCount; FenwickAddOp ops[18]; };")
emit("    inline constexpr FenwickAddCase FenwickAddCases[] = {")
for _ in range(3):
    n=8; bit=Bit(n); ops=[]
    for _ in range(15):
        r=random.random()
        if r<0.55:
            i=random.randrange(n); v=random.randint(1,9); bit.add(i,v); ops.append((0,i,v,0))
        elif r<0.8:
            i=random.randrange(n); ops.append((1,i,0,bit.pre(i)))
        elif r<0.93:
            a=random.randrange(n); b=random.randrange(a,n); ops.append((2,a,b,bit.rng(a,b)))
        else:
            total=bit.pre(n-1)
            t=random.randint(1,max(1,total))
            ops.append((3,t,0,bit.lower(t)))
    emit("        {")
    emit(f"            {n}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 2) 区间加 + 区间和
emit("    // 区间加 + 区间和（双 BIT）")
emit("    struct FenwickRangeOp { int kind; int a; int b; int value; int expected; };")
emit("    struct FenwickRangeCase { int size; int opCount; FenwickRangeOp ops[14]; };")
emit("    inline constexpr FenwickRangeCase FenwickRangeCases[] = {")
class RangeBit:
    def __init__(self,n): self.n=n; self.b1=[0]*(n+2); self.b2=[0]*(n+2)
    def _add(self,b,i,v):
        i+=1
        while i<=self.n: b[i]+=v; i+=i&-i
    def _sum(self,b,i):
        i+=1; s=0
        while i>0: s+=b[i]; i-=i&-i
        return s
    def addr(self,l,r,v):
        self._add(self.b1,l,v); self._add(self.b1,r+1,-v)
        self._add(self.b2,l,v*l); self._add(self.b2,r+1,-v*(r+1))
    def pre(self,i): return self._sum(self.b1,i)*(i+1)-self._sum(self.b2,i)
    def rng(self,l,r): return self.pre(r)-(self.pre(l-1) if l>0 else 0)
for _ in range(2):
    n=8; rb=RangeBit(n); ops=[]
    for _ in range(12):
        r=random.random()
        if r<0.55:
            a=random.randrange(n); b=random.randrange(a,n); v=random.randint(-5,9)
            rb.addr(a,b,v); ops.append((0,a,b,v,0))
        elif r<0.8:
            i=random.randrange(n); ops.append((1,i,0,0,rb.pre(i)))
        else:
            a=random.randrange(n); b=random.randrange(a,n); ops.append((2,a,b,0,rb.rng(a,b)))
    emit("        {")
    emit(f"            {n}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 3) 二维 BIT
emit("    // 二维 BIT")
emit("    struct Fenwick2dOp { int kind; int a; int b; int c; int d; int expected; };")
emit("    struct Fenwick2dCase { int rows; int cols; int opCount; Fenwick2dOp ops[12]; };")
emit("    inline constexpr Fenwick2dCase Fenwick2dCases[] = {")
class Bit2:
    def __init__(self,r,c): self.r=r; self.c=c; self.t=[[0]*(c+1) for _ in range(r+1)]
    def add(self,x,y,v):
        i=x+1
        while i<=self.r:
            j=y+1
            while j<=self.c: self.t[i][j]+=v; j+=j&-j
            i+=i&-i
    def pre(self,x,y):
        s=0; i=x+1
        while i>0:
            j=y+1
            while j>0: s+=self.t[i][j]; j-=j&-j
            i-=i&-i
        return s
    def rng(self,x1,y1,x2,y2):
        s=self.pre(x2,y2)
        if x1>0: s-=self.pre(x1-1,y2)
        if y1>0: s-=self.pre(x2,y1-1)
        if x1>0 and y1>0: s+=self.pre(x1-1,y1-1)
        return s
for r,c in [(4,4),(3,7),(7,3),(1,6),(5,1)]:
    b=Bit2(r,c); ops=[]
    for _ in range(12):
        if random.random()<0.6:
            x=random.randrange(r); y=random.randrange(c); v=random.randint(0,9)
            b.add(x,y,v); ops.append((0,x,y,v,0,0))
        elif random.random()<0.5:
            x=random.randrange(r); y=random.randrange(c); ops.append((1,x,y,0,0,b.pre(x,y)))
        else:
            x1=random.randrange(r); x2=random.randrange(x1,r)
            y1=random.randrange(c); y2=random.randrange(y1,c)
            ops.append((2,x1,y1,x2,y2,b.rng(x1,y1,x2,y2)))
    emit("        {")
    emit(f"            {r}, {c}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round213Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round213Vectors.h")
