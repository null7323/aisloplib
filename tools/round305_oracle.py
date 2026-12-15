#!/usr/bin/env python3
"""第 305 轮 oracle：形态学（腐蚀/膨胀/开/闭，矩形结构元，可分离）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round305_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Mg305Case { int width; int height; int radius; float gray[16];")
emit("                       float eroded[16]; float dilated[16]; float opened[16]; float closed[16]; };")
emit("    inline constexpr Mg305Case Mg305Cases[] = {")
def f(v): return ('%.6ff' % v)
def clamp(v,lo,hi): return lo if v<lo else (hi if v>hi else v)

def erode(img,w,h,r):
    tmp=[0.0]*(w*h);out=[0.0]*(w*h)
    for y in range(h):
        for x in range(w):
            tmp[y*w+x]=min(img[y*w+clamp(x+dx,0,w-1)] for dx in range(-r,r+1))
    for y in range(h):
        for x in range(w):
            out[y*w+x]=min(tmp[clamp(y+dy,0,h-1)*w+x] for dy in range(-r,r+1))
    return out
def dilate(img,w,h,r):
    tmp=[0.0]*(w*h);out=[0.0]*(w*h)
    for y in range(h):
        for x in range(w):
            tmp[y*w+x]=max(img[y*w+clamp(x+dx,0,w-1)] for dx in range(-r,r+1))
    for y in range(h):
        for x in range(w):
            out[y*w+x]=max(tmp[clamp(y+dy,0,h-1)*w+x] for dy in range(-r,r+1))
    return out

CASES=[
 (4,4,1,[1,2,3,4, 5,6,7,8, 9,10,11,12, 13,14,15,16]),
 (4,4,1,[0,0,0,0, 0,9,9,0, 0,9,9,0, 0,0,0,0]),
 (3,3,1,[1,2,3, 4,5,6, 7,8,9]),
 (4,2,2,[1,2,3,4, 5,6,7,8]),
]
for w,h,r,img in CASES:
    e=erode(img,w,h,r);d=dilate(img,w,h,r)
    op=dilate(e,w,h,r);cl=erode(d,w,h,r)
    pad=lambda a:a+[0.0]*(16-len(a))
    emit("        {")
    emit(f"            {w}, {h}, {r},")
    emit(f"            {{ {', '.join(f(v) for v in pad([float(v) for v in img]))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(e))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(d))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(op))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(cl))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round305Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round305Vectors.h")
