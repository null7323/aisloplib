#!/usr/bin/env python3
"""第 250 轮 oracle：纹理布局（mip 链、行间距对齐、切片/总大小、子资源索引）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round250_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=mip 层数(w,h) 1=第 l 级尺寸(base,l) 2=行间距(w,字节/块,块宽,对齐)")
emit("    //       3=切片字节(w,h,字节/块,块宽,块高,mips)")
emit("    //       4=总字节(arraySize,w,h,字节/块,块宽,块高)，mip 取完整链")
emit("    //       5=子资源索引(mip, slice, mipLevels)")
emit("    struct TxOp { int kind; int a; int b; int c; int d; int e; int f; long long expected; };")
emit("    struct TxCase { int opCount; TxOp ops[12]; };")
emit("    inline constexpr TxCase TxCases[] = {")

def roundup(v,a): return (v+a-1)//a*a if a else v
def mip_count(w,h):
    n=1
    while w>1 or h>1:
        w=max(1,w//2); h=max(1,h//2); n+=1
    return n
def mip_dim(base,level):
    d=base
    for _ in range(level): d=max(1,d//2)
    return d
def row_pitch(w,bpb,bw,align):
    if bw==0: bw=1
    blocks=(w+bw-1)//bw
    return roundup(blocks*bpb,align)
def slice_size(w,h,bpb,bw,bh,mips):
    total=0
    for l in range(mips):
        ww=mip_dim(w,l); hh=mip_dim(h,l)
        if bh==0: bh=1
        rows=(hh+bh-1)//bh
        total+=row_pitch(ww,bpb,bw,256)*rows
    return total
def total_size(w,h,bpb,bw,bh,mips,array_size):
    return slice_size(w,h,bpb,bw,bh,mips)*max(1,array_size)
def subresource(mip,slice_,mip_levels):
    return mip+mip_levels*slice_

def simulate(ops):
    res=[]
    for kind,a,b,c,d,e,f in ops:
        if kind==0: res.append(mip_count(a,b))
        elif kind==1: res.append(mip_dim(a,b))
        elif kind==2: res.append(row_pitch(a,b,c,d))
        elif kind==3: res.append(slice_size(a,b,c,d,e,f))
        elif kind==4:
            # a=arraySize, b=w, c=h, d=字节/块, e=块宽, f=块高（mip 层数取完整链）
            res.append(total_size(b,c,d,e,f,mip_count(b,c),a))
        elif kind==5: res.append(subresource(a,b,c))
        else: res.append(0)
    return res

CASES=[
 [(0,1024,1024,0,0,0,0),(0,1920,1080,0,0,0,0),(0,1,1,0,0,0,0),(0,100,1,0,0,0,0),
  (1,1024,3,0,0,0,0),(1,1,5,0,0,0,0)],
 [(2,1920,4,1,256,0,0),(2,1920,4,1,0,0,0),(2,100,8,4,256,0,0),(2,1,4,1,256,0,0)],
 [(3,1024,1024,4,1,1,11),(3,256,256,4,1,1,9),(3,64,64,8,4,4,7)],
 [(5,0,0,11,0,0,0),(5,3,2,11,0,0,0),(5,10,0,11,0,0,0)],
 [(1,64,0,0,0,0,0),(1,64,6,0,0,0,0),(0,64,64,0,0,0,0)],
 [(4,3,256,256,4,1,1),(4,6,64,64,8,4,4),(4,1,1024,512,2,1,1)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,a,b,c,d,e,f),exp in zip(ops,res):
        emit(f"                {{ {kind}, {a}, {b}, {c}, {d}, {e}, {f}, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round250Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round250Vectors.h")
