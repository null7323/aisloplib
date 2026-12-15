#!/usr/bin/env python3
"""第 254 轮 oracle：逐帧上传环（对齐分配、帧回收、回绕、驻留统计）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round254_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=推进到帧 a 1=分配(大小,对齐)→偏移或 -1 2=驻留字节 3=回收字节")
emit("    //       4=活跃分配数 5=回绕次数 6=当前游标 7=能否分配(大小)")
emit("    struct Ur254Op { int kind; int a; int b; int expected; };")
emit("    struct Ur254Case { long long capacity; int retention; int opCount; Ur254Op ops[20]; };")
emit("    inline constexpr Ur254Case Ur254Cases[] = {")

def roundup(v,a): return (v+a-1)//a*a if a else v

class R:
    def __init__(self,cap,ret):
        self.cap=cap;self.ret=ret;self.cur=0;self.frame=0
        self.live=[];self.retired=0;self.wraps=0
    def begin(self,f):
        self.frame=f
        keep=[]
        for off,size,fr in self.live:
            if fr+self.ret<=f: self.retired+=size
            else: keep.append((off,size,fr))
        self.live=keep
    def alloc(self,size,align):
        pos=roundup(self.cur,align)
        if pos+size>self.cap:
            # 回绕：先丢弃全部旧的（调用方保证已过 fence）
            self.retired+=sum(s for _,s,_ in self.live)
            self.live=[]; self.cur=0; self.wraps+=1
            pos=roundup(0,align)
        if pos+size>self.cap: return -1
        self.live.append((pos,size,self.frame)); self.cur=pos+size
        return pos
    def can(self,size):
        return 1 if roundup(self.cur,1)+size<=self.cap else 0

def simulate(case):
    r=R(case[0],case[1]); res=[]
    for kind,a,b in case[2]:
        if kind==0: r.begin(a);res.append(0)
        elif kind==1: res.append(r.alloc(a,b))
        elif kind==2: res.append(sum(s for _,s,_ in r.live))
        elif kind==3: res.append(r.retired)
        elif kind==4: res.append(len(r.live))
        elif kind==5: res.append(r.wraps)
        elif kind==6: res.append(r.cur)
        else: res.append(r.can(a))
    return res

CASES=[
 (1024,2,[(0,0,0),(1,256,256),(1,256,256),(2,0,0),(4,0,0),(6,0,0),(7,300,0),
          (0,2,0),(2,0,0),(0,3,0),(2,0,0),(3,0,0),(4,0,0)]),
 (1024,1,[(0,0,0),(1,600,1),(1,600,1),(6,0,0),(5,0,0),(1,600,1),(6,0,0),(5,0,0),
          (2,0,0),(3,0,0),(4,0,0)]),
 (1024,4,[(0,0,0),(1,100,0),(0,1,0),(1,100,0),(0,5,0),(2,0,0),(3,0,0),(4,0,0)]),
 (256,2,[(0,0,0),(1,300,0),(2,0,0),(5,0,0),(6,0,0),(7,300,0)]),
 (512,8,[(0,0,0),(1,64,128),(1,64,128),(1,64,128),(6,0,0),(2,0,0),(4,0,0)]),
]
for case in CASES:
    res=simulate(case)
    emit("        {")
    emit(f"            {case[0]}LL, {case[1]}, {len(case[2])}, {{")
    for (kind,a,b),exp in zip(case[2],res):
        emit(f"                {{ {kind}, {a}LL, {b}LL, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round254Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round254Vectors.h")
