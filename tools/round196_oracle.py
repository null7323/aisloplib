#!/usr/bin/env python3
"""第 196 轮 oracle：0/1 背包计数 / 目标和计数 / 最后一块石头重量 II / 戳气球。"""
import random
random.seed(1962026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round196_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 0/1 背包计数（Ones and Zeroes）
emit("    // 0/1 背包计数")
emit("    struct OzNCase { int strCount; const char* strs[6]; int maxZeros; int maxOnes; int expected; };")
emit("    inline constexpr OzNCase OzNCases[] = {")
def count_groups(strs, m, n):
    dp=[[0]*(n+1) for _ in range(m+1)]
    dp[0][0]=1
    for s in strs:
        z=s.count('0'); o=s.count('1')
        for i in range(m,z-1,-1):
            for j in range(n,o-1,-1):
                dp[i][j]+=dp[i-z][j-o]
    return dp[m][n]
for strs,m,n in [(["10","0001","111001","1","0"],5,3),(["0","1"],1,1),(["00","11"],2,2),(["1","1","1"],1,3)]:
    padded=strs+[""]*(6-len(strs))
    emit("        {")
    emit(f"            {len(strs)}, {{ {', '.join(chr(34)+s+chr(34) for s in padded)} }}, {m}, {n}, {count_groups(strs,m,n)}")
    emit("        },")
emit("    };")
emit("")

# 2) Target Sum：构造 +/- 的方案数
emit("    // 目标和方案数")
emit("    struct TsNCase { int count; int values[12]; int target; int expected; };")
emit("    inline constexpr TsNCase TsNCases[] = {")
def target_sum(nums,target):
    from collections import defaultdict
    dp=defaultdict(int); dp[0]=1
    for n in nums:
        nxt=defaultdict(int)
        for s,c in dp.items():
            nxt[s+n]+=c; nxt[s-n]+=c
        dp=nxt
    return dp[target]
for nums,target in [([1,1,1,1,1],3),([1],1),([1,2,3],0),([1,2,7,9],2)]:
    padded=nums+[0]*(12-len(nums))
    emit("        {")
    emit(f"            {len(nums)}, {{ {', '.join(str(v) for v in padded)} }}, {target}, {target_sum(nums,target)}")
    emit("        },")
emit("    };")
emit("")

# 3) 最后一块石头的重量 II（最小剩余重量）
emit("    // 最后一块石头重量 II")
emit("    struct LwNCase { int count; int stones[14]; int expected; };")
emit("    inline constexpr LwNCase LwNCases[] = {")
def last_stone(stones):
    total=sum(stones); target=total//2
    dp=[False]*(target+1); dp[0]=True
    for s in stones:
        for j in range(target,s-1,-1):
            dp[j]|=dp[j-s]
    best=0
    for j in range(target,-1,-1):
        if dp[j]: best=j; break
    return total-2*best
for stones in [[2,7,4,1,8,1],[1,2],[31,26,33,21,40],[1,1,1,1]]:
    padded=stones+[0]*(14-len(stones))
    emit("        {")
    emit(f"            {len(stones)}, {{ {', '.join(str(v) for v in padded)} }}, {last_stone(stones)}")
    emit("        },")
emit("    };")
emit("")

# 4) 戳气球（区间 DP 最大值）
emit("    // 戳气球最大得分")
emit("    struct BbNCase { int count; int values[10]; int expected; };")
emit("    inline constexpr BbNCase BbNCases[] = {")
def burst(nums):
    vals=[1]+nums+[1]; n=len(vals)
    dp=[[0]*n for _ in range(n)]
    for length in range(2,n):
        for left in range(0,n-length):
            right=left+length
            for k in range(left+1,right):
                dp[left][right]=max(dp[left][right],
                    dp[left][k]+dp[k][right]+vals[left]*vals[k]*vals[right])
    return dp[0][n-1]
for nums in [[3,1,5,8],[1,5],[2,3],[1,2,3,4,5]]:
    padded=nums+[0]*(10-len(nums))
    emit("        {")
    emit(f"            {len(nums)}, {{ {', '.join(str(v) for v in padded)} }}, {burst(nums)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round196Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round196Vectors.h")
