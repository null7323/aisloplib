#!/usr/bin/env python3
"""第 238 轮 oracle：GPU 参数布局（std140 / std430 / WGSL 的类型、数组、结构体对齐）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round238_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=类型布局(type,layout)->size*1000+align 1=数组步长(type,count,layout) ")
emit("    //       2=重置(layout) 3=加成员(type) 4=加数组(type,count) 5=加结构体(align,size) ")
emit("    //       6=总大小 7=对齐")
emit("    struct PlOp { int kind; int a; int b; int c; long long expected; };")
emit("    struct PlCase { int opCount; PlOp ops[16]; };")
emit("    inline constexpr PlCase PlCases[] = {")
SIZE=[4,4,4,4,8,12,16,48,64]
ALIGN=[4,4,4,4,8,16,16,16,16]
def roundup(v,a): return (v+a-1)//a*a if a else v
def type_layout(t,layout): return (SIZE[t],ALIGN[t])
def array_stride(t,layout):
    size,align=SIZE[t],ALIGN[t]
    if layout==0: return roundup(size,16)
    return roundup(size,align)
def simulate(ops):
    cur=0; maxalign=1; layout=0; result=[]
    for kind,a,b,c,_ in ops:
        if kind==0:
            s,al=type_layout(a,b); result.append(s*1000+al)
        elif kind==1:
            result.append(array_stride(a,c))
        elif kind==2:
            layout=a; cur=0; maxalign=1; result.append(0)
        elif kind==3:
            s,al=SIZE[a],ALIGN[a]
            off=roundup(cur,al); cur=off+s; maxalign=max(maxalign,al); result.append(off)
        elif kind==4:
            s,al=SIZE[a],ALIGN[a]
            stride=array_stride(a,layout)
            arr_align=16 if layout==0 else al
            off=roundup(cur,arr_align); cur=off+stride*b; maxalign=max(maxalign,arr_align); result.append(off)
        elif kind==5:
            off=roundup(cur,a); cur=off+b; maxalign=max(maxalign,a); result.append(off)
        elif kind==6:
            sa=roundup(maxalign,16) if layout==0 else maxalign
            result.append(roundup(cur,sa))
        else:
            result.append(roundup(maxalign,16) if layout==0 else maxalign)
    return result

CASES=[
 [(0,0,0,0,0),(0,5,0,0,0),(0,7,0,0,0),(0,5,1,0,0),(1,5,3,0,0),(1,5,3,1,0),
  (2,0,0,0,0),(3,0,0,0,0),(3,5,0,0,0),(3,4,0,0,0),(6,0,0,0,0),(7,0,0,0,0)],
 [(2,1,0,0,0),(3,0,0,0,0),(3,5,0,0,0),(3,0,0,0,0),(6,0,0,0,0),(7,0,0,0,0)],
 [(2,2,0,0,0),(3,0,0,0,0),(4,5,3,0,0),(3,7,0,0,0),(5,16,48,0,0),(4,4,2,0,0),
  (6,0,0,0,0),(7,0,0,0,0)],
 [(2,0,0,0,0),(4,0,5,0,0),(6,0,0,0,0),(2,1,0,0,0),(4,0,5,0,0),(6,0,0,0,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,a,b,c,_),exp in zip(ops,res):
        emit(f"                {{ {kind}, {a}, {b}, {c}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round238Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round238Vectors.h")
