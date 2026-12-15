#!/usr/bin/env python3
"""第 263 轮 oracle：着色器诊断收集（错误/警告计数、去重、稳定文本）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round263_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=添加(级别 a:0信息/1警告/2错误, 码 b, 文件 c, 行 d, 列 e)")
emit("    //       1=错误数 2=警告数 3=去重后条数 4=第 a 条格式化文本哈希 5=是否有错误")
emit("    struct Sd263Op { int kind; int a,b,c,d,e; long long expected; };")
emit("    struct Sd263Case { int opCount; Sd263Op ops[16]; };")
emit("    inline constexpr Sd263Case Sd263Cases[] = {")

FILES=['a.hlsl','b.wgsl','c.glsl']
SEV=['info','warning','error']
def fnv(t):
    h=14695981039346656037
    for ch in t: h=((h^ord(ch))*1099511628211)&((1<<64)-1)
    return h&0xFFFFFFFF

class D:
    def __init__(self): self.items=[]
    def add(self,sev,code,f,line,col):
        if len(self.items)>=32: return 0
        item=(sev,code,f,line,col)
        if item in self.items: return 0   # 与 C++ 一致：重复诊断直接拒绝
        self.items.append(item);return 1
    def count(self,sev): return sum(1 for x in self.items if x[0]==sev)
    def has_error(self): return 1 if self.count(2) else 0
    def dedupe(self):
        seen=set()
        for x in self.items: seen.add(x)
        return len(seen)
    def fmt(self,i):
        if i>=len(self.items): return ''
        sev,code,f,line,col=self.items[i]
        return '%s:%d:%d: %s E%04d: message %d'%(FILES[f],line,col,SEV[sev],code,code)

def simulate(ops):
    d=D();res=[]
    for kind,a,b,c,dd,e in ops:
        if kind==0: res.append(d.add(a,b,c,dd,e))
        elif kind==1: res.append(d.count(2))
        elif kind==2: res.append(d.count(1))
        elif kind==3: res.append(d.dedupe())
        elif kind==4: res.append(fnv(d.fmt(a)))
        else: res.append(d.has_error())
    return res

CASES=[
 [(0,2,1001,0,10,3),(0,1,1002,0,10,5),(0,2,1001,0,10,3),(1,0,0,0,0,0),(2,0,0,0,0,0),
  (3,0,0,0,0,0),(4,0,0,0,0,0),(4,1,0,0,0,0),(5,0,0,0,0,0)],
 [(0,1,7,1,2,1),(0,0,8,2,3,4),(1,0,0,0,0,0),(2,0,0,0,0,0),(3,0,0,0,0,0),(5,0,0,0,0,0)],
 [(4,0,0,0,0,0),(4,99,0,0,0,0),(5,0,0,0,0,0),(3,0,0,0,0,0)],
 [(0,2,1,0,1,1),(0,2,1,0,1,1),(0,2,1,0,1,2),(3,0,0,0,0,0),(1,0,0,0,0,0),(5,0,0,0,0,0)],
]
for case in CASES:
    res=simulate(case)
    emit("        {")
    emit(f"            {len(case)}, {{")
    for op,exp in zip(case,res):
        emit(f"                {{ {', '.join(str(x) for x in op[:6])}, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round263Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round263Vectors.h")
