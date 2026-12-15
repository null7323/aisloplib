#!/usr/bin/env python3
"""第 212 轮 oracle：最长递增子序列长度/个数 / 最长公共子序列 / 编辑距离 / 矩阵链最小代价 / 石子合并。"""
import random
random.seed(2122026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round212_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) LIS 长度
emit("    // 最长递增子序列长度")
emit("    struct LisVCase { int count; int values[12]; int expected; };")
emit("    inline constexpr LisVCase LisVCases[] = {")
def lis_length(v):
    tails=[]
    for x in v:
        lo,hi=0,len(tails)
        while lo<hi:
            m=(lo+hi)//2
            if tails[m]<x: lo=m+1
            else: hi=m
        if lo==len(tails): tails.append(x)
        else: tails[lo]=x
    return len(tails)
for v in [[10,9,2,5,3,7,101,18],[0,1,0,3,2,3],[7,7,7],[1,2,3,4],[5,4,3]]:
    p=v+[0]*(12-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {lis_length(v)}")
    emit("        },")
emit("    };")
emit("")

# 2) LIS 个数（严格递增）
emit("    // 最长递增子序列个数")
emit("    struct LisCntVCase { int count; int values[10]; int expected; };")
emit("    inline constexpr LisCntVCase LisCntVCases[] = {")
def lis_count(v):
    if not v: return 0
    n=len(v); lengths=[1]*n; counts=[1]*n
    for i in range(n):
        for j in range(i):
            if v[j]<v[i]:
                cand=lengths[j]+1
                if cand>lengths[i]: lengths[i]=cand; counts[i]=counts[j]
                elif cand==lengths[i]: counts[i]+=counts[j]
    m=max(lengths)
    return sum(c for l,c in zip(lengths,counts) if l==m)
for v in [[1,2,3],[1,1,1],[1,3,2,4],[3,1,2,4]]:
    p=v+[0]*(10-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {lis_count(v)}")
    emit("        },")
emit("    };")
emit("")

# 3) LCS 长度
emit("    // 最长公共子序列长度")
emit("    struct LcsVCase { const char* a; const char* b; int expected; };")
emit("    inline constexpr LcsVCase LcsVCases[] = {")
def lcs(a,b):
    dp=[[0]*(len(b)+1) for _ in range(len(a)+1)]
    for i in range(1,len(a)+1):
        for j in range(1,len(b)+1):
            dp[i][j]=dp[i-1][j-1]+1 if a[i-1]==b[j-1] else max(dp[i-1][j],dp[i][j-1])
    return dp[len(a)][len(b)]
for a,b in [("abcde","ace"),("abc","abc"),("abc","def"),("","")]:
    emit("        {")
    emit(f"            {chr(34)}{a}{chr(34)}, {chr(34)}{b}{chr(34)}, {lcs(a,b)}")
    emit("        },")
emit("    };")
emit("")

# 4) 编辑距离
emit("    // 编辑距离")
emit("    struct EdVCase { const char* a; const char* b; int expected; };")
emit("    inline constexpr EdVCase EdVCases[] = {")
def edit(a,b):
    m,n=len(a),len(b)
    dp=[[0]*(n+1) for _ in range(m+1)]
    for i in range(m+1): dp[i][0]=i
    for j in range(n+1): dp[0][j]=j
    for i in range(1,m+1):
        for j in range(1,n+1):
            dp[i][j]=min(dp[i-1][j]+1,dp[i][j-1]+1,dp[i-1][j-1]+(0 if a[i-1]==b[j-1] else 1))
    return dp[m][n]
for a,b in [("horse","ros"),("intention","execution"),("","abc")]:
    emit("        {")
    emit(f"            {chr(34)}{a}{chr(34)}, {chr(34)}{b}{chr(34)}, {edit(a,b)}")
    emit("        },")
emit("    };")
emit("")

# 5) 矩阵链最小乘法次数
emit("    // 矩阵链最小代价")
emit("    struct McVCase { int count; int dims[8]; int expected; };")
emit("    inline constexpr McVCase McVCases[] = {")
def matrix_chain(dims):
    n=len(dims)-1
    dp=[[0]*n for _ in range(n)]
    for length in range(2,n+1):
        for i in range(n-length+1):
            j=i+length-1
            dp[i][j]=min(dp[i][k]+dp[k+1][j]+dims[i]*dims[k+1]*dims[j+1] for k in range(i,j))
    return dp[0][n-1]
for dims in [[30,35,15,5,10,20,25],[10,20,30],[5,5,5]]:
    p=dims+[0]*(8-len(dims))
    emit("        {")
    emit(f"            {len(dims)-1}, {{ {', '.join(str(x) for x in p)} }}, {matrix_chain(dims)}")
    emit("        },")
emit("    };")
emit("")

# 6) 石子合并最小代价（相邻合并）
emit("    // 石子合并最小代价")
emit("    struct SmVCase { int count; int stones[10]; int expected; };")
emit("    inline constexpr SmVCase SmVCases[] = {")
def stone_merge(v):
    n=len(v)
    if n<2: return 0
    pre=[0]*(n+1)
    for i,x in enumerate(v): pre[i+1]=pre[i]+x
    dp=[[0]*n for _ in range(n)]
    for length in range(2,n+1):
        for i in range(n-length+1):
            j=i+length-1
            dp[i][j]=min(dp[i][k]+dp[k+1][j]+pre[j+1]-pre[i] for k in range(i,j))
    return dp[0][n-1]
for v in [[4,3,3,4],[1,2,3],[2,2,2,2]]:
    p=v+[0]*(10-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {stone_merge(v)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round212Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round212Vectors.h")
