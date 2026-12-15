#!/usr/bin/env python3
"""第 246 轮 oracle：绑定组布局（槽位冲突、描述符计数、上限校验、布局键）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round246_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=添加(槽,类型,数量,阶段掩码)→0 或错误位 1=某类描述符总数 2=总数")
emit("    //       3=按上限校验 4=布局键低32位 5=绑定条数")
emit("    struct BgOp { int kind; int a; int b; int c; int d; long long expected; };")
emit("    struct BgCase { int opCount; int maxSamplers; int maxTextures; int maxBuffers; BgOp ops[20]; };")
emit("    inline constexpr BgCase BgCases[] = {")

MAXB=16
def fnv64(bs):
    h=14695981039346656037
    for b in bs: h=((h^b)*1099511628211)&((1<<64)-1)
    return h

class L:
    def __init__(self):
        self.entries=[]  # (binding, kind, count, stage)
    def add(self,binding,kind,count,stage):
        e=0
        if len(self.entries)>=MAXB: e|=1<<3
        if any(x[0]==binding for x in self.entries): e|=1<<0
        if count==0: e|=1<<1
        if stage==0: e|=1<<2
        if binding>=32: e|=1<<4
        if e: return e
        self.entries.append((binding,kind,count,stage))
        return 0
    def count(self,kind):
        return sum(x[2] for x in self.entries if x[1]==kind)
    def total(self): return sum(x[2] for x in self.entries)
    def check(self,ms,mt,mb):
        e=0
        samplers=self.count(2)+self.count(5)
        textures=self.count(3)+self.count(4)+self.count(5)
        buffers=self.count(0)+self.count(1)
        if ms and samplers>ms: e|=1<<5
        if mt and textures>mt: e|=1<<6
        if mb and buffers>mb: e|=1<<7
        return e
    def key(self):
        bs=[len(self.entries)]
        for b,k,c,s in self.entries: bs+=[b,k,c&0xFF,(c>>8)&0xFF,s]
        return fnv64(bs)&0xFFFFFFFF

def simulate(case):
    l=L(); res=[]
    ms,mt,mb=case[0],case[1],case[2]
    for kind,a,b,c,d in case[3]:
        if kind==0: res.append(l.add(a,b,c,d))
        elif kind==1: res.append(l.count(a))
        elif kind==2: res.append(l.total())
        elif kind==3: res.append(l.check(ms,mt,mb))
        elif kind==4: res.append(l.key())
        else: res.append(len(l.entries))
    return res

CASES=[
 (16,16,8, [(0,0,0,1,4),(0,1,1,1,4),(1,0,0,0,0),(1,1,0,0,0),(2,0,0,0,0),
            (3,0,0,0,0),(4,0,0,0,0),(5,0,0,0,0)]),
 (16,16,8, [(0,0,0,1,4),(0,1,1,1,4),(1,0,0,0,0),(5,0,0,0,0),(4,0,0,0,0)]),
 (16,16,8, [(0,0,0,1,4),(0,1,1,1,4),(0,2,2,0,0),(0,3,2,0,0),(0,4,2,0,0),
            (5,0,0,0,0),(3,0,0,0,0),(4,0,0,0,0)]),
 (4,4,2, [(0,0,0,1,4),(0,1,1,1,4),(0,2,1,3,4),(0,3,1,3,4),(0,4,1,3,4),
            (3,0,0,0,0),(1,3,0,0,0),(2,0,0,0,0)]),
 (16,16,8, [(0,0,0,0,0),(5,0,0,0,0),(0,0,0,1,4),(0,0,0,1,4),(5,0,0,0,0)]),
 (16,16,8, [(0,5,0,2,7),(0,6,1,1,1),(0,7,1,1,1),(0,8,1,1,1),(0,9,1,1,1),
            (0,10,1,1,1),(0,11,1,1,1),(0,12,1,1,1),(0,13,1,1,1),(0,14,1,1,1),
            (0,15,1,1,1),(0,16,1,1,1),(0,17,1,1,1),(0,18,1,1,1),(0,19,1,1,1),
            (0,20,1,1,1),(0,21,1,1,1),(0,22,1,1,1),(5,0,0,0,0)]),
]
for case in CASES:
    res=simulate(case)
    emit("        {")
    emit(f"            {len(case[3])}, {case[0]}, {case[1]}, {case[2]}, {{")
    for (kind,a,b,c,d),exp in zip(case[3],res):
        emit(f"                {{ {kind}, {a}, {b}, {c}, {d}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round246Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round246Vectors.h")
