#!/usr/bin/env python3
"""第 262 轮 oracle：访存合并模型（缓存行事务、效率、共享内存 bank 冲突）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round262_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=设置第 a 个 lane 的地址 1=分析(元素字节=a, 缓存行=b)→事务数")
emit("    //       2=效率基点 3=bank 冲突数 4=请求字节 5=不同缓存行数")
emit("    struct Mc262Op { int kind; int a,b; long long expected; };")
emit("    struct Mc262Case { int opCount; Mc262Op ops[16]; unsigned int addr[32]; };")
emit("    inline constexpr Mc262Case Mc262Cases[] = {")

def simulate(case):
    addr=list(case[1]);res=[];cur=(0,0,0,0,0)
    for item in case[0]:
        kind,a,b = item[0],item[1],item[2]
        if kind==0:
            addr[a]=b;res.append(0)
        elif kind==1:
            size=a or 1;line=b or 128
            lines=set((addr[i]*size)//line for i in range(32))
            banks=set((addr[i]*size//4)%32 for i in range(32))
            tx=len(lines)
            eff=min(10000,(32*size*10000)//(tx*line)) if tx else 0
            conflict=32-len(banks)
            cur=(tx,eff,conflict,32*size,len(lines));res.append(tx)
        elif kind==2: res.append(cur[1])
        elif kind==3: res.append(cur[2])
        elif kind==4: res.append(cur[3])
        else: res.append(cur[4])
    return res

CASES=[
 ([(1,4,128,0),(2,0,0,0),(3,0,0,0),(4,0,0,0),(5,0,0,0)],
  list(range(32))+[0]*0),
 ([(1,4,128,0),(2,0,0,0),(3,0,0,0),(4,0,0,0),(5,0,0,0)],
  [i*32 for i in range(32)]),
 ([(1,4,128,0),(2,0,0,0),(3,0,0,0),(5,0,0,0)],
  [0]*32),
 ([(1,4,128,0),(3,0,0,0),(2,0,0,0),(0,5,32,0),(1,4,128,0),(3,0,0,0),(5,0,0,0)],
  list(range(32))),
 ([(1,4,128,0),(2,0,0,0),(1,16,128,0),(2,0,0,0),(4,0,0,0)],
  list(range(32))),
]
for ops,addr in CASES:
    res=simulate((ops,addr))
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for op,exp in zip(ops,res):
        emit(f"                {{ {op[0]}, {op[1]}, {op[2]}, {exp}LL }},")
    emit("            }, {")
    emit("                " + ', '.join(str(x) for x in addr) + "")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round262Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round262Vectors.h")
