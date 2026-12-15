#!/usr/bin/env python3
"""第 201 批 oracle：最大正方形 / 最大加号 / 最长有效括号 / 计数二进制子串。"""
import random
random.seed(2012026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round201_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 最大正方形
emit("    // 最大正方形边长")
emit("    struct SquareNCase { int rows; int cols; int cells[20]; int expected; };")
emit("    inline constexpr SquareNCase SquareNCases[] = {")
def maximal_square(grid,rows,cols):
    dp=[0]*(cols+1); best=0
    for r in range(rows):
        prev=0
        for c in range(cols):
            tmp=dp[c+1]
            if grid[r][c]=='1':
                dp[c+1]=min(dp[c],dp[c+1],prev)+1
                best=max(best,dp[c+1])
            else: dp[c+1]=0
            prev=tmp
    return best
GRIDS=[
 (["10100","10111","11111","10010"],4,5),
 (["0"],1,1),
 (["1"],1,1),
 (["11","11"],2,2),
]
for grid,rows,cols in GRIDS:
    flat=[1 if ch=='1' else 0 for row in grid for ch in row]
    padded=flat+[0]*(20-len(flat))
    emit("        {")
    emit(f"            {rows}, {cols}, {{ {', '.join(str(v) for v in padded)} }}, {maximal_square(grid,rows,cols)}")
    emit("        },")
emit("    };")
emit("")

# 2) 最大加号（到四个方向最近 0 的距离最小值 - 1）
emit("    // 最大加号臂长")
emit("    struct PlusNCase { int rows; int cols; int cells[20]; int expected; };")
emit("    inline constexpr PlusNCase PlusNCases[] = {")
def plus_arms(grid,rows,cols):
    left=[[0]*cols for _ in range(rows)]; right=[[0]*cols for _ in range(rows)]
    up=[[0]*cols for _ in range(rows)]; down=[[0]*cols for _ in range(rows)]
    for r in range(rows):
        for c in range(cols):
            if grid[r][c]==1:
                left[r][c]=1 if c==0 else left[r][c-1]+1
                up[r][c]=1 if r==0 else up[r-1][c]+1
    for r in range(rows-1,-1,-1):
        for c in range(cols-1,-1,-1):
            if grid[r][c]==1:
                right[r][c]=1 if c==cols-1 else right[r][c+1]+1
                down[r][c]=1 if r==rows-1 else down[r+1][c]+1
    best=0
    for r in range(rows):
        for c in range(cols):
            if grid[r][c]==1:
                best=max(best,min(left[r][c],right[r][c],up[r][c],down[r][c])-1)
    return best
PG=[
 ([[1,0,1],[1,1,1],[1,0,1]],3,3),
 ([[1,1,1],[1,1,1],[1,1,1]],3,3),
 ([[1]],1,1),
]
for grid,rows,cols in PG:
    flat=[v for row in grid for v in row]; padded=flat+[0]*(20-len(flat))
    emit("        {")
    emit(f"            {rows}, {cols}, {{ {', '.join(str(v) for v in padded)} }}, {plus_arms(grid,rows,cols)}")
    emit("        },")
emit("    };")
emit("")

# 3) 最长有效括号长度
emit("    // 最长有效括号长度")
emit("    struct VpairNCase { const char* text; int expected; };")
emit("    inline constexpr VpairNCase VpairNCases[] = {")
def valid_parens(s):
    best=0; stack=[-1]
    for i,ch in enumerate(s):
        if ch=='(': stack.append(i)
        else:
            stack.pop()
            if not stack: stack.append(i)
            else: best=max(best,i-stack[-1])
    return best
for s in ["(()",")()())","()(())","(((())))",""]:
    emit("        {")
    emit(f"            {cq(s)}, {valid_parens(s)}")
    emit("        },")
emit("    };")
emit("")

# 4) 计数二进制子串
emit("    // 计数二进制子串")
emit("    struct BinSubNCase { const char* text; int expected; };")
emit("    inline constexpr BinSubNCase BinSubNCases[] = {")
def count_binary_substrings(s):
    groups=[]
    for ch in s:
        if groups and groups[-1][0]==ch: groups[-1]=(ch,groups[-1][1]+1)
        else: groups.append((ch,1))
    return sum(min(groups[i][1],groups[i+1][1]) for i in range(len(groups)-1))
for s in ["00110011","10101","000111","1"]:
    emit("        {")
    emit(f"            {cq(s)}, {count_binary_substrings(s)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round201Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round201Vectors.h")
