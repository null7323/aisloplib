#!/usr/bin/env python3
"""第 284 轮 oracle：顶点变换（4 顶点 SoA × 4x4 矩阵；法线 3x3 与归一化）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round284_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Vt284Case { float matrix[16]; float normalMatrix[9];")
emit("                       float positions[12]; float normals[12];")
emit("                       float outPositions[12]; float outNormals[12]; float outNormalized[12]; };")
emit("    inline constexpr Vt284Case Vt284Cases[] = {")

import math
def f(v): return ('%.6ff' % v)

CASES=[
 ([1,0,0,1, 0,1,0,2, 0,0,1,3, 0,0,0,1],
  [1,0,0, 0,1,0, 0,0,1],
  [0,0,0, 1,0,0, 0,1,0, 1,1,1],
  [1,0,0, 0,1,0, 0,0,1, 3,0,0]),
 ([2,0,0,0, 0,2,0,0, 0,0,2,0, 0,0,0,1],
  [2,0,0, 0,2,0, 0,0,2],
  [1,1,1, -1,2,0.5, 0,-2,3, 4,4,4],
  [1,1,1, -1,2,0.5, 0,-2,3, 4,4,4]),
 ([1,0.5,0,10, 0,1,0,20, 0,0,1,30, 0,0,0,1],
  [1,0.5,0, 0,1,0, 0,0,1],
  [0,0,0, 2,4,6, -2,-4,-6, 1,2,3],
  [0,0,3, 1,0,0, 0,1,0, 2,2,2]),
]
for m,nm,pos,norm in CASES:
    op=[];on=[];onn=[]
    for i in range(4):
        x,y,z=pos[i*3],pos[i*3+1],pos[i*3+2]
        op+= [m[0]*x+m[1]*y+m[2]*z+m[3], m[4]*x+m[5]*y+m[6]*z+m[7],
              m[8]*x+m[9]*y+m[10]*z+m[11]]
        nx,ny,nz=norm[i*3],norm[i*3+1],norm[i*3+2]
        rx=nm[0]*nx+nm[1]*ny+nm[2]*nz
        ry=nm[3]*nx+nm[4]*ny+nm[5]*nz
        rz=nm[6]*nx+nm[7]*ny+nm[8]*nz
        on+=[rx,ry,rz]
        ln=math.sqrt(rx*rx+ry*ry+rz*rz)
        onn+= [v/ln if ln>0 else 0.0 for v in (rx,ry,rz)]
    emit("        {")
    emit(f"            {{ {', '.join(f(x) for x in m)} }},")
    emit(f"            {{ {', '.join(f(x) for x in nm)} }},")
    emit(f"            {{ {', '.join(f(x) for x in pos)} }},")
    emit(f"            {{ {', '.join(f(x) for x in norm)} }},")
    emit(f"            {{ {', '.join(f(x) for x in op)} }},")
    emit(f"            {{ {', '.join(f(x) for x in on)} }},")
    emit(f"            {{ {', '.join(f(x) for x in onn)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round284Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round284Vectors.h")
