#!/usr/bin/env python3
"""第 219 轮 oracle：和≥K的最短子数组 / 绝对差≤limit的最长子数组 /
最多替换K次的最长重复字符子数组 / 最多翻转K个0的最长全1子数组。"""
import random
from collections import deque, Counter
random.seed(2192026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round219_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 和 ≥ K 的最短子数组（含负数）
emit("    // 和 >= K 的最短子数组")
emit("    struct SkKCase { int count; int values[12]; int target; int expected; };")
emit("    inline constexpr SkKCase SkKCases[] = {")
def shortest(v,k):
    n=len(v); pre=[0]*(n+1)
    for i,x in enumerate(v): pre[i+1]=pre[i]+x
    dq=deque(); best=n+1
    for i in range(n+1):
        while dq and pre[i]-pre[dq[0]]>=k:
            best=min(best,i-dq.popleft())
        while dq and pre[dq[-1]]>=pre[i]: dq.pop()
        dq.append(i)
    return best if best<=n else -1
for v,k in [([1],1),([1,2],4),([2,-1,2],3),([84,-37,32,40,95],167),([-28,81,-20,28,-29],89)]:
    p=v+[0]*(12-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {k}, {shortest(v,k)}")
    emit("        },")
emit("    };")
emit("")

# 2) 绝对差 ≤ limit 的最长子数组
emit("    // 绝对差 <= limit 的最长子数组")
emit("    struct AdCase { int count; int values[12]; int limit; int expected; };")
emit("    inline constexpr AdCase AdCases[] = {")
def longest_abs(v,limit):
    hi=deque(); lo=deque(); left=0; best=0
    for right,x in enumerate(v):
        while hi and v[hi[-1]]<=x: hi.pop()
        hi.append(right)
        while lo and v[lo[-1]]>=x: lo.pop()
        lo.append(right)
        while v[hi[0]]-v[lo[0]]>limit:
            left+=1
            if hi[0]<left: hi.popleft()
            if lo[0]<left: lo.popleft()
        best=max(best,right-left+1)
    return best
for v,lim in [([8,2,4,7],4),([10,1,2,4,7,2],5),([4,2,2,2,4,4,2,2],0),([1,5,6,7,8,10,6,5,6],4)]:
    p=v+[0]*(12-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {lim}, {longest_abs(v,lim)}")
    emit("        },")
emit("    };")
emit("")

# 3) 最多替换 K 次的最长重复字符子数组
emit("    // 最多替换 K 次的最长重复字符子数组")
emit("    struct LrKCase { const char* text; int k; int expected; };")
emit("    inline constexpr LrKCase LrKCases[] = {")
def longest_repeat(s,k):
    cnt=Counter(); left=0; best=0; maxf=0
    for right,ch in enumerate(s):
        cnt[ch]+=1; maxf=max(maxf,cnt[ch])
        if right-left+1-maxf>k:
            cnt[s[left]]-=1; left+=1
        best=max(best,right-left+1)
    return best
for s,k in [("ABAB",2),("AABABBA",1),("AAAA",0),("ABCDE",1)]:
    emit("        {")
    emit(f"            {cq(s)}, {k}, {longest_repeat(s,k)}")
    emit("        },")
emit("    };")
emit("")

# 4) 最多翻转 K 个 0 的最长全 1 子数组
emit("    // 最多翻转 K 个 0 的最长全 1 子数组")
emit("    struct FlipOnesCase { int count; int values[24]; int flips; int expected; };")
emit("    inline constexpr FlipOnesCase FlipOnesCases[] = {")
def max_ones(v,k):
    left=0; zeros=0; best=0
    for right,x in enumerate(v):
        if x==0: zeros+=1
        while zeros>k:
            if v[left]==0: zeros-=1
            left+=1
        best=max(best,right-left+1)
    return best
for v,k in [([1,1,1,0,0,0,1,1,1,1,0],2),([0,0,1,1,0,0,1,1,1,0,1,1,0,0,0,1,1,1,1],3),([1,0],0)]:
    p=v+[0]*(24-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {k}, {max_ones(v,k)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round219Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round219Vectors.h")
