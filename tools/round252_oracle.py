#!/usr/bin/env python3
"""第 252 轮 oracle：资源状态与屏障规划（最简状态迁移、冗余屏障、冒险检测）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round252_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=设状态(资源,状态) 1=要求(资源,状态)→是否需要屏障 2=提交 3=屏障数")
emit("    //       4=冗余数 5=当前状态 6=冒险数(要求写但当前是只读且未提交)")
emit("    struct Bp252Op { int kind; int a; int b; long long expected; };")
emit("    struct Bp252Case { int opCount; Bp252Op ops[20]; };")
emit("    inline constexpr Bp252Case Bp252Cases[] = {")

# 状态：0=Common 1=ShaderRead 2=UnorderedAccess 3=RenderTarget 4=DepthWrite 5=CopySource 6=CopyDest
READ_ONLY={0,1,5}

class P:
    def __init__(self):
        self.state=[0]*8
        self.pending=[]
        self.barriers=0
        self.redundant=0
        self.hazards=0
    def set(self,r,s): self.state[r]=s; self.pending=[]
    def require(self,r,s):
        # 写状态（UAV/RT/Depth/CopyDest）而当前是只读状态且未提交 → 冒险
        if s not in READ_ONLY and self.state[r] in READ_ONLY:
            self.hazards+=1
            return 1
        if self.state[r]==s:
            return 0
        return 1
    def apply(self,r,s):
        if self.state[r]==s: self.redundant+=1
        else:
            self.state[r]=s; self.barriers+=1

def simulate(ops):
    p=P(); res=[]
    for kind,a,b in ops:
        if kind==0: p.set(a,b); res.append(0)
        elif kind==1: res.append(p.require(a,b))
        elif kind==2: p.apply(a,b); res.append(0)
        elif kind==3: res.append(p.barriers)
        elif kind==4: res.append(p.redundant)
        elif kind==5: res.append(p.state[a])
        else: res.append(p.hazards)
    return res

CASES=[
 [(1,0,1),(2,0,1),(3,0,0),(0,0,2),(1,0,2),(2,0,2),(3,0,0),(4,0,0),(5,0,0)],
 [(2,0,1),(2,0,1),(4,0,0),(3,0,0)],
 [(0,1,1),(1,1,2),(6,0,0),(2,1,2),(3,0,0),(5,1,0)],
 [(0,2,0),(1,2,3),(2,2,3),(1,2,3),(2,2,3),(3,0,0),(4,0,0)],
 [(0,3,5),(1,3,6),(2,3,6),(5,3,0),(6,0,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,a,b),exp in zip(ops,res):
        emit(f"                {{ {kind}, {a}, {b}, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round252Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round252Vectors.h")
