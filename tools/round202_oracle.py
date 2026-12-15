#!/usr/bin/env python3
"""第 202 批 oracle：字母异位词分组 / 单词拆分 / 回文分割数 / 最长重复子串 / 分割回文串。"""
import random
from collections import defaultdict
random.seed(2022026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round202_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 字母异位词分组数
emit("    // 字母异位词分组数")
emit("    struct AnagramNCase { int count; const char* words[10]; int expected; };")
emit("    inline constexpr AnagramNCase AnagramNCases[] = {")
for words in [["eat","tea","tan","ate","nat","bat"],["a"],["ab","ba","abc"],["",""]]:
    groups=defaultdict(int)
    for w in words: groups[''.join(sorted(w))]+=1
    padded=words+[""]*(10-len(words))
    emit("        {")
    emit(f"            {len(words)}, {{ {', '.join(cq(w) for w in padded)} }}, {len(groups)}")
    emit("        },")
emit("    };")
emit("")

# 2) 单词拆分可行性
emit("    // 单词拆分")
emit("    struct WbrkCase { const char* text; int dictCount; const char* words[6]; int expected; };")
emit("    inline constexpr WbrkCase WbrkCases[] = {")
def word_break(s,words):
    d=set(words); dp=[False]*(len(s)+1); dp[0]=True
    for i in range(1,len(s)+1):
        for j in range(i):
            if dp[j] and s[j:i] in d: dp[i]=True; break
    return 1 if dp[len(s)] else 0
CASES=[("leetcode",["leet","code"]),("applepenapple",["apple","pen"]),("catsandog",["cats","dog","sand"]),("a",["a"])]
for s,words in CASES:
    padded=words+[""]*(6-len(words))
    emit("        {")
    emit(f"            {cq(s)}, {len(words)}, {{ {', '.join(cq(w) for w in padded)} }}, {word_break(s,words)}")
    emit("        },")
emit("    };")
emit("")

# 3) 回文分割数
emit("    // 回文分割方案数")
emit("    struct PalPartNCase { const char* text; int expected; };")
emit("    inline constexpr PalPartNCase PalPartNCases[] = {")
def pal_partitions(s):
    n=len(s); pal=[[False]*n for _ in range(n)]
    for length in range(1,n+1):
        for i in range(n-length+1):
            j=i+length-1
            pal[i][j]=(s[i]==s[j] and (length<=2 or pal[i+1][j-1]))
    dp=[0]*(n+1); dp[0]=1
    for i in range(1,n+1):
        for j in range(i):
            if pal[j][i-1]: dp[i]+=dp[j]
    return dp[n]
for s in ["aab","a","aa","abc"]:
    emit("        {")
    emit(f"            {cq(s)}, {pal_partitions(s)}")
    emit("        },")
emit("    };")
emit("")

# 4) 最长重复子串长度
emit("    // 最长重复子串长度")
emit("    struct RepSubNCase { const char* text; int expected; };")
emit("    inline constexpr RepSubNCase RepSubNCases[] = {")
def longest_repeat_substring(s):
    n=len(s); seen=set(); best=0
    for length in range(1,n):
        found=False
        for i in range(n-length+1):
            sub=s[i:i+length]
            if sub in seen: best=length; found=True; break
            seen.add(sub)
        if found: continue
        seen.clear()
    return best
for s in ["banana","aaaa","abcde","abab"]:
    emit("        {")
    emit(f"            {cq(s)}, {longest_repeat_substring(s)}")
    emit("        },")
emit("    };")
emit("")

# 5) 分割回文串最少切分次数
emit("    // 分割回文串最少切分")
emit("    struct PalCutNCase { const char* text; int expected; };")
emit("    inline constexpr PalCutNCase PalCutNCases[] = {")
def min_pal_cuts(s):
    n=len(s); pal=[[False]*n for _ in range(n)]
    for length in range(1,n+1):
        for i in range(n-length+1):
            j=i+length-1
            pal[i][j]=(s[i]==s[j] and (length<=2 or pal[i+1][j-1]))
    dp=[n]*(n+1); dp[0]=-1
    for i in range(1,n+1):
        for j in range(i):
            if pal[j][i-1]: dp[i]=min(dp[i],dp[j]+1)
    return dp[n]
for s in ["aab","a","ab","aba"]:
    emit("        {")
    emit(f"            {cq(s)}, {min_pal_cuts(s)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round202Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round202Vectors.h")
