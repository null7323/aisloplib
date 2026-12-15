#!/usr/bin/env python3
"""第 245 轮 oracle：图形管线状态（默认值、合法性校验位、状态键哈希）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round245_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=样本数 1=拓扑 2=剔除 3=填充 4=深度(开,写,比较) 5=模板(开,读掩,写掩)")
emit("    //       6=混合目标(索引,开,写掩,颜色op,alpha op) 7=目标数 8=图元重启 9=深度偏移")
emit("    //       10=校验位 11=状态键低32位")
emit("    struct Ps245Op { int kind; int a; int b; int c; int d; int e; long long expected; };")
emit("    struct Ps245Case { int opCount; Ps245Op ops[20]; };")
emit("    inline constexpr Ps245Case Ps245Cases[] = {")

def fnv64(bs):
    h=14695981039346656037
    for b in bs: h=((h^b)*1099511628211) & ((1<<64)-1)
    return h

class St:
    def __init__(self):
        self.samples=1; self.topology=3; self.cull=1; self.fill=0
        self.depth_enable=True; self.depth_write=True; self.depth_func=2
        self.stencil_enable=False; self.stencil_read=0xFF; self.stencil_write=0xFF
        self.targets=[[False,15,0,0] for _ in range(8)]  # enable, mask, colorOp, alphaOp
        self.target_count=1; self.restart=False; self.bias=0
    def validate(self):
        e=0
        if self.samples not in (1,2,4,8,16): e|=1<<0
        for i in range(min(self.target_count,8)):
            en,mask,cop,aop=self.targets[i]
            if en and mask==0: e|=1<<1
            if en and (cop>4 or aop>4): e|=1<<2
        if self.stencil_enable and not self.depth_enable: e|=1<<3
        if self.depth_write and not self.depth_enable: e|=1<<4
        if not (-16<=self.bias<=15): e|=1<<5
        if self.restart and self.topology==0: e|=1<<6
        if self.target_count<1 or self.target_count>8: e|=1<<7
        return e
    def key_bytes(self):
        bs=[self.samples, self.topology, self.cull, self.fill,
            1 if self.depth_enable else 0, 1 if self.depth_write else 0, self.depth_func,
            1 if self.stencil_enable else 0, self.stencil_read, self.stencil_write,
            self.target_count, 1 if self.restart else 0, self.bias & 0xFF]
        for i in range(8):
            en,mask,cop,aop=self.targets[i]
            bs += [1 if en else 0, mask, cop, aop]
        return bs

def simulate(ops):
    st=St(); res=[]
    for kind,a,b,c,d,e in ops:
        if kind==0: st.samples=a; res.append(0)
        elif kind==1: st.topology=a; res.append(0)
        elif kind==2: st.cull=a; res.append(0)
        elif kind==3: st.fill=a; res.append(0)
        elif kind==4: st.depth_enable=bool(a); st.depth_write=bool(b); st.depth_func=c; res.append(0)
        elif kind==5: st.stencil_enable=bool(a); st.stencil_read=b; st.stencil_write=c; res.append(0)
        elif kind==6:
            st.targets[a]=[bool(b),c,d,e]; res.append(0)
        elif kind==7: st.target_count=a; res.append(0)
        elif kind==8: st.restart=bool(a); res.append(0)
        elif kind==9: st.bias=a; res.append(0)
        elif kind==10: res.append(st.validate())
        else: res.append(fnv64(st.key_bytes()) & 0xFFFFFFFF)
    return res

CASES=[
 [(0,0,0,0,0,0),(0,0,0,0,0,0),(10,0,0,0,0,0)],
 [(0,4,0,0,0,0),(1,3,0,0,0,0),(2,1,0,0,0,0),(3,0,0,0,0,0),(10,0,0,0,0,0),
  (11,0,0,0,0,0)],
 [(7,1,0,0,0,0),(6,0,1,7,0,1),(10,0,0,0,0,0),(7,1,0,0,0,0),(6,0,1,0,0,1),
  (10,0,0,0,0,0)],
 [(4,0,1,3,0,0),(10,0,0,0,0,0),(5,1,255,255,0,0),(10,0,0,0,0,0),
  (4,1,0,3,0,0),(5,1,255,255,0,0),(10,0,0,0,0,0)],
 [(9,20,0,0,0,0),(10,0,0,0,0,0),(9,-16,0,0,0,0),(10,0,0,0,0,0),(9,15,0,0,0,0),(10,0,0,0,0,0)],
 [(1,0,0,0,0,0),(8,1,0,0,0,0),(10,0,0,0,0,0),(1,3,0,0,0,0),(10,0,0,0,0,0)],
 [(7,9,0,0,0,0),(10,0,0,0,0,0),(7,0,0,0,0,0),(10,0,0,0,0,0)],
 [(11,0,0,0,0,0),(6,0,1,15,1,1),(7,2,0,0,0,0),(11,0,0,0,0,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,a,b,c,d,e),exp in zip(ops,res):
        emit(f"                {{ {kind}, {a}, {b}, {c}, {d}, {e}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round245Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round245Vectors.h")
