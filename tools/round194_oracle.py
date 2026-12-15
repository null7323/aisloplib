#!/usr/bin/env python3
"""第 194 批 oracle：有效括号 / 最长回文 / 无重复最长子串 / 最小覆盖子串 /
柱状图最大矩形 / 二进制矩阵最大矩形 / 最长连续序列。"""
import random
random.seed(1942026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round194_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 有效括号
emit("    // 有效括号")
emit("    struct VpNCase { const char* text; int valid; };")
emit("    inline constexpr VpNCase VpNCases[] = {")
for s in ["()","()[]{}","(]","([)]","{[]}","","(((","())"]:
    stack=[]; ok=True
    pairs={')':'(',']':'[','}':'{'}
    for ch in s:
        if ch in '([{': stack.append(ch)
        elif ch in ')]}':
            if not stack or stack.pop()!=pairs[ch]: ok=False; break
    if stack: ok=False
    emit("        {")
    emit(f"            {cq(s)}, {1 if ok else 0}")
    emit("        },")
emit("    };")
emit("")

# 2) 最长回文子串长度
emit("    // 最长回文子串长度")
emit("    struct LpNCase { const char* text; int length; };")
emit("    inline constexpr LpNCase LpNCases[] = {")
def longest_pal(s):
    best=0
    for i in range(len(s)):
        for l,r in [(i,i),(i,i+1)]:
            while l>=0 and r<len(s) and s[l]==s[r]:
                best=max(best,r-l+1); l-=1; r+=1
    return best
for s in ["babad","cbbd","a","ac","forgeeksskeegfor","aaaa"]:
    emit("        {")
    emit(f"            {cq(s)}, {longest_pal(s)}")
    emit("        },")
emit("    };")
emit("")

# 3) 无重复字符最长子串
emit("    // 无重复最长子串")
emit("    struct LsNCase { const char* text; int length; };")
emit("    inline constexpr LsNCase LsNCases[] = {")
def longest_unique(s):
    last={}; left=0; best=0
    for i,ch in enumerate(s):
        if ch in last and last[ch]>=left: left=last[ch]+1
        last[ch]=i; best=max(best,i-left+1)
    return best
for s in ["abcabcbb","bbbbb","pwwkew","","dvdf","abba"]:
    emit("        {")
    emit(f"            {cq(s)}, {longest_unique(s)}")
    emit("        },")
emit("    };")
emit("")

# 4) 最小覆盖子串长度
emit("    // 最小覆盖子串")
emit("    struct MwNCase { const char* text; const char* pattern; int length; };")
emit("    inline constexpr MwNCase MwNCases[] = {")
from collections import Counter
def min_window(s,t):
    if not t: return 0
    need=Counter(t); missing=len(t); left=0; best=1<<30
    for right,ch in enumerate(s):
        if need[ch]>0: missing-=1
        need[ch]-=1
        if missing==0:
            while need[s[left]]<0:
                need[s[left]]+=1; left+=1
            best=min(best,right-left+1)
            need[s[left]]+=1; missing+=1; left+=1
    return best if best<(1<<30) else -1
for s,t in [("ADOBECODEBANC","ABC"),("a","a"),("a","aa"),("abc","b"),("","a")]:
    emit("        {")
    emit(f"            {cq(s)}, {cq(t)}, {min_window(s,t)}")
    emit("        },")
emit("    };")
emit("")

# 5) 柱状图最大矩形
emit("    // 柱状图最大矩形")
emit("    struct HrNCase { int count; int heights[10]; int expected; };")
emit("    inline constexpr HrNCase HrNCases[] = {")
def largest_rect(h):
    stack=[]; best=0
    for i in range(len(h)+1):
        cur=h[i] if i<len(h) else 0
        while stack and h[stack[-1]]>cur:
            height=h[stack.pop()]
            width=i if not stack else i-stack[-1]-1
            best=max(best,height*width)
        stack.append(i)
    return best
for h in [[2,1,5,6,2,3],[1],[0,0],[4,2,0,3,2,5]]:
    padded=h+[0]*(10-len(h))
    emit("        {")
    emit(f"            {len(h)}, {{ {', '.join(str(v) for v in padded)} }}, {largest_rect(h)}")
    emit("        },")
emit("    };")
emit("")

# 6) 二进制矩阵最大矩形
emit("    // 二进制矩阵最大矩形")
emit("    struct MrNCase { int rows; int cols; int matrix[20]; int expected; };")
emit("    inline constexpr MrNCase MrNCases[] = {")
def maximal_rect(flat,rows,cols):
    best=0; heights=[0]*cols
    for r in range(rows):
        for c in range(cols):
            heights[c]=heights[c]+1 if flat[r*cols+c] else 0
        best=max(best,largest_rect(heights))
    return best
MATRIX_CASES = [
    ([1,0,1,0,0, 1,1,1,1,1, 1,1,1,1,1, 1,0,1,1,1], 4, 5),
    ([1], 1, 1),
    ([0,0,0,0], 1, 4),
    ([1,1,1,0, 1,1,1,0, 1,1,1,0], 3, 4),
]
for mat,rows,cols in MATRIX_CASES:
    padded=mat+[0]*(20-len(mat))
    emit("        {")
    emit(f"            {rows}, {cols}, {{ {', '.join(str(v) for v in padded)} }}, {maximal_rect(mat,rows,cols)}")
    emit("        },")
emit("    };")
emit("")

# 7) 最长连续序列
emit("    // 最长连续序列")
emit("    struct LcNCase { int count; int values[12]; int expected; };")
emit("    inline constexpr LcNCase LcNCases[] = {")
def longest_consecutive(nums):
    s=set(nums); best=0
    for n in s:
        if n-1 not in s:
            cur=n
            while cur in s: cur+=1
            best=max(best,cur-n)
    return best
for nums in [[100,4,200,1,3,2],[0,3,7,2,5,8,4,6,0,1],[9,1,4,7,3,-1,0,5,8,-1,6],[1,1,1]]:
    padded=nums+[0]*(12-len(nums))
    emit("        {")
    emit(f"            {len(nums)}, {{ {', '.join(str(v) for v in padded)} }}, {longest_consecutive(nums)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round194Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round194Vectors.h")
