#!/usr/bin/env python3
"""第 207 轮 oracle：整数反转 / Excel 列名 / 阶乘尾零 / 快乐数 / 整数平方根 / 质数计数。"""
import random
random.seed(2072026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round207_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 整数反转（溢出返回 0）
emit("    // 整数反转")
emit("    struct RiNCase { int value; int expected; };")
emit("    inline constexpr RiNCase RiNCases[] = {")
INT_MIN=-2**31; INT_MAX=2**31-1
def reverse_int(x):
    sign=-1 if x<0 else 1
    r=int(str(abs(x))[::-1])*sign
    return r if INT_MIN<=r<=INT_MAX else 0
for v in [123,-123,120,0,1534236469,-2147483648]:
    emit("        {")
    emit(f"            {v}, {reverse_int(v)}")
    emit("        },")
emit("    };")
emit("")

# 2) Excel 列名 <-> 数字
emit("    // Excel 列名")
emit("    struct ExNCase { int number; const char* name; };")
emit("    inline constexpr ExNCase ExNCases[] = {")
def col_name(n):
    s=""
    while n>0:
        n-=1; s=chr(ord('A')+n%26)+s; n//=26
    return s
def col_num(s):
    n=0
    for ch in s: n=n*26+(ord(ch)-ord('A')+1)
    return n
for n in [1,26,27,28,701,702]:
    emit("        {")
    emit(f"            {n}, {cq(col_name(n))}")
    emit("        },")
emit("    };")
emit("")

# 3) 阶乘尾零
emit("    // 阶乘尾零")
emit("    struct FzNCase { int n; int expected; };")
emit("    inline constexpr FzNCase FzNCases[] = {")
def trailing_zeroes(n):
    c=0
    while n>0:
        n//=5; c+=n
    return c
for n in [3,5,25,100,0]:
    emit("        {")
    emit(f"            {n}, {trailing_zeroes(n)}")
    emit("        },")
emit("    };")
emit("")

# 4) 快乐数
emit("    // 快乐数")
emit("    struct HpNCase { int n; int expected; };")
emit("    inline constexpr HpNCase HpNCases[] = {")
def is_happy(n):
    seen=set()
    while n!=1 and n not in seen:
        seen.add(n); s=0
        while n>0: d=n%10; s+=d*d; n//=10
        n=s
    return 1 if n==1 else 0
for n in [19,2,1,7,100]:
    emit("        {")
    emit(f"            {n}, {is_happy(n)}")
    emit("        },")
emit("    };")
emit("")

# 5) 整数平方根
emit("    // 整数平方根")
emit("    struct SqNCase { int n; int expected; };")
emit("    inline constexpr SqNCase SqNCases[] = {")
def isqrt(n):
    if n<2: return n
    lo,hi=1,n//2
    while lo<=hi:
        m=(lo+hi)//2
        if m*m<=n: lo=m+1
        else: hi=m-1
    return hi
for n in [4,8,0,1,2147395599]:
    emit("        {")
    emit(f"            {n}, {isqrt(n)}")
    emit("        },")
emit("    };")
emit("")

# 6) 质数计数（埃氏筛）
emit("    // 质数计数")
emit("    struct PcNCase { int n; int expected; };")
emit("    inline constexpr PcNCase PcNCases[] = {")
def count_primes(n):
    if n<3: return 0
    sieve=[True]*n; sieve[0]=sieve[1]=False
    for i in range(2,int(n**0.5)+1):
        if sieve[i]:
            for j in range(i*i,n,i): sieve[j]=False
    return sum(sieve)
for n in [10,0,1,2,100]:
    emit("        {")
    emit(f"            {n}, {count_primes(n)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round207Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round207Vectors.h")
