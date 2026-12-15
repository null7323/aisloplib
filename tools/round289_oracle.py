#!/usr/bin/env python3
"""第 289 轮 oracle：频谱分析（功率谱、主峰、频带能量、谱质心、滚降）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round289_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Sp289Case { int bins; float re[16]; float im[16]; float power[16];")
emit("                       int low; int high; int dominant; float band; float centroid; int rolloff; float fraction; };")
emit("    inline constexpr Sp289Case Sp289Cases[] = {")
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

CASES=[
 (8,[3,0,1,0,2,0,1,0],[0,1,0,2,0,1,0,3],3,6,0.5),
 (8,[1,1,1,1,1,1,1,1],[0,0,0,0,0,0,0,0],4,5,0.75),
 (4,[0,0,0,0],[0,0,0,0],1,4,0.5),
 (16,[2,1,0,0,3,0,0,1,0,0,2,0,0,0,1,0],[0,0,1,1,0,0,2,0,1,1,0,0,3,3,0,0],8,10,0.9),
]
for bins,re,im,low,high,frac in CASES:
    power=[re[i]*re[i]+im[i]*im[i] for i in range(bins)]
    dom=0
    for i in range(bins):
        if power[i]>power[dom]: dom=i
    band=sum(power[low:high]) if low<=high else 0.0
    total=sum(power)
    centroid=sum(i*power[i] for i in range(bins))/total if total>0 else 0.0
    roll=0;acc=0.0
    if total>0:
        for i in range(bins):
            acc+=power[i]
            if acc>=frac*total: roll=i;break
    emit("        {")
    emit(f"            {bins},")
    emit(f"            {{ {', '.join(f(x) for x in pad(re,16))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(im,16))} }},")
    emit(f"            {{ {', '.join(f(x) for x in pad(power,16))} }},")
    emit(f"            {low}, {high}, {dom}, {f(band)}, {f(centroid)}, {roll}, {f(frac)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round289Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round289Vectors.h")
