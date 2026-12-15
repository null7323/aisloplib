#!/usr/bin/env python3
"""第 261 轮 oracle：间接命令缓冲布局（dispatch/draw 参数写入与读回、容量校验）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round261_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=写 dispatch(偏移,gx,gy,gz) 1=读 dispatch.gx(偏移)")
emit("    //       2=写 draw(偏移,顶点数,实例数) 3=读 draw.vertexCount(偏移)")
emit("    //       4=所需字节(kind 0=dispatch/1=draw/2=drawIndexed, 数量) 5=对齐偏移")
emit("    //       6=缓冲区前 a 字节校验和")
emit("    struct Ic261Op { int kind; int a,b,c,d; long long expected; };")
emit("    struct Ic261Case { int opCount; Ic261Op ops[16]; };")
emit("    inline constexpr Ic261Case Ic261Cases[] = {")

import struct
CAP=256
def roundup(v,a): return (v+a-1)//a*a if a else v
SIZES=[12,16,20]

def simulate(ops):
    buf=bytearray(CAP);res=[]
    for kind,a,b,c,d in ops:
        if kind==0:
            if a<0 or a+12>CAP: res.append(0)
            else: buf[a:a+12]=struct.pack('<III',b,c,d);res.append(1)
        elif kind==1:
            res.append(struct.unpack('<I',buf[a:a+4])[0] if a+4<=CAP else 0)
        elif kind==2:
            if a<0 or a+16>CAP: res.append(0)
            else: buf[a:a+16]=struct.pack('<IIII',b,c,0,0);res.append(1)
        elif kind==3:
            res.append(struct.unpack('<I',buf[a:a+4])[0] if a+4<=CAP else 0)
        elif kind==4: res.append(SIZES[a]*b)
        elif kind==5: res.append(roundup(a,b))
        else: res.append(sum(buf[:a]))
    return res

CASES=[
 [(4,0,1,0,0),(4,1,1,0,0),(4,2,1,0,0),(0,64,256,1,1),(1,64,0,0,0),(6,76,0,0,0),
  (5,77,4,0,0),(0,80,10,20,30),(1,80,0,0,0)],
 [(0,0,100,200,300),(2,16,7,3,0),(3,16,0,0,0),(1,0,0,0,0),(6,32,0,0,0)],
 [(0,252,1,2,3),(6,12,0,0,0),(4,1,4,0,0),(5,13,4,0,0),(5,12,0,0,0)],
 [(2,64,12345,67,0),(3,64,0,0,0),(0,80,1,1,1),(1,80,0,0,0),(6,96,0,0,0)],
]
for case in CASES:
    res=simulate(case)
    emit("        {")
    emit(f"            {len(case)}, {{")
    for op,exp in zip(case,res):
        emit(f"                {{ {', '.join(str(x) for x in op[:5])}, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round261Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round261Vectors.h")
