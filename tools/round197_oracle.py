#!/usr/bin/env python3
"""第 197 轮 oracle：队列重建 / 无重叠区间 / 气球最少箭 / 船救人。"""
import random
random.seed(1972026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round197_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 队列重建按身高：按 h 降序、k 升序插入到 index k
emit("    // 队列重建")
emit("    struct QrNCase { int count; int people[10][2]; int expected[10][2]; };")
emit("    inline constexpr QrNCase QrNCases[] = {")
def reconstruct(people):
    res=[]
    for h,k in sorted(people,key=lambda p:(-p[0],p[1])):
        res.insert(k,[h,k])
    return res
PEOPLE=[
 [[7,0],[4,4],[7,1],[5,0],[6,1],[5,2]],
 [[6,0],[7,0],[7,1]],
 [[1,0]],
]
for people in PEOPLE:
    res=reconstruct(people)
    padded=people+[[0,0]]*(10-len(people))
    rp=res+[[0,0]]*(10-len(res))
    emit("        {")
    emit(f"            {len(people)}, {{ {', '.join('{ %d, %d }' % tuple(p) for p in padded)} }}, {{ {', '.join('{ %d, %d }' % tuple(p) for p in rp)} }}")
    emit("        },")
emit("    };")
emit("")

# 2) 无重叠区间最少移除数
emit("    // 无重叠区间")
emit("    struct NiNCase { int count; int intervals[10][2]; int expected; };")
emit("    inline constexpr NiNCase NiNCases[] = {")
def erase_overlap(intervals):
    if not intervals: return 0
    s=sorted(intervals,key=lambda x:x[1]); end=s[0][1]; cnt=0
    for a,b in s[1:]:
        if a<end: cnt+=1
        else: end=b
    return cnt
IVS=[
 [[1,2],[2,3],[3,4],[1,3]],
 [[1,2],[1,2],[1,2]],
 [[1,2],[2,3]],
]
for ivs in IVS:
    padded=ivs+[[0,0]]*(10-len(ivs))
    emit("        {")
    emit(f"            {len(ivs)}, {{ {', '.join('{ %d, %d }' % tuple(p) for p in padded)} }}, {erase_overlap(ivs)}")
    emit("        },")
emit("    };")
emit("")

# 3) 气球最少箭数
emit("    // 气球最少箭数")
emit("    struct ArNCase { int count; int points[10][2]; int expected; };")
emit("    inline constexpr ArNCase ArNCases[] = {")
def min_arrows(points):
    if not points: return 0
    s=sorted(points,key=lambda x:x[1]); end=s[0][1]; cnt=1
    for a,b in s[1:]:
        if a>end: cnt+=1; end=b
    return cnt
PTS=[
 [[10,16],[2,8],[1,6],[7,12]],
 [[1,2],[3,4],[5,6],[7,8]],
 [[1,2],[2,3],[3,4]],
]
for pts in PTS:
    padded=pts+[[0,0]]*(10-len(pts))
    emit("        {")
    emit(f"            {len(pts)}, {{ {', '.join('{ %d, %d }' % tuple(p) for p in padded)} }}, {min_arrows(pts)}")
    emit("        },")
emit("    };")
emit("")

# 4) 船救人（每船最多 2 人，重量限制）
emit("    // 船救人")
emit("    struct BoNCase { int count; int people[12]; int limit; int expected; };")
emit("    inline constexpr BoNCase BoNCases[] = {")
def boats(people,limit):
    s=sorted(people); i=0; j=len(s)-1; cnt=0
    while i<=j:
        if s[i]+s[j]<=limit: i+=1
        j-=1; cnt+=1
    return cnt
for people,limit in [([1,2,3,4],5),([3,2,2,1],3),([1],1),([2,3,4,5],6)]:
    padded=people+[0]*(12-len(people))
    emit("        {")
    emit(f"            {len(people)}, {{ {', '.join(str(v) for v in padded)} }}, {limit}, {boats(people,limit)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round197Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round197Vectors.h")
