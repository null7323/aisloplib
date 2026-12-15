#!/usr/bin/env python3
"""第 251 轮 oracle：着色器变体表（开关名、关键字文本、变体键、组合数、掩码校验）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round251_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=定义开关(位) 1=开关数 2=关键字文本长度(掩码) 3=关键字文本哈希")
emit("    //       4=变体键低32位(掩码) 5=组合数 6=掩码是否合法 7=置位数个数")
emit("    struct Sp251Op { int kind; int a; long long expected; };")
emit("    struct Sp251Case { int opCount; Sp251Op ops[20]; };")
emit("    inline constexpr Sp251Case Sp251Cases[] = {")

MAX=16
def fnv64(bs):
    h=14695981039346656037
    for b in bs: h=((h^b)*1099511628211)&((1<<64)-1)
    return h

class T:
    def __init__(self):
        self.flags={}  # bit -> name
    def define(self,bit):
        if len(self.flags)>=MAX: return 0   # 与"重复注册"同为拒绝（bool 语义）
        if bit in self.flags: return 0
        if bit<0 or bit>=32: return 0
        self.flags[bit]="FLAG_%d"%bit
        return 1
    def text(self,mask):
        names=[self.flags[b] for b in sorted(self.flags) if (mask>>b)&1]
        return " ".join(names)
    def key(self,mask):
        base=14695981039346656037
        for ch in self.text(mask): base=((base^ord(ch))*1099511628211)&((1<<64)-1)
        return base&0xFFFFFFFF
    def combos(self): return 1<<len(self.flags)
    def valid(self,mask):
        defined=0
        for b in self.flags: defined|=1<<b
        return 1 if (mask & ~defined)==0 else 0
    def setbits(self,mask):
        return sum(1 for b in self.flags if (mask>>b)&1)

def simulate(ops):
    t=T(); res=[]
    for kind,a in ops:
        if kind==0: res.append(t.define(a))
        elif kind==1: res.append(len(t.flags))
        elif kind==2: res.append(len(t.text(a)))
        elif kind==3: res.append(fnv64(t.text(a).encode()) & 0xFFFFFFFF)
        elif kind==4: res.append(t.key(a))
        elif kind==5: res.append(t.combos())
        elif kind==6: res.append(t.valid(a))
        else: res.append(t.setbits(a))
    return res

CASES=[
 [(0,0),(0,1),(0,2),(1,0),(2,0),(2,1),(2,7),(3,5),(4,5),(5,0),(6,7),(6,8),(7,7)],
 [(0,0),(0,3),(0,0),(1,0),(2,9),(2,8),(4,9),(4,0),(6,15),(6,9)],
 [(0,15),(0,16),(1,0),(5,0),(7,65535),(6,65535)],
 [(0,0),(0,1),(0,2),(0,3),(0,4),(0,5),(0,6),(0,7),(0,8),(0,9),(0,10),(0,11),(0,12),(0,13),(0,14),(0,15),(0,16),(1,0),(5,0)],
 [(2,0),(5,0),(1,0),(6,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,a),exp in zip(ops,res):
        emit(f"                {{ {kind}, {a}, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round251Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round251Vectors.h")
