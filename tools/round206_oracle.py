#!/usr/bin/env python3
"""第 206 轮 oracle：旋转数组搜索 / 二分边界 / 快速选择第K大 / 螺旋矩阵 / 旋转矩阵。"""
import random
random.seed(2062026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round206_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 旋转有序数组搜索
emit("    // 旋转数组搜索")
emit("    struct RsNCase { int count; int values[10]; int target; int expected; };")
emit("    inline constexpr RsNCase RsNCases[] = {")
def search_rotated(v,t):
    lo,hi=0,len(v)-1
    while lo<=hi:
        mid=(lo+hi)//2
        if v[mid]==t: return mid
        if v[lo]<=v[mid]:
            if v[lo]<=t<v[mid]: hi=mid-1
            else: lo=mid+1
        else:
            if v[mid]<t<=v[hi]: lo=mid+1
            else: hi=mid-1
    return -1
for v,t in [([4,5,6,7,0,1,2],0),([4,5,6,7,0,1,2],3),([1],0),([1,3],3),([5,1,3],5)]:
    p=v+[0]*(10-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {t}, {search_rotated(v,t)}")
    emit("        },")
emit("    };")
emit("")

# 2) 二分边界（第一个 >= target 和最后一个 <= target）
emit("    // 二分边界")
emit("    struct BdBoundCase { int count; int values[10]; int target; int lower; int upper; };")
emit("    inline constexpr BdBoundCase BdBoundCases[] = {")
def bounds(v,t):
    lo,hi=0,len(v)
    while lo<hi:
        m=(lo+hi)//2
        if v[m]<t: lo=m+1
        else: hi=m
    lower=lo
    lo,hi=0,len(v)
    while lo<hi:
        m=(lo+hi)//2
        if v[m]<=t: lo=m+1
        else: hi=m
    return lower,lo-1
for v,t in [([1,2,2,2,3],2),([1,3],2),([5],5),([1,2,3],4)]:
    l,u=bounds(v,t)
    p=v+[0]*(10-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {t}, {l}, {u}")
    emit("        },")
emit("    };")
emit("")

# 3) 快速选择第 K 大
emit("    // 快速选择第 K 大")
emit("    struct QsNCase { int count; int values[12]; int k; int expected; };")
emit("    inline constexpr QsNCase QsNCases[] = {")
def quick_select(v,k):
    return sorted(v,reverse=True)[k-1]
for v,k in [([3,2,1,5,6,4],2),([3,2,3,1,2,4,5,5,6],4),([1],1),([2,1],2)]:
    p=v+[0]*(12-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {k}, {quick_select(v,k)}")
    emit("        },")
emit("    };")
emit("")

# 4) 螺旋矩阵（返回遍历序列）
emit("    // 螺旋矩阵")
emit("    struct SpMNCase { int rows; int cols; int cells[20]; int result[20]; };")
emit("    inline constexpr SpMNCase SpMNCases[] = {")
def spiral(m,rows,cols):
    res=[]; top,bottom,left,right=0,rows-1,0,cols-1
    while top<=bottom and left<=right:
        for c in range(left,right+1): res.append(m[top*cols+c])
        top+=1
        for r in range(top,bottom+1): res.append(m[r*cols+right])
        right-=1
        if top<=bottom:
            for c in range(right,left-1,-1): res.append(m[bottom*cols+c])
            bottom-=1
        if left<=right:
            for r in range(bottom,top-1,-1): res.append(m[r*cols+left])
            left+=1
    return res
for rows,cols in [(3,3),(2,2),(1,3),(4,3)]:
    m=[(i+1) for i in range(rows*cols)]
    r=spiral(m,rows,cols)
    pm=m+[0]*(20-len(m)); pr=r+[0]*(20-len(r))
    emit("        {")
    emit(f"            {rows}, {cols}, {{ {', '.join(str(x) for x in pm)} }}, {{ {', '.join(str(x) for x in pr)} }}")
    emit("        },")
emit("    };")
emit("")

# 5) 旋转矩阵 90 度顺时针
emit("    // 旋转矩阵 90 度")
emit("    struct RtMNCase { int n; int cells[9]; int expected[9]; };")
emit("    inline constexpr RtMNCase RtMNCases[] = {")
def rotate90(m,n):
    r=[0]*(n*n)
    for i in range(n):
        for j in range(n):
            r[j*n+(n-1-i)]=m[i*n+j]
    return r
for n in [2,3]:
    m=[(i+1) for i in range(n*n)]
    r=rotate90(m,n)
    pm=m+[0]*(9-len(m)); pr=r+[0]*(9-len(r))
    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(x) for x in pm)} }}, {{ {', '.join(str(x) for x in pr)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round206Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round206Vectors.h")
