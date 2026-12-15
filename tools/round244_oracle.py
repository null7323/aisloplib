#!/usr/bin/env python3
"""第 244 轮 oracle：瞬态资源别名（生命周期重叠才复用，输出偏移与峰值）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round244_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct RaRes { long long size; int align; int first; int last; };")
emit("    struct AliasCase { int count; RaRes resources[8]; long long offsets[8]; long long peak; };")
emit("    inline constexpr AliasCase AliasCases[] = {")
def roundup(v,a): return (v+a-1)//a*a if a else v
def plan(res):
    n=len(res); offs=[None]*n; placed=[]
    order=sorted(range(n),key=lambda i:(res[i][2],i))
    for i in order:
        size,align,first,last=res[i]
        cur=0
        while True:
            conflict=False
            for j in placed:
                js,jal,jf,jl=res[j]
                overlap = not (last<jf or jl<first)
                if overlap and cur<offs[j]+js and offs[j]<cur+size:
                    cur=roundup(offs[j]+js,align); conflict=True; break
            if not conflict: break
        offs[i]=cur; placed.append(i)
    end=max((offs[i]+res[i][0]) for i in range(n)) if n else 0
    return offs, roundup(end,16)
CASES=[
 [ (100,16,0,1),(100,16,2,3),(100,16,4,5) ],
 [ (64,64,0,2),(64,64,1,3) ],
 [ (100,16,0,2),(8,8,1,3) ],
 [ (300,16,0,1),(10,256,0,1) ],
 [ (16,16,0,0),(32,16,0,0),(64,16,0,0) ],
]
for res in CASES:
    offs,peak=plan(res)
    emit("        {")
    emit(f"            {len(res)}, {{")
    for size,align,first,last in res:
        emit(f"                {{ {size}LL, {align}, {first}, {last} }},")
    emit("            }, {")
    emit(f"                {', '.join(str(o)+'LL' for o in offs)}")
    emit(f"            }}, {peak}LL")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round244Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round244Vectors.h")
