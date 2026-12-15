#!/usr/bin/env python3
"""第 308 轮 oracle：Canny 双阈值 + 滞后连接（8 邻域）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round308_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Cn308Case { int width; int height; float low; float high;")
emit("                       float thinned[36]; unsigned char edges[36]; unsigned char final[36]; };")
emit("    inline constexpr Cn308Case Cn308Cases[] = {")
import math
def f(v): return ('%.6ff' % v)

def clampidx(v,lo,hi): return lo if v<lo else (hi if v>hi else v)

def canny(thinned,w,h,low,high):
    state=[0]*(w*h)
    for i,v in enumerate(thinned[:w*h]):
        state[i]=2 if v>=high else (1 if v>=low else 0)
    result=state[:]
    # 滞后：弱边与强边 8 邻域连通则保留，迭代直到稳定
    changed=True
    while changed:
        changed=False
        for y in range(h):
            for x in range(w):
                i=y*w+x
                if result[i]!=1: continue
                keep=False
                for dy in (-1,0,1):
                    for dx in (-1,0,1):
                        if dx==0 and dy==0: continue
                        px=clampidx(x+dx,0,w-1);py=clampidx(y+dy,0,h-1)
                        if result[py*w+px]==2: keep=True;break
                    if keep: break
                if keep: result[i]=2;changed=True
    return state,result

CASES=[
 (6,6,20.0,50.0,[0,0,0,0,0,0, 0,0,0,0,0,0, 0,0,30,40,0,0, 0,0,60,80,0,0,
                  0,0,25,55,0,0, 0,0,0,0,0,0]),
 (6,6,10.0,30.0,[5,10,15,20,25,30, 35,40,45,50,55,60, 0,0,0,0,0,0,
                  0,0,0,0,0,0, 100,0,0,0,0,0, 0,0,0,0,0,0]),
 (4,4,1.0,2.0,[0,0,0,0, 0,3,0,0, 0,0,1.5,0, 0,0,0,0]),
]
for w,h,low,high,thin in CASES:
    st,fin=canny(thin,w,h,low,high)
    pad=lambda a:a+[0]*(36-len(a))
    emit("        {")
    emit(f"            {w}, {h}, {f(low)}, {f(high)},")
    emit(f"            {{ {', '.join(f(v) for v in pad([float(v) for v in thin]))} }},")
    emit(f"            {{ {', '.join(str(v) for v in pad(st))} }},")
    emit(f"            {{ {', '.join(str(v) for v in pad(fin))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round308Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round308Vectors.h")
