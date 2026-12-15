#!/usr/bin/env python3
"""第 241 轮 oracle：GPU 归约 / 扫描 / 直方图规划。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round241_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct RedCase { long long elements; int tpg; int ipt; long long threads;")
emit("                     long long groups; int stages; long long shared; int secondPass; };")
emit("    struct ScanCase { long long elements; int tpg; int ipt; long long padded;")
emit("                      long long groups; int levels; long long tempBytes; int lookback; };")
emit("    struct HistCase { int bins; int groups; int limit; long long shared; int fits; };")
emit("    inline constexpr RedCase RedCases[] = {")
def roundup(v,a): return (v+a-1)//a*a if a else v
def levels(n):
    if n<=1: return 0
    return (n-1).bit_length()
def reduction(n,tpg,ipt):
    if n<=0 or tpg<=0 or ipt<=0:
        return (0,0,0,roundup(tpg*4,16),0)
    threads=(n+ipt-1)//ipt
    groups=(threads+tpg-1)//tpg
    stages=1 if groups<=1 else 1+levels(groups)
    shared=roundup(tpg*4,16)
    return (threads,groups,stages,shared,1 if groups>1 else 0)
for n,tpg,ipt in [(1000000,256,4),(1024,256,4),(0,256,4),(100,32,8)]:
    t,g,s,sh,sp=reduction(n,tpg,ipt)
    emit(f"        {{ {n}LL, {tpg}, {ipt}, {t}LL, {g}LL, {s}, {sh}LL, {sp} }},")
emit("    };")
emit("")
emit("    inline constexpr ScanCase ScanCases[] = {")
def scan(n,tpg,ipt):
    cap=tpg*ipt
    if n<=0 or cap<=0: return (0,0,0,roundup(4,16),0)
    padded=roundup(n,cap)
    groups=padded//cap
    lv=levels(groups)
    temp=roundup(groups*4,16)
    return (padded,groups,lv,temp,1 if groups>1 else 0)
for n,tpg,ipt in [(1000,256,4),(100000,256,4),(0,256,4),(2048,128,4)]:
    p,g,l,t,lb=scan(n,tpg,ipt)
    emit(f"        {{ {n}LL, {tpg}, {ipt}, {p}LL, {g}LL, {l}, {t}LL, {lb} }},")
emit("    };")
emit("")
emit("    inline constexpr HistCase HistCases[] = {")
for bins,groups,limit in [(256,8,4096),(1024,1,4096),(2048,1,4096),(64,4,1024)]:
    shared=roundup(bins*4,16)
    emit(f"        {{ {bins}, {groups}, {limit}, {shared}LL, {1 if shared<=limit else 0} }},")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round241Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round241Vectors.h")
