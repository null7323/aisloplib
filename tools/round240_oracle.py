#!/usr/bin/env python3
"""第 240 轮 oracle：GPU 派发策略（1D/2D 自动 tile、组数、边界保护、合法性）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round240_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct DpCase { int kind; long long width; long long height; int preferred;")
emit("                    int maxThreads; int maxGroups; int localX; int localY;")
emit("                    int groupsX; int groupsY; int bounds; int valid; long long covered; };")
emit("    inline constexpr DpCase DpCases[] = {")
def ceil_div(a,b): return (a+b-1)//b if b else 0
def clamp_pref(pref,maxthreads):
    v=pref if pref!=0 else 256
    if v>maxthreads: v=maxthreads
    if v==0: v=1
    return v
def plan(kind,w,h,pref,maxthreads,maxgroups):
    lx=clamp_pref(pref,maxthreads)
    if kind==0:
        ly=1; gx=ceil_div(w,lx); gy=1
        bounds=1 if gx*lx!=w else 0
        valid=1 if gx<=maxgroups and lx<=maxthreads else 0
        covered=gx*lx*ly*gy
    else:
        remaining=maxthreads//lx if lx else 1
        ly=remaining if remaining>0 else 1
        if h>0 and ly>h: ly=h
        if ly<1: ly=1
        gx=ceil_div(w,lx); gy=ceil_div(h,ly)
        bounds=1 if (gx*lx!=w or gy*ly!=h) else 0
        valid=1 if gx<=maxgroups and gy<=maxgroups else 0
        covered=gx*lx*gy*ly
    return (lx,ly,gx,gy,bounds,valid,covered)

CASES=[
 (0,1000,1,256,1024,65535),
 (0,1024,1,256,1024,65535),
 (0,100,1,0,1024,65535),
 (0,1000000000,1,256,1024,65535),
 (1,1920,1080,16,1024,65535),
 (1,100,10,32,1024,65535),
 (1,64,64,0,1024,65535),
]
for kind,w,h,pref,mt,mg in CASES:
    lx,ly,gx,gy,b,v,c=plan(kind,w,h,pref,mt,mg)
    emit("        {")
    emit(f"            {kind}, {w}LL, {h}LL, {pref}, {mt}, {mg}, {lx}, {ly}, {gx}, {gy}, {b}, {v}, {c}LL")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round240Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round240Vectors.h")
