#!/usr/bin/env python3
"""第 205 轮 oracle：两数之和 / 和为K的子数组 / 最长均衡子串 / 最长连续序列带索引 / 四数相加计数。"""
import random
from collections import defaultdict
random.seed(2052026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round205_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 两数之和（返回下标对，用值编码避免顺序歧义：小下标*100+大下标）
emit("    // 两数之和")
emit("    struct TwNCase { int count; int values[10]; int target; int expected; };")
emit("    inline constexpr TwNCase TwNCases[] = {")
def two_sum(v,t):
    seen={}
    for i,x in enumerate(v):
        if t-x in seen: return seen[t-x]*100+i
        seen[x]=i
    return -1
for v,t in [([2,7,11,15],9),([3,2,4],6),([3,3],6),([1,2],10)]:
    p=v+[0]*(10-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {t}, {two_sum(v,t)}")
    emit("        },")
emit("    };")
emit("")

# 2) 和为 K 的子数组个数
emit("    // 和为 K 的子数组")
emit("    struct SkNCase { int count; int values[12]; int k; int expected; };")
emit("    inline constexpr SkNCase SkNCases[] = {")
def subarray_sum(v,k):
    cnt=defaultdict(int); cnt[0]=1; s=0; total=0
    for x in v:
        s+=x; total+=cnt[s-k]; cnt[s]+=1
    return total
for v,k in [([1,1,1],2),([1,2,3],3),([1,-1,0],0),([3,4,7,2,-3,1,4,2],7)]:
    p=v+[0]*(12-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {k}, {subarray_sum(v,k)}")
    emit("        },")
emit("    };")
emit("")

# 3) 最长均衡子串（0/1 数量相等，把 0 当 -1 求前缀和相等的最远距离）
emit("    // 最长均衡子串")
emit("    struct LbNCase { const char* text; int expected; };")
emit("    inline constexpr LbNCase LbNCases[] = {")
def longest_balanced(s):
    first={0:-1}; ssum=0; best=0
    for i,ch in enumerate(s):
        ssum += 1 if ch=='1' else -1
        if ssum in first: best=max(best,i-first[ssum])
        else: first[ssum]=i
    return best
for s in ["01000111","0011","1111","0","010101"]:
    emit("        {")
    emit(f"            {cq(s)}, {longest_balanced(s)}")
    emit("        },")
emit("    };")
emit("")

# 4) 四数相加计数（A+B+C+D=0 的组合数）
emit("    // 四数相加计数")
emit("    struct FsNCase { int n; int a[6]; int b[6]; int c[6]; int d[6]; int expected; };")
emit("    inline constexpr FsNCase FsNCases[] = {")
def four_sum_count(a,b,c,d):
    ab=defaultdict(int)
    for x in a:
        for y in b: ab[x+y]+=1
    total=0
    for x in c:
        for y in d: total+=ab.get(-(x+y),0)
    return total
for a,b,c,d in [([1,2],[-2,-1],[-1,2],[0,2]),([0],[0],[0],[0]),([1,2],[3,4],[-3,-4],[-1,-2])]:
    n=len(a)
    pa=a+[0]*(6-n); pb=b+[0]*(6-n); pc=c+[0]*(6-n); pd=d+[0]*(6-n)
    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(x) for x in pa)} }}, {{ {', '.join(str(x) for x in pb)} }}, {{ {', '.join(str(x) for x in pc)} }}, {{ {', '.join(str(x) for x in pd)} }}, {four_sum_count(a,b,c,d)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round205Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round205Vectors.h")
