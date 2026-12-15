#!/usr/bin/env python3
"""第 286 轮 oracle：4 路批量碰撞检测（球-球 / 盒-盒 / 球-盒）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round286_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Cl286Case { float centerA[3][4]; float radiusA[4]; float centerB[3][4]; float radiusB[4];")
emit("                       float minA[3][4]; float maxA[3][4]; float minB[3][4]; float maxB[3][4];")
emit("                       int sphereSphere[4]; int aabbAabb[4]; int sphereAabb[4]; };")
emit("    inline constexpr Cl286Case Cl286Cases[] = {")

def f(v): return ('%.6ff' % v)

CASES=[
 ([[0,5,0,10],[0,5,0,10],[0,5,0,10]],[1,1,1,1],
  [[1.5,10,0,12],[0,5,0,10],[0,5,0,10]],[1,1,1,1],
  [[-1]*4,[-1]*4,[-1]*4],[[1]*4,[1]*4,[1]*4],
  [[0]*4,[0]*4,[0]*4],[[2]*4,[2]*4,[2]*4]),
 ([[0,0,0,0],[0,0,0,0],[0,0,0,0]],[2,2,2,2],
  [[3,0,0,10],[0,4,0,0],[0,0,5,0]],[2,2,2,2],
  [[0,10,-3,2],[0,10,-3,2],[0,10,-3,2]],[[1,11,-2,3],[1,11,-2,3],[1,11,-2,3]],
  [[2,-5,4,-2],[2,-5,4,-2],[2,-5,4,-2]],[[3,-4,5,-1],[3,-4,5,-1],[3,-4,5,-1]]),
]
for ca,ra,cb,rb,mina,maxa,minb,maxb in CASES:
    ss=[1 if sum((ca[a][l]-cb[a][l])**2 for a in range(3))<=(ra[l]+rb[l])**2 else 0 for l in range(4)]
    aa=[1 if all(mina[a][l]<=maxb[a][l] and minb[a][l]<=maxa[a][l] for a in range(3)) else 0 for l in range(4)]
    sa=[]
    for l in range(4):
        d2=0.0
        for a in range(3):
            v=ca[a][l]
            if v<minb[a][l]: v=minb[a][l]
            elif v>maxb[a][l]: v=maxb[a][l]
            d2+=(ca[a][l]-v)**2
        sa.append(1 if d2<=ra[l]*ra[l] else 0)
    emit("        {")
    for name,arr in (("centerA",ca),("radiusA",[ra]),("centerB",cb),("radiusB",[rb]),
                     ("minA",mina),("maxA",maxa),("minB",minb),("maxB",maxb)):
        if name.startswith("radius"):
            emit(f"            {{ {', '.join(f(x) for x in arr[0])} }},")
        else:
            emit("            {")
            for a in range(3): emit("                { "+', '.join(f(x) for x in arr[a])+" },")
            emit("            },")
    emit("            { "+', '.join(map(str,ss))+" }, { "+', '.join(map(str,aa))+" }, { "+', '.join(map(str,sa))+" }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round286Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round286Vectors.h")
