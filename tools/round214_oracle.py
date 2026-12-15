#!/usr/bin/env python3
"""第 214 轮 oracle：计数排序 / 桶排序 / 二叉堆（push/pop/peek/replaceTop）。"""
import random, heapq
random.seed(2142026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round214_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 计数排序
emit("    // 计数排序")
emit("    struct CountSortCase { int count; int values[12]; int minimum; int maximum; int expected[12]; };")
emit("    inline constexpr CountSortCase CountSortCases[] = {")
for v in [[4,2,2,8,3,3,1],[0,0,0],[5],[9,1,9,1,9],[3,1,2]]:
    r=sorted(v)
    pv=v+[0]*(12-len(v)); pr=r+[0]*(12-len(r))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in pv)} }}, {min(v)}, {max(v)}, {{ {', '.join(str(x) for x in pr)} }}")
    emit("        },")
emit("    };")
emit("")

# 2) 桶排序
emit("    // 桶排序")
emit("    struct BucketSortCase { int count; int values[12]; int bucketCount; int expected[12]; };")
emit("    inline constexpr BucketSortCase BucketSortCases[] = {")
for v,bk in [([29,25,3,49,9,37,21,43],5),([5,4,3,2,1],3),([7],1),([0,100,50],4)]:
    r=sorted(v)
    pv=v+[0]*(12-len(v)); pr=r+[0]*(12-len(r))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in pv)} }}, {bk}, {{ {', '.join(str(x) for x in pr)} }}")
    emit("        },")
emit("    };")
emit("")

# 3) 二叉堆
emit("    // 二叉堆（0=小顶 1=大顶）")
emit("    struct HeapOp { int kind; int value; int expected; };")
emit("    struct HeapCase { int maxFirst; int opCount; HeapOp ops[18]; };")
emit("    inline constexpr HeapCase HeapCases[] = {")
for maxFirst in (0,1):
    for _ in range(2):
        heap=[]; ops=[]
        for _ in range(14):
            r=random.random()
            if r<0.5 or not heap:
                v=random.randint(-20,20); ops.append((0,v,0))
                heapq.heappush(heap, -v if maxFirst else v)
            elif r<0.8:
                top=heapq.heappop(heap); ops.append((1,0,-top if maxFirst else top))
            elif r<0.9:
                ops.append((2,0,-heap[0] if maxFirst else heap[0]))
            else:
                v=random.randint(-20,20)
                heapq.heapreplace(heap, -v if maxFirst else v)
                # 语义：替换后读堆顶（不是返回旧堆顶）
                ops.append((3,v,-heap[0] if maxFirst else heap[0]))
        emit("        {")
        emit(f"            {maxFirst}, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
        emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round214Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round214Vectors.h")
