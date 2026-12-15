#!/usr/bin/env python3
"""第 203 轮 oracle：三数之和 / 盛水容器 / 颜色分类 / 移动零 / 合并有序数组 / 旋转数组。"""
import random
random.seed(2032026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round203_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 三数之和（返回三元组个数）
emit("    // 三数之和")
emit("    struct Ts3NCase { int count; int values[12]; int expected; };")
emit("    inline constexpr Ts3NCase Ts3NCases[] = {")
def three_sum(nums):
    s=sorted(nums); n=len(s); res=set()
    for i in range(n-2):
        if i>0 and s[i]==s[i-1]: continue
        lo,hi=i+1,n-1
        while lo<hi:
            t=s[i]+s[lo]+s[hi]
            if t==0: res.add((s[i],s[lo],s[hi])); lo+=1; hi-=1
            elif t<0: lo+=1
            else: hi-=1
    return len(res)
for nums in [[-1,0,1,2,-1,-4],[0,0,0],[0,1,1],[0,0,0,0],[-2,0,1,1,2]]:
    padded=nums+[0]*(12-len(nums))
    emit("        {")
    emit(f"            {len(nums)}, {{ {', '.join(str(v) for v in padded)} }}, {three_sum(nums)}")
    emit("        },")
emit("    };")
emit("")

# 2) 盛水容器最大面积
emit("    // 盛水容器")
emit("    struct CwNCase { int count; int heights[12]; int expected; };")
emit("    inline constexpr CwNCase CwNCases[] = {")
def max_area(h):
    i,j=0,len(h)-1; best=0
    while i<j:
        best=max(best,min(h[i],h[j])*(j-i))
        if h[i]<h[j]: i+=1
        else: j-=1
    return best
for h in [[1,8,6,2,5,4,8,3,7],[1,1],[4,3,2,1,4],[1,2,1]]:
    padded=h+[0]*(12-len(h))
    emit("        {")
    emit(f"            {len(h)}, {{ {', '.join(str(v) for v in padded)} }}, {max_area(h)}")
    emit("        },")
emit("    };")
emit("")

# 3) 颜色分类（0/1/2 荷兰国旗，返回数组）
emit("    // 颜色分类")
emit("    struct ScNCase { int count; int values[12]; int expected[12]; };")
emit("    inline constexpr ScNCase ScNCases[] = {")
def sort_colors(v):
    lo=0; mid=0; hi=len(v)-1; a=v[:]
    while mid<=hi:
        if a[mid]==0: a[lo],a[mid]=a[mid],a[lo]; lo+=1; mid+=1
        elif a[mid]==1: mid+=1
        else: a[mid],a[hi]=a[hi],a[mid]; hi-=1
    return a
for v in [[2,0,2,1,1,0],[2,0,1],[0],[1,2,0,1,2,0]]:
    r=sort_colors(v)
    pv=v+[0]*(12-len(v)); pr=r+[0]*(12-len(r))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in pv)} }}, {{ {', '.join(str(x) for x in pr)} }}")
    emit("        },")
emit("    };")
emit("")

# 4) 移动零（返回数组 + 非零个数）
emit("    // 移动零")
emit("    struct MzNCase { int count; int values[12]; int expected[12]; };")
emit("    inline constexpr MzNCase MzNCases[] = {")
def move_zeroes(v):
    w=0; a=v[:]
    for x in a:
        if x!=0: a[w]=x; w+=1
    for k in range(w,len(a)): a[k]=0
    return a
for v in [[0,1,0,3,12],[0],[1,0],[0,0,1]]:
    r=move_zeroes(v)
    pv=v+[0]*(12-len(v)); pr=r+[0]*(12-len(r))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in pv)} }}, {{ {', '.join(str(x) for x in pr)} }}")
    emit("        },")
emit("    };")
emit("")

# 5) 合并两个有序数组（原地，nums1 末尾有 0 填充）
emit("    // 合并有序数组")
emit("    struct MgNCase { int m; int n; int a[12]; int b[6]; int expected[12]; };")
emit("    inline constexpr MgNCase MgNCases[] = {")
def merge_sorted(a,m,b,n):
    x=m-1; y=n-1; w=m+n-1
    while y>=0:
        if x>=0 and a[x]>b[y]: a[w]=a[x]; x-=1
        else: a[w]=b[y]; y-=1
        w-=1
    return a[:m+n]
for a,m,b,n in [([1,2,3,0,0,0],3,[2,5,6],3),([1],1,[],0),([0],0,[1],1),([4,5,6,0,0,0],3,[1,2,3],3)]:
    src=a[:]; r=merge_sorted(src,m,b,n)
    pa=a+[0]*(12-len(a)); pb=b+[0]*(6-len(b)); pr=r+[0]*(12-len(r))
    emit("        {")
    emit(f"            {m}, {n}, {{ {', '.join(str(x) for x in pa)} }}, {{ {', '.join(str(x) for x in pb)} }}, {{ {', '.join(str(x) for x in pr)} }}")
    emit("        },")
emit("    };")
emit("")

# 6) 旋转数组（右移 k 位）
emit("    // 旋转数组")
emit("    struct RaNCase { int count; int values[10]; int k; int expected[10]; };")
emit("    inline constexpr RaNCase RaNCases[] = {")
def rotate(v,k):
    n=len(v)
    if n==0: return v
    k%=n
    return v[-k:]+v[:-k] if k else v[:]
for v,k in [([1,2,3,4,5,6,7],3),([-1,-100,3,99],2),([1],0),([1,2],3)]:
    r=rotate(v,k)
    pv=v+[0]*(10-len(v)); pr=r+[0]*(10-len(r))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in pv)} }}, {k}, {{ {', '.join(str(x) for x in pr)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round203Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round203Vectors.h")
