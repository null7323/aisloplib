#!/usr/bin/env python3
"""第 285 轮 oracle：插值内核（lerp / smoothstep / 双线性 / Catmull-Rom）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round285_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Ip285Case { int width; int height; float image[16];")
emit("                       float ax[8]; float bx[8]; float t; float lerped[8];")
emit("                       float sampleX; float sampleY; float bilinear;")
emit("                       float p[4]; float cubicT; float cubic; float smoothX; float smooth; };")
emit("    inline constexpr Ip285Case Ip285Cases[] = {")

def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

CASES=[
 (4,4,[float(i) for i in range(16)],[0,1,2,3,4,5,6,7],[10,11,12,13,14,15,16,17],0.25,0.5,0.5,
  [0,1,4,9],0.5,0.25),
 (4,4,[float((i*3)%7) for i in range(16)],[1,1,1,1,2,2,2,2],[3,3,3,3,4,4,4,4],0.75,2.5,1.25,
  [1,2,3,4],0.25,0.6),
 (2,2,[1,2,3,4],[0,0,0,0,0,0,0,0],[5,5,5,5,5,5,5,5],0.0,0.0,0.0,
  [2,2,2,2],0.9,0.1),
]
def bilinear(img,w,h,x,y):
    x=max(0.0,min(x,w-1.0));y=max(0.0,min(y,h-1.0))
    x0=int(x);y0=int(y);x1=min(x0+1,w-1);y1=min(y0+1,h-1)
    fx=x-x0;fy=y-y0
    return (img[y0*w+x0]*(1-fx)*(1-fy)+img[y0*w+x1]*fx*(1-fy)
            +img[y1*w+x0]*(1-fx)*fy+img[y1*w+x1]*fx*fy)
def cubic(p0,p1,p2,p3,t):
    return 0.5*((2*p1)+(-p0+p2)*t+(2*p0-5*p1+4*p2-p3)*t*t+(-p0+3*p1-3*p2+p3)*t*t*t)
def smooth(e0,e1,x):
    if e1==e0: return 0.0 if x<e0 else 1.0
    t=max(0.0,min(1.0,(x-e0)/(e1-e0)))
    return t*t*(3-2*t)

for w,h,img,ax,bx,t,sx,sy,p,ct,smoothx in CASES:
    lerped=[a+(b-a)*t for a,b in zip(ax,bx)]
    emit("        {")
    emit(f"            {w}, {h},")
    emit(f"            {{ {', '.join(f(x) for x in pad(img,16))} }},")
    emit(f"            {{ {', '.join(f(x) for x in ax)} }},")
    emit(f"            {{ {', '.join(f(x) for x in bx)} }},")
    emit(f"            {f(t)}, {{ {', '.join(f(x) for x in lerped)} }},")
    emit(f"            {f(sx)}, {f(sy)}, {f(bilinear(img,w,h,sx,sy))},")
    emit(f"            {{ {', '.join(f(x) for x in p)} }}, {f(ct)}, {f(cubic(p[0],p[1],p[2],p[3],ct))},")
    emit(f"            {f(smoothx)}, {f(smooth(0.0,1.0,smoothx))}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round285Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round285Vectors.h")
