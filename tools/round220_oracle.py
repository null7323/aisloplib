#!/usr/bin/env python3
"""第 220 轮 oracle：字符串转整数 / 外观数列 / 字符串相乘 / 最短回文 / 游程压缩。"""
import random
random.seed(2202026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round220_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 字符串转整数（atoi 语义，越界钳制）
emit("    // 字符串转整数")
emit("    struct AtoiCase { const char* text; int ok; int expected; };")
emit("    inline constexpr AtoiCase AtoiCases[] = {")
INT_MIN=-2**31; INT_MAX=2**31-1
def atoi(s):
    i=0; n=len(s)
    while i<n and s[i]==' ': i+=1
    sign=1
    if i<n and s[i] in '+-':
        if s[i]=='-': sign=-1
        i+=1
    if i>=n or not s[i].isdigit(): return (0,0)
    v=0
    while i<n and s[i].isdigit():
        v=v*10+int(s[i]); i+=1
        if sign*v>INT_MAX: return (INT_MAX,1)
        if sign*v<INT_MIN: return (INT_MIN,1)
    return (sign*v,1)
for s in ["42","   -42","4193 with words","words and 987","-91283472332","2147483648","","   ","+1","-0"]:
    v,ok=atoi(s)
    emit("        {")
    emit(f"            {cq(s)}, {ok}, {v}")
    emit("        },")
emit("    };")
emit("")

# 2) 外观数列第 n 项（返回长度与校验和）
emit("    // 外观数列")
emit("    struct SayCase { int n; int length; int checksum; };")
emit("    inline constexpr SayCase SayCases[] = {")
def count_and_say(n):
    s="1"
    for _ in range(n-1):
        res=[]; i=0
        while i<len(s):
            j=i
            while j<len(s) and s[j]==s[i]: j+=1
            res.append(str(j-i)+s[i]); i=j
        s="".join(res)
    return s
for n in [1,2,3,4,5,6]:
    s=count_and_say(n)
    emit("        {")
    emit(f"            {n}, {len(s)}, {sum(ord(c) for c in s)}")
    emit("        },")
emit("    };")
emit("")

# 3) 字符串相乘
emit("    // 字符串相乘")
emit("    struct MulCase { const char* a; const char* b; const char* product; };")
emit("    inline constexpr MulCase MulCases[] = {")
def mul(a,b):
    if a=="0" or b=="0": return "0"
    res=[0]*(len(a)+len(b))
    for i in range(len(a)-1,-1,-1):
        for j in range(len(b)-1,-1,-1):
            p=int(a[i])*int(b[j])+res[i+j+1]
            res[i+j+1]=p%10; res[i+j]+=p//10
    s="".join(map(str,res)).lstrip("0")
    return s or "0"
for a,b in [("2","3"),("123","456"),("0","999"),("999","999"),("123456789","987654321")]:
    emit("        {")
    emit(f"            {cq(a)}, {cq(b)}, {cq(mul(a,b))}")
    emit("        },")
emit("    };")
emit("")

# 4) 最短回文（前面补字符）
emit("    // 最短回文长度")
emit("    struct ShpCase { const char* text; int expected; };")
emit("    inline constexpr ShpCase ShpCases[] = {")
def shortest_pal(s):
    if not s: return 0
    t=s+"\x01"+s[::-1]
    pi=[0]*len(t)
    for i in range(1,len(t)):
        j=pi[i-1]
        while j>0 and t[i]!=t[j]: j=pi[j-1]
        if t[i]==t[j]: j+=1
        pi[i]=j
    return len(s)+(len(s)-pi[-1])
for s in ["aacecaaa","abcd","","a","abacaba"]:
    emit("        {")
    emit(f"            {cq(s)}, {shortest_pal(s)}")
    emit("        },")
emit("    };")
emit("")

# 5) 游程压缩长度（压缩不变短则保留原长）
emit("    // 游程压缩长度")
emit("    struct CmpCase { const char* text; int expected; };")
emit("    inline constexpr CmpCase CmpCases[] = {")
def compress(chars):
    n=len(chars)
    if n==0: return 0
    res=[]; i=0
    while i<n:
        j=i
        while j<n and chars[j]==chars[i]: j+=1
        res.append(chars[i]); cnt=j-i
        if cnt>1:
            for d in str(cnt): res.append(d)
        i=j
    return min(len(res),n)
for s in ["aabbccc","a","abbbbbbbbbb","abc"]:
    emit("        {")
    emit(f"            {cq(s)}, {compress(s)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round220Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round220Vectors.h")
