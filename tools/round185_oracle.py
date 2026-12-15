#!/usr/bin/env python3
"""第 185 批 oracle：RGB/HSL/Lab / 伽马 / Floyd-Steinberg / 调色板 / Bresenham / 中点圆。"""
import random, math
random.seed(1852026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round185_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) RGB -> HSL -> RGB 往返
emit("    // RGB <-> HSL")
emit("    struct HslVCase { int r,g,b; int hueTimes100; int satTimes100; int lightTimes100; };")
emit("    inline constexpr HslVCase HslVCases[] = {")
def rgb_to_hsl(r,g,b):
    rf,gf,bf=r/255.0,g/255.0,b/255.0
    mx=max(rf,gf,bf); mn=min(rf,gf,bf)
    l=(mx+mn)/2
    if mx==mn: h=s=0.0
    else:
        d=mx-mn
        s=d/(2-mx-mn) if l>0.5 else d/(mx+mn)
        if mx==rf: h=((gf-bf)/d+(6 if gf<bf else 0))/6
        elif mx==gf: h=((bf-rf)/d+2)/6
        else: h=((rf-gf)/d+4)/6
    return int(round(h*36000)), int(round(s*10000)), int(round(l*10000))
for rgb in [(255,0,0),(0,255,0),(0,0,255),(128,128,128),(255,255,255),(0,0,0),(30,144,255)]:
    h,s,l=rgb_to_hsl(*rgb)
    emit("        {")
    emit(f"            {rgb[0]}, {rgb[1]}, {rgb[2]}, {h}, {s}, {l}")
    emit("        },")
emit("    };")
emit("")

# 2) sRGB 伽马校正（线性化 -> 8 位）
emit("    // 伽马校正")
emit("    struct GamVCase { int srgb; int linearTimes10000; };")
emit("    inline constexpr GamVCase GamVCases[] = {")
def srgb_to_linear(v):
    c=v/255.0
    lin = c/12.92 if c<=0.04045 else ((c+0.055)/1.055)**2.4
    return int(round(lin*10000))
for v in [0, 64, 128, 192, 255]:
    emit("        {")
    emit(f"            {v}, {srgb_to_linear(v)}")
    emit("        },")
emit("    };")
emit("")

# 3) RGB -> 相对亮度 (WCAG)
emit("    // WCAG 相对亮度")
emit("    struct LumVCase { int r,g,b; int luminanceTimes10000; };")
emit("    inline constexpr LumVCase LumVCases[] = {")
def rel_lum(r,g,b):
    def lin(v):
        c=v/255.0
        return c/12.92 if c<=0.04045 else ((c+0.055)/1.055)**2.4
    L=0.2126*lin(r)+0.7152*lin(g)+0.0722*lin(b)
    return int(round(L*10000))
for rgb in [(255,255,255),(0,0,0),(255,0,0),(0,255,0),(0,0,255),(128,128,128)]:
    emit("        {")
    emit(f"            {rgb[0]}, {rgb[1]}, {rgb[2]}, {rel_lum(*rgb)}")
    emit("        },")
emit("    };")
emit("")

# 4) 对比度（WCAG）
emit("    // WCAG 对比度")
emit("    struct ConVCase { int r1,g1,b1; int r2,g2,b2; int ratioTimes100; };")
emit("    inline constexpr ConVCase ConVCases[] = {")
def contrast(a,b):
    la=rel_lum(*a)/10000.0; lb=rel_lum(*b)/10000.0
    hi=max(la,lb); lo=min(la,lb)
    return int(round((hi+0.05)/(lo+0.05)*100))
for a,b in [((0,0,0),(255,255,255)),((255,255,255),(255,255,255)),((0,0,0),(128,128,128)),((255,0,0),(0,0,255))]:
    emit("        {")
    emit(f"            {a[0]}, {a[1]}, {a[2]}, {b[0]}, {b[1]}, {b[2]}, {contrast(a,b)}")
    emit("        },")
emit("    };")
emit("")

