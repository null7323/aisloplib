#!/usr/bin/env python3
"""第 256 轮 oracle：GPU 时间戳分析（环形样本、最值/中位数/均值、回绕）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round256_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=开始(时间戳) 1=结束(时间戳)→样本纳入 2=样本数 3=总纳秒 4=最小微秒")
emit("    //       5=最大微秒 6=中位微秒(排序后 count/2) 7=平均微秒 8=回绕次数")
emit("    struct Tp256Op { int kind; long long a; long long expected; };")
emit("    struct Tp256Case { int opCount; Tp256Op ops[24]; };")
emit("    inline constexpr Tp256Case Tp256Cases[] = {")

CAP=8
class P:
    def __init__(self):
        self.samples=[]; self.begin=None; self.wraps=0
    def start(self,t): self.begin=t
    def finish(self,t):
        if self.begin is None: return
        d=max(0,t-self.begin); self.begin=None
        if len(self.samples)>=CAP:
            self.samples.pop(0); self.wraps+=1
        self.samples.append(d)
    def total(self): return sum(self.samples)
    def minimum(self): return min(self.samples)//1000 if self.samples else 0
    def maximum(self): return max(self.samples)//1000 if self.samples else 0
    def median(self):
        if not self.samples: return 0
        s=sorted(self.samples); return s[len(s)//2]//1000
    def average(self):
        if not self.samples: return 0
        return (self.total()//len(self.samples))//1000

def simulate(ops):
    p=P(); res=[]
    for item in ops:
        kind,a = item[0],item[1]
        if kind==0: p.start(a);res.append(0)
        elif kind==1: p.finish(a);res.append(0)
        elif kind==2: res.append(len(p.samples))
        elif kind==3: res.append(p.total())
        elif kind==4: res.append(p.minimum())
        elif kind==5: res.append(p.maximum())
        elif kind==6: res.append(p.median())
        elif kind==7: res.append(p.average())
        else: res.append(p.wraps)
    return res

CASES=[
 [(0,1000),(1,3000),(0,10000),(1,16000),(0,20000),(1,27000),(2,0,0),(3,0,0),(4,0,0),
  (5,0,0),(6,0,0),(7,0,0),(8,0,0)],
 [(0,0),(1,0),(2,0,0),(4,0,0),(5,0,0),(6,0,0),(7,0,0)],
 [(0,100),(1,50),(2,0,0),(4,0,0),(3,0,0),(0,1000),(1,1100),(2,0,0),(4,0,0),(5,0,0)],
 [(0,0),(1,1000),(0,1000),(1,3000),(0,3000),(1,6000),(0,6000),(1,10000),
  (0,10000),(1,15000),(0,15000),(1,21000),(0,21000),(1,28000),(0,28000),(1,36000),
  (0,36000),(1,45000),(2,0,0),(3,0,0),(8,0,0),(6,0,0)],
]
for case in CASES:
    res=simulate(case)
    emit("        {")
    emit(f"            {len(case)}, {{")
    for item,exp in zip(case,res):
        kind,a = item[0],item[1]
        emit(f"                {{ {kind}, {a}LL, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round256Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round256Vectors.h")
