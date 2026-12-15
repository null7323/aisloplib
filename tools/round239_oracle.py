#!/usr/bin/env python3
"""第 239 轮 oracle：GPU 参数缓冲打包（按布局写入、零分配、越界拒绝）。"""
import struct
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round239_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=重置(layout) 1..7=写 float/int/uint/bool/vec2/vec3/vec4 ")
emit("    //       8=对齐 9=当前偏移 10=总大小 11=校验和 12=剩余 13=写字节 14=写 mat4")
emit("    struct AbOp { int kind; int a; int b; int c; int d; long long expected; };")
emit("    struct AbCase { int opCount; AbOp ops[18]; };")
emit("    inline constexpr AbCase AbCases[] = {")
CAP=256
def roundup(v,a): return (v+a-1)//a*a if a else v
def simulate(ops):
    buf=bytearray(CAP); cur=0; maxalign=1; layout=0; result=[]
    def put(off,data):
        buf[off:off+len(data)]=data
    def ensure(need):
        return cur+need<=CAP
    def align_to(a):
        nonlocal cur
        cur=roundup(cur,a)
    def size_of():
        align=16 if layout==0 else maxalign
        return roundup(cur,align)
    for kind,a,b,c,d in ops:
        if kind==0:
            buf=bytearray(CAP); cur=0; maxalign=1; layout=a; result.append(0)
        elif kind in (1,2,3,4):
            align=4; off=roundup(cur,align)
            if not ensure(4): result.append(-1); continue
            if kind==1: put(off,struct.pack('<f',a/10.0))
            elif kind==2: put(off,struct.pack('<i',a))
            elif kind==3: put(off,struct.pack('<I',a))
            else: put(off,(b'\x01' if a else b'\x00')+b'\x00'*3)
            cur=off+4; maxalign=max(maxalign,4); result.append(off)
        elif kind==5:
            off=roundup(cur,8)
            if not ensure(8): result.append(-1); continue
            put(off,struct.pack('<ff',a/10.0,b/10.0)); cur=off+8; maxalign=max(maxalign,8); result.append(off)
        elif kind==6:
            off=roundup(cur,16)
            if not ensure(12): result.append(-1); continue
            put(off,struct.pack('<fff',a/10.0,b/10.0,c/10.0)); cur=off+12; maxalign=max(maxalign,16); result.append(off)
        elif kind==7:
            off=roundup(cur,16)
            if not ensure(16): result.append(-1); continue
            put(off,struct.pack('<ffff',a/10.0,b/10.0,c/10.0,d/10.0)); cur=off+16; maxalign=max(maxalign,16); result.append(off)
        elif kind==8:
            cur=roundup(cur,a); result.append(cur)
        elif kind==9: result.append(cur)
        elif kind==10: result.append(size_of())
        elif kind==11:
            result.append(sum(buf[:size_of()]))
        elif kind==12: result.append(CAP-cur)
        elif kind==13:
            off=roundup(cur,4)
            if not ensure(a): result.append(-1); continue
            put(off,bytes([b&0xFF])*a); cur=off+a; maxalign=max(maxalign,4); result.append(off)
        else:
            off=roundup(cur,16)
            if not ensure(64): result.append(-1); continue
            put(off,struct.pack('<16f',*[float(a+i)/10.0 for i in range(16)])); cur=off+64; maxalign=max(maxalign,16); result.append(off)
    return result

CASES=[
 [(0,0,0,0,0),(1,15,0,0,0),(2,-3,0,0,0),(4,1,0,0,0),(9,0,0,0,0),(10,0,0,0,0),
  (11,0,0,0,0),(12,0,0,0,0)],
 [(0,0,0,0,0),(1,10,0,0,0),(6,20,30,40,0),(9,0,0,0,0),(7,1,2,3,4),(10,0,0,0,0),
  (11,0,0,0,0),(9,0,0,0,0)],
 [(0,1,0,0,0),(5,10,20,0,0),(5,30,40,0,0),(14,1,0,0,0),(9,0,0,0,0),(10,0,0,0,0),
  (11,0,0,0,0)],
 [(0,2,0,0,0),(13,8,7,0,0),(8,16,0,0,0),(1,5,0,0,0),(11,0,0,0,0),(9,0,0,0,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,a,b,c,d),exp in zip(ops,res):
        emit(f"                {{ {kind}, {a}, {b}, {c}, {d}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round239Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round239Vectors.h")
