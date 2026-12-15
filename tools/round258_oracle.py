#!/usr/bin/env python3
"""第 258 轮 oracle：内核目录（按名注册/查找/删除、重复拒绝、稳定变体键）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round258_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=注册(名字编号,签名键,派发键) 1=查找 2=下标 3=条目数")
emit("    //       4=条目变体键低32位 5=删除 6=目录指纹低32位")
emit("    struct Kc258Op { int kind; int a; int b; int c; long long expected; };")
emit("    struct Kc258Case { int opCount; Kc258Op ops[18]; };")
emit("    inline constexpr Kc258Case Kc258Cases[] = {")

NAMES=['clear','reduce','scan','hist','sort']
def fnv(bs):
    h=14695981039346656037
    for b in bs: h=((h^b)*1099511628211)&((1<<64)-1)
    return h&0xFFFFFFFF

class C:
    def __init__(self): self.entries=[]
    def reg(self,idx,sig,disp):
        name=NAMES[idx]
        if any(e[0]==name for e in self.entries): return 0
        if len(self.entries)>=16: return 0
        self.entries.append((name,sig,disp)); return 1
    def find(self,idx): return 1 if any(e[0]==NAMES[idx] for e in self.entries) else 0
    def index(self,idx):
        for i,e in enumerate(self.entries):
            if e[0]==NAMES[idx]: return i
        return -1
    def key(self,idx):
        i=self.index(idx)
        if i<0: return 0
        name,sig,disp=self.entries[i]
        bs=list(name.encode())+[(sig>>k)&0xFF for k in (0,8,16,24,32,40,48,56)] + \
           [(disp>>k)&0xFF for k in (0,8,16,24,32,40,48,56)]
        return fnv(bs)
    def remove(self,idx):
        i=self.index(idx)
        if i<0: return 0
        self.entries.pop(i); return 1
    def fingerprint(self):
        bs=[]
        for name,sig,disp in self.entries:
            bs+=list(name.encode())+[(sig>>k)&0xFF for k in (0,8,16,24,32,40,48,56)]+ \
               [(disp>>k)&0xFF for k in (0,8,16,24,32,40,48,56)]
        return fnv(bs)

def simulate(ops):
    c=C();res=[]
    for kind,a,b,cc in ops:
        if kind==0: res.append(c.reg(a,b,cc))
        elif kind==1: res.append(c.find(a))
        elif kind==2: res.append(c.index(a))
        elif kind==3: res.append(len(c.entries))
        elif kind==4: res.append(c.key(a))
        elif kind==5: res.append(c.remove(a))
        else: res.append(c.fingerprint())
    return res

CASES=[
 [(0,0,11,22),(0,1,12,23),(3,0,0,0),(1,1,0,0),(2,1,0,0),(4,1,0,0),(6,0,0,0),
  (5,0,0,0),(3,0,0,0),(2,1,0,0),(1,0,0,0),(6,0,0,0)],
 [(0,0,1,2),(0,0,3,4),(3,0,0,0),(4,4,0,0),(1,4,0,0)],
 [(0,4,7,8),(0,3,9,10),(2,0,0,0),(2,1,0,0),(5,0,0,0),(2,0,0,0),(3,0,0,0)],
 [(3,0,0,0),(4,0,0,0),(6,0,0,0),(5,2,0,0),(1,2,0,0)],
]
for case in CASES:
    res=simulate(case)
    emit("        {")
    emit(f"            {len(case)}, {{")
    for (kind,a,b,cc),exp in zip(case,res):
        emit(f"                {{ {kind}, {a}, {b}, {cc}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round258Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round258Vectors.h")
