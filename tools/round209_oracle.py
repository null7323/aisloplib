#!/usr/bin/env python3
"""第 209 轮 oracle：KMP / Rabin-Karp / Z 函数 / Manacher / 通配符匹配。"""
import random
random.seed(2092026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round209_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) KMP 首次匹配位置
emit("    // KMP 匹配")
emit("    struct KmpVCase { const char* text; const char* pattern; int expected; };")
emit("    inline constexpr KmpVCase KmpVCases[] = {")
def kmp(s,p):
    if not p: return 0
    pi=[0]*len(p); j=0
    for i in range(1,len(p)):
        while j and p[i]!=p[j]: j=pi[j-1]
        if p[i]==p[j]: j+=1
        pi[i]=j
    j=0
    for i,ch in enumerate(s):
        while j and ch!=p[j]: j=pi[j-1]
        if ch==p[j]: j+=1
        if j==len(p): return i-len(p)+1
    return -1
for s,p in [("ababcabcabababd","ababd"),("aaaa","aaa"),("abc","d"),("hello","llo")]:
    emit("        {")
    emit(f"            {cq(s)}, {cq(p)}, {kmp(s,p)}")
    emit("        },")
emit("    };")
emit("")

# 2) Rabin-Karp 滚动哈希匹配（用精确校验）
emit("    // Rabin-Karp 匹配")
emit("    struct RkVCase { const char* text; const char* pattern; int expected; };")
emit("    inline constexpr RkVCase RkVCases[] = {")
for s,p in [("abcdef","cd"),("aaaa","aa"),("abc","abcd"),("mississippi","issi")]:
    emit("        {")
    emit(f"            {cq(s)}, {cq(p)}, {s.find(p)}")
    emit("        },")
emit("    };")
emit("")

# 3) Z 函数（Z[i] = s 与 s[i:] 最长公共前缀长度）
emit("    // Z 函数")
emit("    struct ZfVCase { const char* text; int z[10]; };")
emit("    inline constexpr ZfVCase ZfVCases[] = {")
def zfunc(s):
    n=len(s); z=[0]*n; l=r=0
    for i in range(1,n):
        if i<=r: z[i]=min(r-i+1,z[i-l])
        while i+z[i]<n and s[z[i]]==s[i+z[i]]: z[i]+=1
        if i+z[i]-1>r: l,r=i,i+z[i]-1
    return z
for s in ["aabcaab","aaaaa","abcabc"]:
    z=zfunc(s); p=z+[0]*(10-len(z))
    emit("        {")
    emit(f"            {cq(s)}, {{ {', '.join(str(v) for v in p)} }}")
    emit("        },")
emit("    };")
emit("")

# 4) Manacher 最长回文半径
emit("    // Manacher 最长回文长度")
emit("    struct ManchVCase { const char* text; int expected; };")
emit("    inline constexpr ManchVCase ManchVCases[] = {")
def longest_pal(s):
    best=0
    for i in range(len(s)):
        for l,r in [(i,i),(i,i+1)]:
            while l>=0 and r<len(s) and s[l]==s[r]:
                best=max(best,r-l+1); l-=1; r+=1
    return best
for s in ["babad","cbbd","aaaa","forgeeksskeegfor"]:
    emit("        {")
    emit(f"            {cq(s)}, {longest_pal(s)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round209Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round209Vectors.h")
