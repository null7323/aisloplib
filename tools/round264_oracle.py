#!/usr/bin/env python3
"""第 264 轮 oracle：确定性队列调度（依赖、优先级、同优先级注册序、循环拒绝）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round264_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=添加(优先级 a, 依赖索引 b, 成本 c) 1=调度→条数 2=序中第 a 位")
emit("    //       3=总成本 4=跳过次数 5=最高优先级任务的注册下标")
emit("    struct Qs264Op { int kind; unsigned int a,b,c; long long expected; };")
emit("    struct Qs264Case { int opCount; Qs264Op ops[16]; };")
emit("    inline constexpr Qs264Case Qs264Cases[] = {")

NONE=0xFFFFFFFF
class Q:
    def __init__(self): self.tasks=[];self.order=[];self.skips=0;self.cost=0;self.ok=False
    def add(self,p,dep,c):
        if len(self.tasks)>=16: return 0
        self.tasks.append((p,dep,c));return 1
    def schedule(self):
        n=len(self.tasks);done=[False]*n;order=[];skips=0;cost=0
        while len(order)<n:
            ready=[i for i in range(n) if not done[i] and (self.tasks[i][1]==NONE or done[self.tasks[i][1]])]
            if not ready:
                self.ok=False;return 0
            pick=max(ready,key=lambda i:(self.tasks[i][0],-i))
            skips+=sum(1 for i in range(n) if not done[i] and self.tasks[i][1]!=NONE and not done[self.tasks[i][1]])
            done[pick]=True;order.append(pick);cost+=self.tasks[pick][2]
        self.order=order;self.skips=skips;self.cost=cost;self.ok=True
        return n
    def at(self,i): return self.order[i] if i<len(self.order) else -1
    def maxprio(self):
        if not self.tasks: return -1
        best=0
        for i,t in enumerate(self.tasks):
            if t[0]>self.tasks[best][0]: best=i
        return best

def simulate(ops):
    q=Q();res=[]
    for kind,a,b,c in ops:
        if kind==0: res.append(q.add(a,b,c))
        elif kind==1: res.append(q.schedule())
        elif kind==2: res.append(q.at(a))
        elif kind==3: res.append(q.cost)
        elif kind==4: res.append(q.skips)
        else: res.append(q.maxprio())
    return res

CASES=[
 [(0,1,NONE,10),(0,3,NONE,20),(0,2,0,30),(1,0,0,0),(2,0,0,0),(2,1,0,0),(2,2,0,0),
  (3,0,0,0),(4,0,0,0),(5,0,0,0)],
 [(0,5,NONE,1),(0,1,NONE,2),(0,1,NONE,3),(1,0,0,0),(2,0,0,0),(2,1,0,0),(2,2,0,0),(5,0,0,0)],
 [(0,1,1,5),(0,1,0,5),(1,0,0,0),(2,0,0,0),(5,0,0,0)],
 [(1,0,0,0),(2,0,0,0),(3,0,0,0),(4,0,0,0),(5,0,0,0)],
 [(0,2,NONE,7),(0,0,0,3),(0,1,1,4),(0,3,0,9),(1,0,0,0),(2,0,0,0),(2,1,0,0),(2,2,0,0),
  (2,3,0,0),(3,0,0,0),(4,0,0,0)],
]
for case in CASES:
    res=simulate(case)
    emit("        {")
    emit(f"            {len(case)}, {{")
    for op,exp in zip(case,res):
        vals=[('%du'%NONE) if x==NONE else ('%du'%x) for x in op[:4]]
        emit(f"                {{ {', '.join(str(x) for x in vals)}, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round264Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round264Vectors.h")
