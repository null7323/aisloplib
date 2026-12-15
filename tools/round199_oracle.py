#!/usr/bin/env python3
"""第 199 轮 oracle：只出现一次的两个数 / 3 的幂 / 数字范围按位与 / 缺失数字。"""
import random
random.seed(1992026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round199_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 只出现一次的两个数
emit("    // 只出现一次的两个数")
emit("    struct SnNCase { int count; int nums[12]; int first; int second; };")
emit("    inline constexpr SnNCase SnNCases[] = {")
def single_nums(nums):
    from collections import Counter
    c=Counter(nums)
    return sorted([x for x,v in c.items() if v==1])
for nums in [[1,2,1,3,2,5],[6,1,3,3,6,5],[0,1],[2,2,3,3,4,5]]:
    r=single_nums(nums); a,b=r[0],r[1]
    padded=nums+[0]*(12-len(nums))
    emit("        {")
    emit(f"            {len(nums)}, {{ {', '.join(str(v) for v in padded)} }}, {a}, {b}")
    emit("        },")
emit("    };")
emit("")

# 2) 3 的幂
emit("    // 3 的幂")
emit("    struct P3NCase { int value; int expected; };")
emit("    inline constexpr P3NCase P3NCases[] = {")
def is_pow3(n):
    if n<=0: return 0
    while n%3==0: n//=3
    return 1 if n==1 else 0
for v in [1,3,9,27,0,45,-3,81]:
    emit("        {")
    emit(f"            {v}, {is_pow3(v)}")
    emit("        },")
emit("    };")
emit("")

# 3) 数字范围按位与
emit("    // 数字范围按位与")
emit("    struct BaNCase { int left; int right; int expected; };")
emit("    inline constexpr BaNCase BaNCases[] = {")
def range_and(l,r):
    res=r
    while l<r:
        r>>=1; l>>=1; res&=r<<1 if False else ((r<<1)|0)  # placeholder
    return res
def range_and2(l,r):
    res=r
    shift=0
    while l<r:
        l>>=1; r>>=1; shift+=1
    return l<<shift
for l,r in [(5,7),(0,0),(8,13),(10,11),(1,2147483647)]:
    emit("        {")
    emit(f"            {l}, {r}, {range_and2(l,r)}")
    emit("        },")
emit("    };")
emit("")

# 4) 缺失数字
emit("    // 缺失数字")
emit("    struct MnNCase { int count; int nums[12]; int expected; };")
emit("    inline constexpr MnNCase MnNCases[] = {")
def missing(nums):
    n=len(nums)
    expect=n*(n+1)//2
    return expect-sum(nums)
for nums in [[3,0,1],[9,6,4,2,3,5,7,0,1],[0,1],[0]]:
    padded=nums+[0]*(12-len(nums))
    emit("        {")
    emit(f"            {len(nums)}, {{ {', '.join(str(v) for v in padded)} }}, {missing(nums)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round199Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round199Vectors.h")
