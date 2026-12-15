#!/usr/bin/env python3
"""第 295 轮 oracle：直方图内核（计数、百分位、均衡映射）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round295_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Hg295Case { int count; int bins; float low; float high;")
emit("                       float values[16]; int counts[8]; float percent; int percentileBin;")
emit("                       float percentileValue; int map[8]; };")
emit("    inline constexpr Hg295Case Hg295Cases[] = {")
import math
def f(v): return ('%.6ff' % v)

CASES=[
 (8,4,0.0,4.0,[0,1,1,2,3,3,3,4],50),
 (8,8,-1.0,1.0,[-1,-0.5,0,0.25,0.5,0.75,0.9,1.0],80),
 (6,3,0.0,1.0,[0.1,0.2,0.5,0.9,1.0,1.5],25),
]
for n,bins,low,high,vals,pct in CASES:
    counts=[0]*bins
    for v in vals:
        if v<low or v>high: continue
        idx=int((v-low)/(high-low)*bins) if high>low else 0
        if idx>=bins: idx=bins-1
        counts[idx]+=1
    total=sum(counts)
    cum=0; pbin=0
    for i,c in enumerate(counts):
        cum+=c
        if total>0 and cum>=pct*total/100.0:
            pbin=i;break
    pvalue=low+(pbin+0.5)*(high-low)/bins
    # 均衡映射：累计分布 → 输出 bin 下标
    mapping=[];running=0
    for i in range(bins):
        running+=counts[i]
        mapping.append(int(round((bins-1)*running/total)) if total else 0)
    emit("        {")
    emit(f"            {n}, {bins}, {f(low)}, {f(high)},")
    emit(f"            {{ {', '.join(f(v) for v in (vals+[0.0]*(16-len(vals))))} }},")
    emit(f"            {{ {', '.join(str(c) for c in counts)} }}, {f(pct)}, {pbin}, {f(pvalue)},")
    emit(f"            {{ {', '.join(str(m) for m in mapping)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round295Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round295Vectors.h")
