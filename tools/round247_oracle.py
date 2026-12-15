#!/usr/bin/env python3
"""第 247 轮 oracle：显存堆子分配（首次适配、对齐、合并、碎片率）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round247_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=分配(大小,对齐)→偏移或 -1 1=释放(偏移)→1/0 2=已用 3=峰值")
emit("    //       4=最大空闲块 5=空闲块数 6=碎片率(基点)")
emit("    struct HpOp { int kind; long long a; long long b; long long expected; };")
emit("    struct HpCase { long long total; int opCount; HpOp ops[20]; };")
emit("    inline constexpr HpCase HpCases[] = {")

def roundup(v,a): return (v+a-1)//a*a if a else v

class H:
    def __init__(self,total,default_align=256):
        self.total=total; self.default_align=default_align
        self.free=[(0,total)]; self.allocs=[]; self.used=0; self.peak=0
    def alloc(self,size,align):
        if size==0: return -1
        a=align if align else self.default_align
        for idx,(off,sz) in enumerate(self.free):
            cand=roundup(off,a)
            if cand+size<=off+sz:
                pieces=[]
                if cand>off: pieces.append((off,cand-off))
                if cand+size<off+sz: pieces.append((cand+size,off+sz-(cand+size)))
                self.free=self.free[:idx]+pieces+self.free[idx+1:]
                self.free.sort()
                self.allocs.append((cand,size))
                self.used+=size
                self.peak=max(self.peak,self.used)
                return cand
        return -1
    def free_at(self,off):
        for i,(o,s) in enumerate(self.allocs):
            if o==off:
                self.allocs.pop(i); self.used-=s
                self.free.append((o,s)); self.free.sort()
                merged=[]
                for blk in self.free:
                    if merged and merged[-1][0]+merged[-1][1]==blk[0]:
                        merged[-1]=(merged[-1][0],merged[-1][1]+blk[1])
                    else: merged.append(blk)
                self.free=merged
                return 1
        return 0
    def largest(self): return max((s for _,s in self.free), default=0)
    def frag(self):
        tot=sum(s for _,s in self.free)
        if tot==0: return 0
        return 10000-(self.largest()*10000)//tot

def simulate(case):
    h=H(case[0]); res=[]
    for kind,a,b in case[1]:
        if kind==0: res.append(h.alloc(a,b))
        elif kind==1: res.append(h.free_at(a))
        elif kind==2: res.append(h.used)
        elif kind==3: res.append(h.peak)
        elif kind==4: res.append(h.largest())
        elif kind==5: res.append(len(h.free))
        else: res.append(h.frag())
    return res

CASES=[
 (1024,[(0,256,256),(0,256,256),(2,0,0),(3,0,0),(4,0,0),(5,0,0),(0,512,256),(4,0,0),(5,0,0)]),
 (1024,[(0,100,1),(0,100,1),(0,100,1),(2,0,0),(1,0,0),(4,0,0),(5,0,0),(6,0,0)]),
 (1024,[(0,512,256),(0,512,256),(0,100,256),(1,0,0),(1,512,0),(2,0,0),(4,0,0),(5,0,0)]),
 (1000,[(0,300,64),(0,300,64),(0,300,64),(0,300,64),(2,0,0),(3,0,0),(4,0,0),(5,0,0),(6,0,0)]),
 (256,[(0,128,128),(0,128,128),(1,128,0),(0,128,128),(2,0,0),(5,0,0),(6,0,0)]),
 (1024,[(0,0,0),(0,2048,0),(2,0,0),(5,0,0),(1,999,0),(4,0,0)]),
]
for case in CASES:
    res=simulate(case)
    emit("        {")
    emit(f"            {case[0]}LL, {len(case[1])}, {{")
    for (kind,a,b),exp in zip(case[1],res):
        emit(f"                {{ {kind}, {a}LL, {b}LL, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round247Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round247Vectors.h")
