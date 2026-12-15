#!/usr/bin/env python3
"""第 175 批 oracle：二项堆 / 基数排序 / TimSort / IntroSort / 平滑排序 / Treap。"""
import random
random.seed(1752026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round175_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---- 1) 二项堆 ----
emit("    // 二项堆")
emit("    struct BnHeapOp { int kind; int value; int expected; };")
emit("    struct BnHeapCase { int opCount; BnHeapOp ops[26]; };")
emit("    inline constexpr BnHeapCase BnHeapCases[] = {")
for _ in range(3):
    heap=[]; ops=[]
    for _ in range(22):
        r=random.random()
        if r<0.5:
            v=random.randint(0,100); heap.append(v); ops.append((0,v,0))
        elif r<0.75:
            ops.append((1,0,min(heap) if heap else -1))
        elif r<0.9:
            if heap:
                m=min(heap); heap.remove(m); ops.append((2,0,m))
            else: ops.append((2,0,-1))
        else:
            ops.append((3,0,len(heap)))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---- 2) 基数排序 LSD ----
emit("    // 基数排序")
emit("    struct RsLCase { int count; int values[20]; int sorted[20]; };")
emit("    inline constexpr RsLCase RsLCases[] = {")
for _ in range(3):
    vals=[random.randint(0,9999) for _ in range(14)]
    emit("        {")
    emit(f"            {len(vals)}, {{ {', '.join(str(v) for v in vals)} }}, {{ {', '.join(str(v) for v in sorted(vals))} }}")
    emit("        },")
emit("    };")
emit("")

# ---- 3) 各种排序（TimSort/IntroSort/SmoothSort 共用一组输入输出）----
emit("    // 通用排序向量")
emit("    struct SrtGenCase { int count; int values[20]; int sorted[20]; };")
emit("    inline constexpr SrtGenCase SrtGenCases[] = {")
inputs = [
    [5,3,8,1,9,2,7,4,6,0],
    [1,2,3,4,5,6,7,8,9,10],
    [10,9,8,7,6,5,4,3,2,1],
    [3,3,1,1,2,2,5,5,4,4],
    [42,-7,13,0,-25,88,1,-1,64,7],
]
for vals in inputs:
    emit("        {")
    emit(f"            {len(vals)}, {{ {', '.join(str(v) for v in vals)} }}, {{ {', '.join(str(v) for v in sorted(vals))} }}")
    emit("        },")
emit("    };")
emit("")

# ---- 4) Treap：插入/查找/优先序堆性质 ----
emit("    // Treap")
emit("    struct TrpNOp { int kind; int key; int expected; };")
emit("    struct TrpNCase { int opCount; TrpNOp ops[24]; };")
emit("    inline constexpr TrpNCase TrpNCases[] = {")
for _ in range(3):
    keys=set(); ops=[]
    for _ in range(20):
        r=random.random()
        k=random.randint(0,50)
        if r<0.55:
            keys.add(k); ops.append((0,k,0))
        elif r<0.85:
            ops.append((1,k,1 if k in keys else 0))
        else:
            ops.append((2,0,len(keys)))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round175Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round175Vectors.h")
