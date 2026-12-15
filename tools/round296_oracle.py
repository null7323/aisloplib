#!/usr/bin/env python3
"""第 296 轮 oracle：梅尔刻度与三角滤波器组。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round296_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Mel296Case { float sampleRate; int fftBins; int filters; float lowHz; float highHz;")
emit("                       float power[16]; float weights[64]; float energies[8]; };")
emit("    inline constexpr Mel296Case Mel296Cases[] = {")
import math
def f(v): return ('%.6ff' % v)
def hz2mel(hz): return 2595.0*math.log10(1.0+hz/700.0)
def mel2hz(m): return 700.0*(10.0**(m/2595.0)-1.0)

CASES=[
 (8000.0,9,4,0.0,4000.0,[float(i+1) for i in range(9)]),
 (16000.0,9,6,100.0,7000.0,[float((i*3)%7) for i in range(9)]),
 (8000.0,5,3,0.0,4000.0,[1.0]*5),
]
for fs,bins,filters,low,high,power in CASES:
    melLow=hz2mel(low); melHigh=hz2mel(high)
    points=[low+(high-low)*0 for _ in range(filters+2)]
    points=[mel2hz(melLow+(melHigh-melLow)*i/(filters+1)) for i in range(filters+2)]
    weights=[]
    for m in range(filters):
        row=[0.0]*bins
        left,center,right=points[m],points[m+1],points[m+2]
        for b in range(bins):
            hz=b*fs/(2.0*(bins-1))
            if left<hz<center: row[b]=(hz-left)/(center-left)
            elif center<=hz<right: row[b]=(right-hz)/(right-center)
        weights.append(row)
    energies=[]
    for m in range(filters):
        energies.append(sum(weights[m][b]*power[b] for b in range(bins)))
    flat=[v for row in weights for v in row]
    emit("        {")
    emit(f"            {f(fs)}, {bins}, {filters}, {f(low)}, {f(high)},")
    emit(f"            {{ {', '.join(f(v) for v in (power+[0.0]*(16-len(power))))} }},")
    emit(f"            {{ {', '.join(f(v) for v in (flat+[0.0]*(64-len(flat))))} }},")
    emit(f"            {{ {', '.join(f(v) for v in (energies+[0.0]*(8-len(energies))))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round296Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round296Vectors.h")
