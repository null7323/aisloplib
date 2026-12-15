#!/usr/bin/env python3
"""第 275 轮 oracle：图像滤波（可分离盒式模糊 + 3x3 卷积，SSE2 与标量同结果）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round275_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct If275Case { int width; int height; int radius;")
emit("                       float kernel[9]; float src[64]; float blur[64]; float conv[64]; };")
emit("    inline constexpr If275Case If275Cases[] = {")

def clamp(v,lo,hi): return lo if v<lo else (hi if v>hi else v)
def separable(src,w,h,r):
    tmp=[0.0]*(w*h); dst=[0.0]*(w*h)
    for y in range(h):
        for x in range(w):
            s=0.0;n=0
            for dx in range(-r,r+1):
                xx=clamp(x+dx,0,w-1); s+=src[y*w+xx]; n+=1
            tmp[y*w+x]=s/n
    for y in range(h):
        for x in range(w):
            s=0.0;n=0
            for dy in range(-r,r+1):
                yy=clamp(y+dy,0,h-1); s+=tmp[yy*w+x]; n+=1
            dst[y*w+x]=s/n
    return dst
def convolve(src,w,h,k):
    dst=[0.0]*(w*h)
    for y in range(h):
        for x in range(w):
            s=0.0
            for i in range(3):
                for j in range(3):
                    yy=clamp(y+i-1,0,h-1);xx=clamp(x+j-1,0,w-1)
                    s+=src[yy*w+xx]*k[i*3+j]
            dst[y*w+x]=s
    return dst
def f(v): return ('%.6ff' % v)

CASES=[
 (8,8,1,[0.0,0.0,0.0, 0.0,1.0,0.0, 0.0,0.0,0.0],
  [float((x*7+y*3)%17) for y in range(8) for x in range(8)]),
 (6,6,2,[-1.0,0.0,1.0, -2.0,0.0,2.0, -1.0,0.0,1.0],
  [float((x*x+y*5)%23)-11.0 for y in range(6) for x in range(6)]),
 (4,4,1,[1.0,2.0,1.0, 0.0,0.0,0.0, -1.0,-2.0,-1.0],
  [float((x+1)*(y+2)) for y in range(4) for x in range(4)]),
]
for w,h,r,k,src in CASES:
    blur=separable(src,w,h,r);conv=convolve(src,w,h,k)
    def pad(a): return a+[0.0]*(64-len(a))
    emit("        {")
    emit(f"            {w}, {h}, {r},")
    emit(f"            {{ {', '.join(f(x) for x in k)} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(src))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(blur))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(conv))} }},")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round275Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round275Vectors.h")
