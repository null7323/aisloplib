#!/usr/bin/env python3
"""第 218 轮 oracle：一维线段树（区间加 + 区间和/最值）、区间赋值 + 区间和。"""
import random
random.seed(2182026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round218_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 区间加 + 区间和/最小/最大
emit("    // 线段树：区间加 + 区间和/最小/最大")
emit("    struct SegOp { int kind; int a; int b; int value; long long expected; };")
emit("    struct SegCase { int size; int initial[10]; int opCount; SegOp ops[14]; };")
emit("    inline constexpr SegCase SegCases[] = {")
for _ in range(3):
    n=8; arr=[random.randint(-9,9) for _ in range(n)]; ops=[]
    for _ in range(12):
        r=random.random()
        a=random.randrange(n); b=random.randrange(a,n)
        if r<0.4:
            v=random.randint(-5,5)
            for i in range(a,b+1): arr[i]+=v
            ops.append((0,a,b,v,0))
        elif r<0.65: ops.append((1,a,b,0,sum(arr[a:b+1])))
        elif r<0.85: ops.append((2,a,b,0,min(arr[a:b+1])))
        else: ops.append((3,a,b,0,max(arr[a:b+1])))
    init=[random.randint(-9,9) for _ in range(n)]
    # 用 init 重新模拟一遍，保证 expected 与 init 一致
    arr=init[:]; ops=[]
    for _ in range(12):
        r=random.random()
        a=random.randrange(n); b=random.randrange(a,n)
        if r<0.4:
            v=random.randint(-5,5)
            for i in range(a,b+1): arr[i]+=v
            ops.append((0,a,b,v,0))
        elif r<0.65: ops.append((1,a,b,0,sum(arr[a:b+1])))
        elif r<0.85: ops.append((2,a,b,0,min(arr[a:b+1])))
        else: ops.append((3,a,b,0,max(arr[a:b+1])))
    pi=init+[0]*(10-len(init))
    emit("        {")
    emit(f"            {n}, {{ {', '.join(str(x) for x in pi)} }}, {len(ops)}, {{")
    for o in ops:
        emit(f"                {{ {o[0]}, {o[1]}, {o[2]}, {o[3]}, {o[4]} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")

# 2) 区间赋值 + 区间和
emit("    // 线段树：区间赋值 + 区间和")
emit("    struct SegAsgOp { int kind; int a; int b; int value; long long expected; };")
emit("    struct SegAsgCase { int size; int opCount; SegAsgOp ops[12]; };")
emit("    inline constexpr SegAsgCase SegAsgCases[] = {")
for _ in range(2):
    n=8; arr=[0]*n; ops=[]
    for _ in range(10):
        r=random.random()
        a=random.randrange(n); b=random.randrange(a,n)
        if r<0.55:
            v=random.randint(-9,9)
            for i in range(a,b+1): arr[i]=v
            ops.append((0,a,b,v,0))
        else:
            ops.append((1,a,b,0,sum(arr[a:b+1])))
    emit("        {")
    emit(f"            {n}, {len(ops)}, {{")
    for o in ops:
        emit(f"                {{ {o[0]}, {o[1]}, {o[2]}, {o[3]}, {o[4]} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round218Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round218Vectors.h")
