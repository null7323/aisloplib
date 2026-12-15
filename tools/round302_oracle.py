#!/usr/bin/env python3
"""第 302 轮 oracle：自适应阈值（Otsu 全局 + 积分图局部均值）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round302_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct At302Case { int width; int height; int window; float offset;")
emit("                       unsigned char gray[16]; float image[16]; unsigned char binary[16];")
emit("                       unsigned char otsu; };")
emit("    inline constexpr At302Case At302Cases[] = {")
def f(v): return ('%.6ff' % v)

CASES=[
 (4,4,3,0.0,[0,0,255,255, 0,0,255,255, 50,50,200,200, 50,50,200,200]),
 (3,3,3,5.0,[10,20,30, 40,50,60, 70,80,90]),
 (4,2,3,-5.0,[0,100,200,255, 5,105,205,250]),
]
for w,h,win,off,gray in CASES:
    # Otsu
    hist=[0]*256
    for v in gray: hist[v]+=1
    total=len(gray);sumall=sum(i*hist[i] for i in range(256))
    best=-1.0;thr=0
    wB=0;sB=0
    for t in range(256):
        wB+=hist[t]
        if wB==0: continue
        wF=total-wB
        if wF==0: break
        sB+=t*hist[t]
        mB=sB/wB;mF=(sumall-sB)/wF
        between=wB*wF*(mB-mF)**2
        if between>best: best=between;thr=t
    img=[float(v) for v in gray]
    integral=[0.0]*((w+1)*(h+1))
    for y in range(h):
        for x in range(w):
            integral[(y+1)*(w+1)+(x+1)]=img[y*w+x]+integral[y*(w+1)+(x+1)]+integral[(y+1)*(w+1)+x]-integral[y*(w+1)+x]
    half=win//2
    binary=[]
    for y in range(h):
        for x in range(w):
            x0=max(0,x-half);y0=max(0,y-half);x1=min(w,x+half+1);y1=min(h,y+half+1)
            s=integral[y1*(w+1)+x1]-integral[y0*(w+1)+x1]-integral[y1*(w+1)+x0]+integral[y0*(w+1)+x0]
            mean=s/((x1-x0)*(y1-y0))
            binary.append(255 if img[y*w+x]>mean+off else 0)
    emit("        {")
    emit(f"            {w}, {h}, {win}, {f(off)},")
    emit(f"            {{ {', '.join(str(v) for v in (gray+[0]*(16-len(gray))))} }},")
    emit(f"            {{ {', '.join(f(v) for v in img+[0.0]*(16-len(img)))} }},")
    emit(f"            {{ {', '.join(str(v) for v in (binary+[0]*(16-len(binary))))} }},")
    emit(f"            {thr}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round302Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round302Vectors.h")
