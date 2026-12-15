#!/usr/bin/env python3
"""第 210 轮 oracle：滑动窗口（最长无重复 / 最小覆盖 / 异位词索引 / K 个不同字符最长子串 / 水果篮）。"""
import random
from collections import Counter
random.seed(2102026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round210_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 最长无重复子串长度（已有实现，这里换向量）
emit("    // 最长无重复子串")
emit("    struct UqVCase { const char* text; int expected; };")
emit("    inline constexpr UqVCase UqVCases[] = {")
def longest_unique(s):
    last={}; left=0; best=0
    for i,ch in enumerate(s):
        if ch in last and last[ch]>=left: left=last[ch]+1
        last[ch]=i; best=max(best,i-left+1)
    return best
for s in ["abcabcbb","pwwkew","dvdf","abcdef","aa"]:
    emit("        {")
    emit(f"            {cq(s)}, {longest_unique(s)}")
    emit("        },")
emit("    };")
emit("")

# 2) 最小覆盖子串长度
emit("    // 最小覆盖子串")
emit("    struct WinCovVCase { const char* text; const char* pattern; int expected; };")
emit("    inline constexpr WinCovVCase WinCovVCases[] = {")
def min_window(s,t):
    if not t: return 0
    need=Counter(t); missing=len(t); left=0; best=1<<30
    for right,ch in enumerate(s):
        if need[ch]>0: missing-=1
        need[ch]-=1
        if missing==0:
            while need[s[left]]<0: need[s[left]]+=1; left+=1
            best=min(best,right-left+1)
            need[s[left]]+=1; missing+=1; left+=1
    return best if best<(1<<30) else -1
for s,t in [("ADOBECODEBANC","ABC"),("a","a"),("a","aa"),("abc","b")]:
    emit("        {")
    emit(f"            {cq(s)}, {cq(t)}, {min_window(s,t)}")
    emit("        },")
emit("    };")
emit("")

# 3) 字母异位词索引
emit("    // 字母异位词索引")
emit("    struct AnagVCase { const char* text; const char* pattern; int indices[6]; int count; };")
emit("    inline constexpr AnagVCase AnagVCases[] = {")
def anagram_indices(s,p):
    if len(p)>len(s): return []
    cnt=Counter(p); res=[]; win=Counter(s[:len(p)])
    def eq(a,b): return all(a[c]==b[c] for c in a) and all(b[c]==a[c] for c in b)
    if eq(win,cnt): res.append(0)
    for i in range(1,len(s)-len(p)+1):
        win[s[i-1]]-=1; win[s[i+len(p)-1]]+=1
        if win[s[i-1]]==0: del win[s[i-1]]
        if eq(win,cnt): res.append(i)
    return res
for s,p in [("cbaebabacd","abc"),("abab","ab"),("aaaa","aa")]:
    r=anagram_indices(s,p); pr=r+[0]*(6-len(r))
    emit("        {")
    emit(f"            {cq(s)}, {cq(p)}, {{ {', '.join(str(v) for v in pr)} }}, {len(r)}")
    emit("        },")
emit("    };")
emit("")

# 4) K 个不同字符最长子串
emit("    // K 个不同字符最长子串")
emit("    struct KdVCase { const char* text; int k; int expected; };")
emit("    inline constexpr KdVCase KdVCases[] = {")
def longest_k_distinct(s,k):
    from collections import defaultdict
    cnt=defaultdict(int); left=0; best=0
    for right,ch in enumerate(s):
        cnt[ch]+=1
        while len(cnt)>k:
            cnt[s[left]]-=1
            if cnt[s[left]]==0: del cnt[s[left]]
            left+=1
        best=max(best,right-left+1)
    return best
for s,k in [("eceba",2),("aa",1),("abc",3),("abaccca",2)]:
    emit("        {")
    emit(f"            {cq(s)}, {k}, {longest_k_distinct(s,k)}")
    emit("        },")
emit("    };")
emit("")

# 5) 水果篮（最多两种水果的最长连续子串）
emit("    // 水果篮")
emit("    struct FruitVCase { int count; int fruits[12]; int expected; };")
emit("    inline constexpr FruitVCase FruitVCases[] = {")
def fruit_baskets(v):
    cnt={}; left=0; best=0
    for right,x in enumerate(v):
        cnt[x]=cnt.get(x,0)+1
        while len(cnt)>2:
            cnt[v[left]]-=1
            if cnt[v[left]]==0: del cnt[v[left]]
            left+=1
        best=max(best,right-left+1)
    return best
for v in [[1,2,1,3,2,2],[0,0,0,0],[1,2,3,2,2],[3,3,1,2,1]]:
    p=v+[0]*(12-len(v))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in p)} }}, {fruit_baskets(v)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round210Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round210Vectors.h")