# 5) Floyd-Steinberg 抖动（1D 灰度简化：错误向右/下传播，这里做 4 像素宽 2 行）
emit("    // Floyd-Steinberg 抖动（2 级量化）")
emit("    struct FsdVCase { int pixelCount; int input[8]; int expected[8]; };")
emit("    inline constexpr FsdVCase FsdVCases[] = {")
def fs_1d(vals, levels=2):
    # 简化 1D：误差全部传给下一个像素（右侧 7/16 归一化为 1）
    outv=[]
    err=0.0
    for v in vals:
        want=v+err
        q=round(want/255.0*(levels-1))/(levels-1)*255
        q=min(255,max(0,int(round(q))))
        err=want-q
        outv.append(q)
    return outv
for vals in [[0,0,0,0],[255,255,255,255],[128,128,128,128],[100,150,200,250]]:
    r=fs_1d(vals)
    padded=vals+[0]*(8-len(vals)); rp=r+[0]*(8-len(r))
    emit("        {")
    emit(f"            {len(vals)}, {{ {', '.join(str(v) for v in padded)} }}, {{ {', '.join(str(v) for v in rp)} }}")
    emit("        },")
emit("    };")
emit("")

# 6) 调色板量化（最近色，欧氏距离平方）
emit("    // 调色板量化")
emit("    struct PalVCase { int r,g,b; int paletteCount; int pal[15]; int nearest; };")
emit("    inline constexpr PalVCase PalVCases[] = {")
PAL=[0,0,0, 255,255,255, 255,0,0, 0,255,0, 0,0,255]
def nearest(r,g,b):
    best=0; bd=1<<30
    for i in range(len(PAL)//3):
        pr,pg,pb=PAL[i*3:i*3+3]
        d=(r-pr)**2+(g-pg)**2+(b-pb)**2
        if d<bd: bd=d; best=i
    return best
for rgb in [(10,10,10),(250,250,250),(200,20,20),(5,200,5),(20,20,240),(128,128,128)]:
    emit("        {")
    emit(f"            {rgb[0]}, {rgb[1]}, {rgb[2]}, 5, {{ {', '.join(str(v) for v in PAL)} }}, {nearest(*rgb)}")
    emit("        },")
emit("    };")
emit("")

# 7) Bresenham 直线
emit("    // Bresenham 直线")
emit("    struct BrsVCase { int x0,y0,x1,y1; int pointCount; int lastX; int lastY; };")
emit("    inline constexpr BrsVCase BrsVCases[] = {")
def bres(x0,y0,x1,y1):
    pts=[]; dx=abs(x1-x0); dy=-abs(y1-y0)
    sx=1 if x0<x1 else -1; sy=1 if y0<y1 else -1
    err=dx+dy; x,y=x0,y0
    while True:
        pts.append((x,y))
        if x==x1 and y==y1: break
        e2=2*err
        if e2>=dy: err+=dy; x+=sx
        if e2<=dx: err+=dx; y+=sy
    return pts
for line in [(0,0,5,0),(0,0,0,5),(0,0,5,5),(2,3,8,7),(5,5,5,5)]:
    pts=bres(*line)
    emit("        {")
    emit(f"            {line[0]}, {line[1]}, {line[2]}, {line[3]}, {len(pts)}, {pts[-1][0]}, {pts[-1][1]}")
    emit("        },")
emit("    };")
emit("")

# 8) 中点圆
emit("    // 中点圆")
emit("    struct CirVCase { int cx,cy,radius; int uniquePointCount; };")
emit("    inline constexpr CirVCase CirVCases[] = {")
def midpoint_circle(cx,cy,r):
    pts=set()
    x=r; y=0; err=1-r
    while x>=y:
        for dx,dy in [(x,y),(y,x),(-x,y),(-y,x),(x,-y),(y,-x),(-x,-y),(-y,-x)]:
            pts.add((cx+dx,cy+dy))
        y+=1
        if err<0: err+=2*y+1
        else:
            x-=1; err+=2*(y-x)+1
    return pts
for c in [(0,0,5),(3,3,4),(0,0,1)]:
    pts=midpoint_circle(*c)
    emit("        {")
    emit(f"            {c[0]}, {c[1]}, {c[2]}, {len(pts)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round185Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round185Vectors.h")
