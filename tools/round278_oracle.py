#!/usr/bin/env python3
"""第 278 轮 oracle：4 盒批量视锥剔除（平面正顶点判定，SSE2 同结果）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round278_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Fb278Case { float planes[6][4]; float mins[3][4]; float maxs[3][4];")
emit("                       int visible[4]; int count; };")
emit("    inline constexpr Fb278Case Fb278Cases[] = {")

def f(v): return ('%.6ff' % v)
# 单位视锥（OpenGL：x,y,z ∈ [-w,w]，近 -w 远 w）
def planes_for(l,r,b,t,n,fa):
    # 简化：直接给轴对齐盒视锥 [l,r]x[b,t]x[n,fa]
    return [ [1,0,0,-l], [-1,0,0,r], [0,1,0,-b], [0,-1,0,t], [0,0,1,-n], [0,0,-1,fa] ]

CASES=[
 (planes_for(-1,1,-1,1,-1,1),
  [[-0.5]*4,[ -0.5]*4,[-0.5]*4],
  [[0.5]*4,[0.5]*4,[0.5]*4]),
 (planes_for(-1,1,-1,1,-1,1),
  [[-0.5,-2.0,0.0,0.9],[ -0.5,-2.0,0.0,0.9],[-0.5,-2.0,0.0,0.9]],
  [[0.5,-1.5,0.2,1.1],[0.5,-1.5,0.2,1.1],[0.5,-1.5,0.2,1.1]]),
 (planes_for(-2,2,-2,2,-3,3),
  [[-10.0,-0.2,0.0,2.0],[-10.0,-0.2,0.0,2.0],[-10.0,-0.2,0.0,2.0]],
  [[-9.0,0.2,0.1,2.1],[-9.0,0.2,0.1,2.1],[-9.0,0.2,0.1,2.1]]),
]
for planes,mins,maxs in CASES:
    vis=[]
    for lane in range(4):
        ok=True
        for A,B,C,D in planes:
            px=mins[0][lane] if A>=0 else maxs[0][lane]
            py=mins[1][lane] if B>=0 else maxs[1][lane]
            pz=mins[2][lane] if C>=0 else maxs[2][lane]
            if A*px+B*py+C*pz+D<0: ok=False;break
        vis.append(1 if ok else 0)
    emit("        {")
    emit("            {")
    for p in planes: emit("                { "+', '.join(f(x) for x in p)+" },")
    emit("            },")
    emit("            {")
    for axis in range(3): emit("                { "+', '.join(f(x) for x in mins[axis])+" },")
    emit("            },")
    emit("            {")
    for axis in range(3): emit("                { "+', '.join(f(x) for x in maxs[axis])+" },")
    emit("            },")
    emit("            { "+', '.join(str(x) for x in vis)+" }, "+str(sum(vis)))
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round278Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round278Vectors.h")
