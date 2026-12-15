#!/usr/bin/env python3
"""第 277 轮 oracle：AoS↔SoA 变换（Vec3/Vec4）与 4x4 矩阵转置。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round277_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Soa277Case { int count; float aos3[24]; float aos4[32];")
emit("                        float mat[16]; float soa3[24]; float soa4[32]; float trans[16]; };")
emit("    inline constexpr Soa277Case Soa277Cases[] = {")

def aos_to_soa(a,n,k):
    return [a[i*k+c] for c in range(k) for i in range(n)]
def transpose(m): return [m[c*4+r] for r in range(4) for c in range(4)]
def f(v): return ('%.6ff' % v)
def pad(a,n): return a+[0.0]*max(0,n-len(a))

CASES=[
 (3,[float(i+1) for i in range(9)],[float(i+1) for i in range(12)],
  [float(i) for i in range(16)]),
 (8,[float((i*7)%19)-9 for i in range(24)],[float((i*3)%23)-11 for i in range(32)],
  [float((i*5)%17) for i in range(16)]),
]
for n,a3,a4,mat in CASES:
    emit("        {")
    emit(f"            {n},")
    emit(f"            {{ {', '.join(f(x) for x in pad(a3,24))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(a4,32))} }},")
    emit(f"            {{ {', '.join(f(x) for x in mat)} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(aos_to_soa(a3,n,3),24))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(aos_to_soa(a4,n,4),32))} }},")
    emit(f"            {{ {', '.join(f(x) for x in transpose(mat))} }},")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round277Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round277Vectors.h")
