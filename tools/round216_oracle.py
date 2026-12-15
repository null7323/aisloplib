#!/usr/bin/env python3
"""第 216 轮 oracle：去重全排列 / 组合总和 / 不同子集 / N 皇后 / 括号生成 / 单词搜索。"""
import random
random.seed(2162026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round216_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 去重全排列个数
emit("    // 去重全排列个数")
emit("    struct PermuteCase { const char* text; int expected; };")
emit("    inline constexpr PermuteCase PermuteCases[] = {")
import math
from collections import Counter
for s in ["aab","abc","aaa","abcd"]:
    c=Counter(s); total=math.factorial(len(s))
    for v in c.values(): total//=math.factorial(v)
    emit("        {")
    emit(f"            {cq(s)}, {total}")
    emit("        },")
emit("    };")
emit("")

# 2) 组合总和（元素可重复使用，计数）
emit("    // 组合总和个数（可重复取）")
emit("    struct CombSumCase { int count; int values[8]; int target; int expected; };")
emit("    inline constexpr CombSumCase CombSumCases[] = {")
def comb_sum(v,t):
    v=sorted(v)
    def dfs(start,rem):
        if rem==0: return 1
        total=0
        for i in range(start,len(v)):
            if v[i]>rem: break
            total+=dfs(i,rem-v[i])
        return total
    return dfs(0,t)
for v,t in [([2,3,6,7],7),([2,3,5],8),([2],1),([1],2)]:
    p=v+[0]*(8-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {t}, {comb_sum(v,t)}")
    emit("        },")
emit("    };")
emit("")

# 3) 不同子集个数（含空集）
emit("    // 不同子集个数")
emit("    struct SubsetCase { int count; int values[10]; int expected; };")
emit("    inline constexpr SubsetCase SubsetCases[] = {")
for v in [[1,2,2],[1,2,3],[0],[1,1,1]]:
    v=sorted(v); res=set()
    def dfs(i,cur):
        if i==len(v): res.add(tuple(cur)); return
        dfs(i+1,cur)
        dfs(i+1,cur+[v[i]])
    dfs(0,[])
    p=v+[0]*(10-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {len(res)}")
    emit("        },")
emit("    };")
emit("")

# 4) N 皇后
emit("    // N 皇后方案数")
emit("    struct QueenCase { int n; int expected; };")
emit("    inline constexpr QueenCase QueenCases[] = {")
def nq(n):
    if n==0: return 0
    full=(1<<n)-1; cnt=0
    def dfs(cols,d1,d2):
        nonlocal cnt
        if cols==full: cnt+=1; return
        avail=full & ~(cols|d1|d2)
        while avail:
            bit=avail&-avail; avail-=bit
            dfs(cols|bit,(d1|bit)<<1,(d2|bit)>>1)
    dfs(0,0,0); return cnt
for n in [1,4,5,6,8]:
    emit("        {")
    emit(f"            {n}, {nq(n)}")
    emit("        },")
emit("    };")
emit("")

# 5) 括号生成
emit("    // 合法括号序列个数")
emit("    struct ParenGenCase { int pairs; int expected; };")
emit("    inline constexpr ParenGenCase ParenGenCases[] = {")
def cat(n):
    if n==0: return 1
    from math import comb
    return comb(2*n,n)//(n+1)
for n in [0,1,2,3,4]:
    emit("        {")
    emit(f"            {n}, {cat(n)}")
    emit("        },")
emit("    };")
emit("")

# 6) 单词搜索
emit("    // 网格单词搜索")
emit("    struct WordSearchCase { int rows; int cols; char cells[20]; const char* word; int expected; };")
emit("    inline constexpr WordSearchCase WordSearchCases[] = {")
def word_search(grid,rows,cols,word):
    def dfs(x,y,k):
        if k==len(word): return True
        if x<0 or y<0 or x>=rows or y>=cols: return False
        if grid[x][y]!=word[k]: return False
        ch=grid[x][y]; grid[x][y]='#'
        for dx,dy in [(1,0),(-1,0),(0,1),(0,-1)]:
            if dfs(x+dx,y+dy,k+1): grid[x][y]=ch; return True
        grid[x][y]=ch; return False
    for i in range(rows):
        for j in range(cols):
            if dfs(i,j,0): return 1
    return 0
for g,rows,cols,w in [([["A","B","C","E"],["S","F","C","S"],["A","D","E","E"]],3,4,"ABCCED"),
                      ([["A","B","C","E"],["S","F","C","S"],["A","D","E","E"]],3,4,"SEE"),
                      ([["A","B","C","E"],["S","F","C","S"],["A","D","E","E"]],3,4,"ABCB"),
                      ([["A"]],1,1,"A")]:
    grid=[row[:] for row in g]
    flat=[ch for row in g for ch in row]+['Z']*(20-rows*cols)
    emit("        {")
    emit(f"            {rows}, {cols}, {{ {', '.join(chr(39)+c+chr(39) for c in flat)} }}, {cq(w)}, {word_search(grid,rows,cols,w)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round216Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round216Vectors.h")
