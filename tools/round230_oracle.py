#!/usr/bin/env python3
"""第 230 轮 oracle：后端无关的 GPU 计算描述符（dispatch/绑定/对齐/限制校验）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round230_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=MakeDispatch(gx,gy,gz,lx,ly,lz)->组数编码 x*10000+y*100+z ")
emit("    //       1=总线程数 2=dispatch 合法 3=AlignTo(a,b) 4=绑定合法(slot=a,stride=b) ")
emit("    //       5=满足硬件限制(maxThreads=a)")
emit("    struct CpOp { int kind; int a; int b; int c; int d; int e; int f; long long expected; };")
emit("    struct CpCase { int opCount; CpOp ops[14]; };")
emit("    inline constexpr CpCase CpCases[] = {")
def ceil_div(a,b): return (a+b-1)//b if b else 0
def simulate(ops):
    cur=None; result=[]
    for kind,a,b,c,d,e,f in ops:
        if kind==0:
            cur=(ceil_div(a,d),ceil_div(b,e),ceil_div(c,f),d,e,f)
            result.append(cur[0]*10000+cur[1]*100+cur[2])
        elif kind==1:
            g=cur or (0,0,0,1,1,1)
            result.append(g[0]*g[1]*g[2]*g[3]*g[4]*g[5])
        elif kind==2:
            g=cur or (0,0,0,1,1,1)
            local=g[3]*g[4]*g[5]
            result.append(1 if 1<=local<=1024 and g[0]<=65535 and g[1]<=65535 and g[2]<=65535 else 0)
        elif kind==3:
            result.append(((a+b-1)//b*b) if b>0 else a)
        elif kind==4:
            result.append(1 if 0<=a<8 and b>0 else 0)
        else:
            g=cur or (0,0,0,1,1,1)
            result.append(1 if g[3]*g[4]*g[5]<=a else 0)
    return result

CASES=[
 [(0,100,1,1,64,1,1),(1,0,0,0,0,0,0),(2,0,0,0,0,0,0),(5,1024,0,0,0,0,0),
  (3,17,8,0,0,0,0),(4,0,4,0,0,0,0),(4,8,4,0,0,0,0)],
 [(0,129,65,33,8,8,4),(1,0,0,0,0,0,0),(2,0,0,0,0,0,0),(5,256,0,0,0,0,0),
  (0,0,0,0,8,8,4),(1,0,0,0,0,0,0),(2,0,0,0,0,0,0)],
 [(0,10,10,10,10,10,10),(2,0,0,0,0,0,0),(5,1024,0,0,0,0,0),
  (3,100,16,0,0,0,0),(3,7,3,0,0,0,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,a,b,c,d,e,f),exp in zip(ops,res):
        emit(f"                {{ {kind}, {a}, {b}, {c}, {d}, {e}, {f}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round230Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round230Vectors.h")
