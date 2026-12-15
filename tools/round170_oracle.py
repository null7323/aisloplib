#!/usr/bin/env python3
"""第 170 批 oracle：SutherlandHodgman / SatCollision / BezierCurve / 凸多边形点包含。"""
import random
random.seed(1702026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round170_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) Sutherland-Hodgman：多边形对矩形裁剪，输出顶点数
emit("    // Sutherland-Hodgman 矩形裁剪")
emit("    struct ShClipCase { int vertexCount; int xs[8]; int ys[8]; int clipX0; int clipY0; int clipX1; int clipY1; int expected; };")
emit("    inline constexpr ShClipCase ShClipCases[] = {")

def clip_poly(poly, x0, y0, x1, y1):
    def clip_edge(points, inside, intersect):
        res=[]
        n=len(points)
        for i in range(n):
            cur=points[i]; prev=points[i-1]
            if inside(cur):
                if not inside(prev): res.append(intersect(prev,cur))
                res.append(cur)
            elif inside(prev):
                res.append(intersect(prev,cur))
        return res
    def ix(p1,p2,xv):
        # 与竖线 x=xv 求交
        if p1[0]==p2[0]: return (xv,p1[1])
        t=(xv-p1[0])/(p2[0]-p1[0])
        return (xv, int(p1[1]+t*(p2[1]-p1[1])))
    def iy(p1,p2,yv):
        if p1[1]==p2[1]: return (p1[0],yv)
        t=(yv-p1[1])/(p2[1]-p1[1])
        return (int(p1[0]+t*(p2[0]-p1[0])), yv)
    pts=poly[:]
    pts=clip_edge(pts, lambda p:p[0]>=x0, lambda a,b: ix(a,b,x0))
    if not pts: return 0
    pts=clip_edge(pts, lambda p:p[0]<=x1, lambda a,b: ix(a,b,x1))
    if not pts: return 0
    pts=clip_edge(pts, lambda p:p[1]>=y0, lambda a,b: iy(a,b,y0))
    if not pts: return 0
    pts=clip_edge(pts, lambda p:p[1]<=y1, lambda a,b: iy(a,b,y1))
    return len(pts)

for _ in range(4):
    n=random.randint(3,5)
    poly=[(random.randint(-5,15), random.randint(-5,15)) for _ in range(n)]
    x0,y0,x1,y1=0,0,10,10
    cnt=clip_poly(poly,x0,y0,x1,y1)
    xs=[p[0] for p in poly]+[0]*(8-n); ys=[p[1] for p in poly]+[0]*(8-n)
    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(v) for v in xs)} }}, {{ {', '.join(str(v) for v in ys)} }}, {x0}, {y0}, {x1}, {y1}, {cnt}")
    emit("        },")
emit("    };")
emit("")

# 2) SAT：两个 AABB 分离轴检测（真值直接比较）
emit("    // SAT AABB 碰撞")
emit("    struct SatBoxCase { int ax, ay, aw, ah; int bx, by, bw, bh; int expected; };")
emit("    inline constexpr SatBoxCase SatBoxCases[] = {")
for _ in range(6):
    ax,ay=random.randint(-10,10),random.randint(-10,10)
    aw,ah=random.randint(1,8),random.randint(1,8)
    bx,by=random.randint(-10,10),random.randint(-10,10)
    bw,bh=random.randint(1,8),random.randint(1,8)
    hit=1 if (ax<bx+bw and bx<ax+aw and ay<by+bh and by<ay+ah) else 0
    emit("        {")
    emit(f"            {ax}, {ay}, {aw}, {ah}, {bx}, {by}, {bw}, {bh}, {hit}")
    emit("        },")
emit("    };")
emit("")

# 3) 二次 Bezier：t 等分点（定点 Q16 形式，返回 x,y）
emit("    // 二次 Bezier 求值")
emit("    struct BezCase { int x0,y0,x1,y1,x2,y2; int tNum; int tDen; int expectedX; int expectedY; };")
emit("    inline constexpr BezCase BezCases[] = {")
def bezier(p0,p1,p2,t):
    u=1-t
    # 与 C++ llround 一致：远离零的四舍五入（Python round 是银行家舍入）
    import math
    def rnd(v): return int(math.floor(v + 0.5)) if v >= 0 else int(math.ceil(v - 0.5))
    x=u*u*p0[0]+2*u*t*p1[0]+t*t*p2[0]
    y=u*u*p0[1]+2*u*t*p1[1]+t*t*p2[1]
    return rnd(x), rnd(y)
for _ in range(4):
    p0=(random.randint(0,10),random.randint(0,10))
    p1=(random.randint(0,10),random.randint(0,10))
    p2=(random.randint(0,10),random.randint(0,10))
    tn,td=1,2
    ex,ey=bezier(p0,p1,p2,0.5)
    emit("        {")
    emit(f"            {p0[0]}, {p0[1]}, {p1[0]}, {p1[1]}, {p2[0]}, {p2[1]}, {tn}, {td}, {ex}, {ey}")
    emit("        },")
emit("    };")
emit("")

# 4) 凸多边形点包含（射线法，真值缠绕数）
emit("    // 凸多边形点包含")
emit("    struct PtInCase { int vertexCount; int xs[6]; int ys[6]; int px; int py; int expected; };")
emit("    inline constexpr PtInCase PtInCases[] = {")
def point_in_convex(poly, p):
    n=len(poly)
    sign=0
    for i in range(n):
        a=poly[i]; b=poly[(i+1)%n]
        cross=(b[0]-a[0])*(p[1]-a[1])-(b[1]-a[1])*(p[0]-a[0])
        if cross!=0:
            s=1 if cross>0 else -1
            if sign==0: sign=s
            elif sign!=s: return 0
    return 1
for _ in range(5):
    # 生成凸多边形：正多边形取整
    import math
    cx,cy=random.randint(0,10),random.randint(0,10); r=6
    n=random.randint(3,5)
    poly=[(int(round(cx+r*math.cos(2*math.pi*i/n))), int(round(cy+r*math.sin(2*math.pi*i/n)))) for i in range(n)]
    px,py=random.randint(-3,13),random.randint(-3,13)
    inside=point_in_convex(poly,(px,py))
    xs=[p[0] for p in poly]+[0]*(6-n); ys=[p[1] for p in poly]+[0]*(6-n)
    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(v) for v in xs)} }}, {{ {', '.join(str(v) for v in ys)} }}, {px}, {py}, {inside}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round170Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round170Vectors.h")
