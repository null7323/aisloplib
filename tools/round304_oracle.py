#!/usr/bin/env python3
"""第 304 轮 oracle：Sobel 梯度、梯度幅值、非极大值抑制。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round304_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Ek304Case { int width; int height; float gray[25]; float gx[25]; float gy[25];")
emit("                       float magnitude[25]; float thinned[25]; };")
emit("    inline constexpr Ek304Case Ek304Cases[] = {")
import math
def f(v): return ('%.6ff' % v)

CASES=[
 (5,5,[0,0,0,0,0, 0,0,0,0,0, 0,0,255,0,0, 0,0,0,0,0, 0,0,0,0,0]),
 (5,5,[0,0,0,0,0, 0,0,1,2,0, 0,3,4,5,0, 0,6,7,8,0, 0,0,0,0,0]),
 (4,4,[1,2,3,4, 5,6,7,8, 9,10,11,12, 13,14,15,16]),
]
def clamp(v,lo,hi): return lo if v<lo else (hi if v>hi else v)
for w,h,g in CASES:
    GX=[0.0]*(w*h);GY=[0.0]*(w*h);MAG=[0.0]*(w*h)
    for y in range(h):
        for x in range(w):
            def at(dx,dy): return g[clamp(y+dy,0,h-1)*w+clamp(x+dx,0,w-1)]
            gx=(-1*at(-1,-1)+1*at(1,-1)-2*at(-1,0)+2*at(1,0)-1*at(-1,1)+1*at(1,1))
            gy=(-1*at(-1,-1)-2*at(0,-1)-1*at(1,-1)+1*at(-1,1)+2*at(0,1)+1*at(1,1))
            GX[y*w+x]=gx;GY[y*w+x]=gy;MAG[y*w+x]=math.hypot(gx,gy)
    thin=[0.0]*(w*h)
    for y in range(h):
        for x in range(w):
            gx=GX[y*w+x];gy=GY[y*w+x];m=MAG[y*w+x]
            ang=math.degrees(math.atan2(gy,gx))%180.0
            if ang<22.5 or ang>=157.5: a,b=(x-1,y),(x+1,y)
            elif ang<67.5: a,b=(x+1,y-1),(x-1,y+1)
            elif ang<112.5: a,b=(x,y-1),(x,y+1)
            else: a,b=(x-1,y-1),(x+1,y+1)
            def m_at(px,py):
                if px<0 or px>=w or py<0 or py>=h: return 0.0
                return MAG[py*w+px]
            if m>=m_at(*a) and m>=m_at(*b): thin[y*w+x]=m
    pad=lambda a: a+[0.0]*(25-len(a))
    emit("        {")
    emit(f"            {w}, {h},")
    emit(f"            {{ {', '.join(f(v) for v in pad([float(v) for v in g]))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(GX))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(GY))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(MAG))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(thin))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round304Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round304Vectors.h")
