#!/usr/bin/env python3
"""第 181 批 oracle：2x2 行列式 / 3x3 求逆 / LU / QR / 2x2 特征值 / 秩。"""
import random
from fractions import Fraction
random.seed(1812026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round181_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 2x2 行列式（整数）
emit("    // 2x2 行列式")
emit("    struct Det2NCase { int a,b,c,d; int expected; };")
emit("    inline constexpr Det2NCase Det2NCases[] = {")
for _ in range(4):
    a,b,c,d=[random.randint(-9,9) for _ in range(4)]
    emit("        {")
    emit(f"            {a}, {b}, {c}, {d}, {a*d-b*c}")
    emit("        },")
emit("    };")
emit("")

# 2) 3x3 求逆（整数矩阵，逆为分数；用有理数输出分子/分母缩放——简化为伴随矩阵 + 行列式）
emit("    // 3x3 伴随矩阵与行列式")
emit("    struct Inv3NCase { int m[9]; int det; int adj[9]; };")
emit("    inline constexpr Inv3NCase Inv3NCases[] = {")
def det3(m):
    return (m[0]*(m[4]*m[8]-m[5]*m[7]) - m[1]*(m[3]*m[8]-m[5]*m[6]) + m[2]*(m[3]*m[7]-m[4]*m[6]))
def adj3(m):
    return [ (m[4]*m[8]-m[5]*m[7]), -(m[1]*m[8]-m[2]*m[7]),  (m[1]*m[5]-m[2]*m[4]),
            -(m[3]*m[8]-m[5]*m[6]),  (m[0]*m[8]-m[2]*m[6]), -(m[0]*m[5]-m[2]*m[3]),
             (m[3]*m[7]-m[4]*m[6]), -(m[0]*m[7]-m[1]*m[6]),  (m[0]*m[4]-m[1]*m[3]) ]
for m in [[1,2,3,0,1,4,5,6,0],[2,0,1,1,3,2,1,1,1],[1,0,0,0,1,0,0,0,1]]:
    emit("        {")
    emit(f"            {{ {', '.join(str(x) for x in m)} }}, {det3(m)}, {{ {', '.join(str(x) for x in adj3(m))} }}")
    emit("        },")
emit("    };")
emit("")

# 3) 高斯消元求秩
emit("    // 高斯消元求秩")
emit("    struct RnkNCase { int rows; int cols; int m[9]; int rank; };")
emit("    inline constexpr RnkNCase RnkNCases[] = {")
def rank(mat, rows, cols):
    a=[[Fraction(mat[r*cols+c]) for c in range(cols)] for r in range(rows)]
    r=0
    for c in range(cols):
        piv=None
        for i in range(r,rows):
            if a[i][c]!=0: piv=i; break
        if piv is None: continue
        a[r],a[piv]=a[piv],a[r]
        pv=a[r][c]
        a[r]=[x/pv for x in a[r]]
        for i in range(rows):
            if i!=r and a[i][c]!=0:
                f=a[i][c]
                a[i]=[a[i][j]-f*a[r][j] for j in range(cols)]
        r+=1
        if r==rows: break
    return r
for mat,rows,cols in [([1,2,2,4],2,2),([1,2,3,4,5,6,7,8,9],3,3),([1,0,0,0,1,0,0,0,1],3,3),([1,2,0,0],2,2)]:
    padded = mat + [0] * (9 - len(mat))
    emit("        {")
    emit(f"            {rows}, {cols}, {{ {', '.join(str(x) for x in padded)} }}, {rank(mat,rows,cols)}")
    emit("        },")
emit("    };")
emit("")

# 4) 2x2 特征值（判别式与迹）
emit("    // 2x2 特征值（判据）")
emit("    struct Eig2NCase { int a,b,c,d; int trace; int determinant; int discriminant; };")
emit("    inline constexpr Eig2NCase Eig2NCases[] = {")
for _ in range(4):
    a,b,c,d=[random.randint(-5,5) for _ in range(4)]
    tr=a+d; det=a*d-b*c; disc=tr*tr-4*det
    emit("        {")
    emit(f"            {a}, {b}, {c}, {d}, {tr}, {det}, {disc}")
    emit("        },")
emit("    };")
emit("")

# 5) LU 分解（3x3，Doolittle，返回 L 下三角与 U 上三角，A=LU）
emit("    // LU 分解")
emit("    struct Lu3NCase { int m[9]; double l[9]; double u[9]; };")
emit("    inline constexpr Lu3NCase Lu3NCases[] = {")
def lu3(m):
    # Doolittle with float-free? 用 Fraction 后取整（本测试矩阵设计为整数分解）
    A=[[Fraction(m[r*3+c]) for c in range(3)] for r in range(3)]
    L=[[Fraction(0)]*3 for _ in range(3)]
    U=[[Fraction(0)]*3 for _ in range(3)]
    for i in range(3):
        L[i][i]=Fraction(1)
        for k in range(i,3):
            s=sum(L[i][j]*U[j][k] for j in range(i))
            U[i][k]=A[i][k]-s
        for k in range(i+1,3):
            s=sum(L[k][j]*U[j][i] for j in range(i))
            L[k][i]=(A[k][i]-s)/U[i][i]
    # 用 double 保留分数部分（oracle 原用 int() 截断，0.5 会变 0）
    lf=[float(x) for row in L for x in row]
    uf=[float(x) for row in U for x in row]
    return lf,uf
for m in [[2,1,1,4,3,3,8,7,9],[1,2,3,4,5,6,7,8,10],[2,0,0,1,3,0,4,5,6]]:
    l,u=lu3(m)
    emit("        {")
    emit(f"            {{ {', '.join(str(x) for x in m)} }}, {{ {', '.join(f'{x:.6f}' for x in l)} }}, {{ {', '.join(f'{x:.6f}' for x in u)} }}")
    emit("        },")
emit("    };")
emit("")

# 6) QR 分解（Gram-Schmidt，浮点对拍：Q 列正交单位、QR=A）
emit("    // QR 分解（Gram-Schmidt）")
emit("    struct Qr3NCase { double a[9]; double q[9]; double r[9]; };")
emit("    inline constexpr Qr3NCase Qr3NCases[] = {")
import math
def qr3(A):
    # A 按列主序给 3 个列向量
    cols=[[A[i][j] for i in range(3)] for j in range(3)]
    q=[]
    r=[[0.0]*3 for _ in range(3)]
    for j in range(3):
        v=cols[j][:]
        for i in range(j):
            r[i][j]=sum(q[i][k]*cols[j][k] for k in range(3))
            v=[v[k]-r[i][j]*q[i][k] for k in range(3)]
        norm=math.sqrt(sum(x*x for x in v))
        r[j][j]=norm
        q.append([x/norm for x in v])
    # q 转成行主序矩阵
    qmat=[[q[c][r_] for c in range(3)] for r_ in range(3)]
    return qmat, r
for A in [[[1,0,0],[0,1,0],[0,0,1]], [[2,1,0],[1,3,1],[0,1,2]], [[4,1,2],[1,5,3],[2,3,6]]]:
    qmat,r=qr3(A)
    aflat=[A[i][j] for i in range(3) for j in range(3)]
    qflat=[qmat[i][j] for i in range(3) for j in range(3)]
    rflat=[r[i][j] for i in range(3) for j in range(3)]
    emit("        {")
    emit(f"            {{ {', '.join(f'{x:.6f}' for x in aflat)} }}, {{ {', '.join(f'{x:.6f}' for x in qflat)} }}, {{ {', '.join(f'{x:.6f}' for x in rflat)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round181Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round181Vectors.h")
