#!/usr/bin/env python3
"""第 260 轮 oracle：子资源范围（归一化、重叠/包含、交集、扁平索引）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round260_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=归一化第 a 个范围(b=起mip,c=mip数,d=起slice,e=slice数,f=总mip,g=总slice)")
emit("    //       1=范围 a 的子资源数 2=范围 a,b 是否重叠 3=范围 a 是否包含 b")
emit("    //       4=交集数量 5=范围 b 第 a 项的 mip 6=范围 b 第 a 项的 slice")
emit("    struct Sr260Op { int kind; int a,b,c,d,e,f,g; long long expected; };")
emit("    struct Sr260Case { int opCount; Sr260Op ops[16]; };")
emit("    inline constexpr Sr260Case Sr260Cases[] = {")

class R:
    def __init__(self): self.mb=0;self.mc=0;self.sb=0;self.sc=0
    def normalize(self,mb,mc,sb,sc,tm,ts):
        if mb>=tm or sb>=ts or mc==0 or sc==0:
            self.mb=self.mc=self.sb=self.sc=0;return 0
        self.mb=mb;self.mc=min(mc,tm-mb);self.sb=sb;self.sc=min(sc,ts-sb);return 1
    def count(self): return self.mc*self.sc
    def valid(self): return self.mc>0 and self.sc>0
    @staticmethod
    def overlap(a,b):
        if not a.valid() or not b.valid(): return False
        return a.mb < b.mb+b.mc and b.mb < a.mb+a.mc and a.sb < b.sb+b.sc and b.sb < a.sb+a.sc
    @staticmethod
    def contains(a,b):
        if not a.valid() or not b.valid(): return False
        return a.mb<=b.mb and b.mb+b.mc<=a.mb+a.mc and a.sb<=b.sb and b.sb+b.sc<=a.sb+a.sc
    @staticmethod
    def inter(a,b):
        if not R.overlap(a,b): return 0
        m=min(a.mb+a.mc,b.mb+b.mc)-max(a.mb,b.mb)
        s=min(a.sb+a.sc,b.sb+b.sc)-max(a.sb,b.sb)
        return m*s
    def mip_at(self,i): return self.mb + i//self.sc if self.sc else 0
    def slice_at(self,i): return self.sb + i%self.sc if self.sc else 0

def simulate(ops):
    rs=[R(),R()];res=[]
    for op in ops:
        kind,a,b,c,d,e,f,g=op[:8]
        if kind==0: res.append(rs[a].normalize(b,c,d,e,f,g))
        elif kind==1: res.append(rs[a].count())
        elif kind==2: res.append(1 if R.overlap(rs[a],rs[b]) else 0)
        elif kind==3: res.append(1 if R.contains(rs[a],rs[b]) else 0)
        elif kind==4: res.append(R.inter(rs[0],rs[1]))
        elif kind==5: res.append(rs[b].mip_at(a))
        else: res.append(rs[b].slice_at(a))
    return res

CASES=[
 [(0,0,0,11,0,3,11,4,1),(0,1,2,5,1,2,11,4,1),(1,0,0,0,0,0,0,0,0),(1,1,0,0,0,0,0,0,0),
  (2,0,1,0,0,0,0,0,0),(3,0,1,0,0,0,0,0,0),(4,0,0,0,0,0,0,0,0),(5,3,1,0,0,0,0,0,0),(6,3,1,0,0,0,0,0,0)],
 [(0,0,0,11,0,4,11,4,1),(0,1,3,4,0,4,11,4,1),(2,0,1,0,0,0,0,0,0),(4,0,0,0,0,0,0,0,0),
  (3,0,1,0,0,0,0,0,0),(1,1,0,0,0,0,0,0,0)],
 [(0,0,1,20,1,20,11,4,1),(0,1,3,2,2,2,11,4,1),(3,0,1,0,0,0,0,0,0),(4,0,0,0,0,0,0,0,0),
  (5,0,1,0,0,0,0,0,0),(6,0,1,0,0,0,0,0,0)],
 [(0,0,99,2,0,2,11,4,0),(1,0,0,0,0,0,0,0,0),(0,0,0,0,0,0,0,0,0),(1,0,0,0,0,0,0,0,0),
  (5,0,0,0,0,0,0,0,0),(6,0,0,0,0,0,0,0,0)],
]
for case in CASES:
    res=simulate(case)
    emit("        {")
    emit(f"            {len(case)}, {{")
    for op,exp in zip(case,res):
        emit(f"                {{ {', '.join(str(x) for x in op[:8])}, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round260Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round260Vectors.h")
