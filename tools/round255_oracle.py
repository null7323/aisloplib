#!/usr/bin/env python3
"""第 255 轮 oracle：GPU 栅栏跟踪（提交/完成、就绪判定、滞后与停滞）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round255_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=提交(值) 1=GPU 完成到(值) 2=是否就绪(值) 3=待处理数 4=滞后值")
emit("    //       5=最后提交 6=最后完成 7=是否停滞(阈值)")
emit("    struct Ft255Op { int kind; int a; int expected; };")
emit("    struct Ft255Case { int opCount; Ft255Op ops[16]; };")
emit("    inline constexpr Ft255Case Ft255Cases[] = {")

class F:
    def __init__(self):
        self.submitted=[]; self.gpu=0
    def submit(self,v):
        if v>self.submitted[-1] if self.submitted else True: self.submitted.append(v)
    def complete(self,v):
        if v>self.gpu: self.gpu=v
    def ready(self,v): return 1 if v<=self.gpu else 0
    def pending(self): return sum(1 for v in self.submitted if v>self.gpu)
    def lag(self): return (self.submitted[-1]-self.gpu) if self.submitted else 0
    def last(self): return self.submitted[-1] if self.submitted else 0
    def stalled(self,t): return 1 if (self.submitted[-1]-self.gpu if self.submitted else 0)>t else 0

def simulate(ops):
    f=F();res=[]
    for item in ops:
        kind,a = item[0],item[1]
        if kind==0: f.submit(a);res.append(0)
        elif kind==1: f.complete(a);res.append(0)
        elif kind==2: res.append(f.ready(a))
        elif kind==3: res.append(f.pending())
        elif kind==4: res.append(f.lag())
        elif kind==5: res.append(f.last())
        elif kind==6: res.append(f.gpu)
        else: res.append(f.stalled(a))
    return res

CASES=[
 [(0,10),(0,20),(0,30),(3,0,0),(4,0,0),(5,0,0),(6,0,0),(2,20,0),(2,30,0),
  (1,20),(3,0,0),(4,0,0),(2,20,0),(3,0,0),(7,15,0),(6,0,0)],
 [(1,100),(2,100,0),(3,0,0),(4,0,0),(5,0,0),(6,0,0),(7,0,0)],
 [(0,5),(0,3),(5,0,0),(3,0,0),(1,4),(4,0,0),(6,0,0)],
 [(0,100),(2,99,0),(2,100,0),(2,101,0),(7,10,0),(4,0,0),(1,100),(7,10,0)],
]
for case in CASES:
    res=simulate(case)
    emit("        {")
    emit(f"            {len(case)}, {{")
    for item,exp in zip(case,res):
        kind,a = item[0],item[1]
        emit(f"                {{ {kind}, {a}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round255Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round255Vectors.h")
