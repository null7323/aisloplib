#!/usr/bin/env python3
"""第 174 批 oracle：黄金分割 / Brent / 割线法 / Nelder-Mead / 共轭梯度 /
Big-M 单纯形 / Gauss-Newton / Muller 求根。"""
import random, math
random.seed(1742026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round174_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 统一测试函数族：f(x)=(x-a)^2 + b，求最小值
QUADS=[(1.5,2.0),(3.0,-1.0),(-2.0,0.5),(0.0,0.0)]
def quad(x,a,b): return (x-a)**2+b

# ---- 1) 黄金分割搜索 ----
emit("    // 黄金分割搜索")
emit("    struct GldSCase { double lo; double hi; double optimum; double expectedMin; };")
emit("    inline constexpr GldSCase GldSCases[] = {")
for a,b in QUADS:
    lo,hi=a-5,a+5
    emit("        {")
    emit(f"            {lo}, {hi}, {a}, {b}")
    emit("        },")
emit("    };")
emit("")

# ---- 2) Brent 极小化 ----
emit("    // Brent 极小化")
emit("    struct BrntCase { double lo; double hi; double optimum; double expectedMin; };")
emit("    inline constexpr BrntCase BrntCases[] = {")
for a,b in QUADS:
    emit("        {")
    emit(f"            {a-5}, {a+5}, {a}, {b}")
    emit("        },")
emit("    };")
emit("")

# ---- 3) 割线法求根 ----
emit("    // 割线法求根")
emit("    struct SctCase { double root; double x0; double x1; };")
emit("    inline constexpr SctCase SctCases[] = {")
for r in [1.0, 2.5, -1.5, 3.0]:
    emit("        {")
    emit(f"            {r}, {r-0.5}, {r+0.7}")
    emit("        },")
emit("    };")
emit("")

# ---- 4) Muller 求根（二次近似） ----
emit("    // Muller 求根")
emit("    struct MlrCase { double root; double x0; double x1; double x2; };")
emit("    inline constexpr MlrCase MlrCases[] = {")
for r in [1.0, -2.0, 0.5, 4.0]:
    emit("        {")
    emit(f"            {r}, {r-1.0}, {r}, {r+1.0}")
    emit("        },")
emit("    };")
emit("")

# ---- 5) Nelder-Mead 二维最小化：f(x,y)=(x-a)^2+(y-b)^2 ----
emit("    // Nelder-Mead 二维")
emit("    struct NmSCase { double ax; double ay; double bx; double by; };")
emit("    inline constexpr NmSCase NmSCases[] = {")
for (a,_),(b,_2) in [((1.0,0),(2.0,0)),((-1.0,0),(3.0,0)),((0.5,0),(-0.5,0))]:
    emit("        {")
    emit(f"            {a}, {b}, {a}, {b}")   # ax,ay,bx,by 期望最优点
    emit("        },")
emit("    };")
emit("")

# ---- 6) 共轭梯度（解对称正定线性方程 Ax=b，2x2/3x3） ----
emit("    // 共轭梯度求解")
emit("    struct CgSCase { int n; double a[9]; double b[3]; double expectedX[3]; };")
emit("    inline constexpr CgSCase CgSCases[] = {")
# A = [[2,1],[1,3]], x=[1,2] -> b=[4,7]
A=[2.0,1.0,1.0,3.0]; x=[1.0,2.0]
b=[A[0]*x[0]+A[1]*x[1], A[2]*x[0]+A[3]*x[1]]
emit("        {")
emit(f"            2, {{ {', '.join(str(v) for v in A)}, 0,0,0,0,0 }}, {{ {b[0]}, {b[1]}, 0 }}, {{ {x[0]}, {x[1]}, 0 }}")
emit("        },")
# A = [[4,0,0],[0,2,0],[0,0,5]], x=[1,-1,2]
A3=[4.0,0,0, 0,2,0, 0,0,5.0]; x3=[1.0,-1.0,2.0]
b3=[4.0,-2.0,10.0]
emit("        {")
emit(f"            3, {{ {', '.join(str(v) for v in A3)} }}, {{ {b3[0]}, {b3[1]}, {b3[2]} }}, {{ {x3[0]}, {x3[1]}, {x3[2]} }}")
emit("        },")
emit("    };")
emit("")

# ---- 7) Big-M 单纯形：max c^T x s.t. Ax<=b, x>=0（2 变量 2 约束） ----
emit("    // Big-M 单纯形")
emit("    struct SpxCase { int varCount; int conCount; double c[3]; double A[6]; double b[3]; double expected; };")
emit("    inline constexpr SpxCase SpxCases[] = {")
# max 3x+5y s.t. x<=4, 2y<=12, 3x+2y<=18 -> opt 36 at (2,6)
emit("        {")
emit("            2, 3, { 3, 5, 0 }, { 1,0, 0,2, 3,2 }, { 4, 12, 18 }, 36")
emit("        },")
# max 2x+3y s.t. x+y<=4, x+3y<=6 -> opt (3,1)=9
emit("        {")
emit("            2, 2, { 2, 3, 0 }, { 1,1, 1,3, 0,0 }, { 4, 6, 0 }, 9")
emit("        },")
emit("    };")
emit("")

# ---- 8) Gauss-Newton（线性最小二乘，等价正规方程） ----
emit("    // Gauss-Newton 线性拟合")
emit("    struct GnFCase { int pointCount; double xs[5]; double ys[5]; double expectedSlope; double expectedIntercept; };")
emit("    inline constexpr GnFCase GnFCases[] = {")
# 完美线性 y=2x+1
pts=[(0,1),(1,3),(2,5),(3,7)]
emit("        {")
emit(f"            4, {{ {', '.join(str(p[0]) for p in pts)}, 0 }}, {{ {', '.join(str(p[1]) for p in pts)}, 0 }}, 2, 1")
emit("        },")
pts2=[(0,2),(1,4),(2,6)]
emit("        {")
emit(f"            3, {{ {', '.join(str(p[0]) for p in pts2)}, 0,0 }}, {{ {', '.join(str(p[1]) for p in pts2)}, 0,0 }}, 2, 2")
emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round174Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round174Vectors.h")
