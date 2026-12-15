#!/usr/bin/env python3
"""第 228 轮 oracle：脚本宿主函数绑定（注册/调用/类型绑定/内联存储判定）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round228_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=注册f0(10) 1=注册f1(20) 2=注册绑定add 3=注册大捕获 ")
emit("    //       4=调用(name, argcount=arg) 5=注销 6=是否注册 7=注册数 8=是否内联存储")
emit("    struct HbOp { int kind; int name; int arg; int expected; };")
emit("    struct HbCase { int opCount; HbOp ops[16]; };")
emit("    inline constexpr HbCase HbCases[] = {")
VALUES={0:10,1:20,2:3,3:40,9:-1}
def simulate(ops):
    table={}; result=[]
    for kind,name,arg in ops:
        if kind==0: result.append(0 if name in table else (table.setdefault(name,('f',0)),1)[1])
        elif kind==1: result.append(0 if name in table else (table.setdefault(name,('f',1)),1)[1])
        elif kind in (2,3): result.append(0 if name in table else (table.setdefault(name,('b' if kind==2 else 'big',0)),1)[1])
        elif kind==4:
            e=table.get(name)
            if e is None: result.append(-1)
            elif e[0]=='b':
                result.append(1+2 if arg==2 else -1)   # add(1,2)=3
            else: result.append(VALUES[name])
        elif kind==5:
            if name in table: del table[name]; result.append(1)
            else: result.append(0)
        elif kind==6: result.append(1 if name in table else 0)
        elif kind==7: result.append(len(table))
        else:
            e=table.get(name)
            result.append(0 if e is None else (0 if e[0]=='big' else 1))
    return result

CASES=[
 [(0,0,0),(1,1,0),(4,0,3),(4,1,0),(6,0,0),(7,0,0),(8,0,0),(8,1,0),
  (5,0,0),(4,0,0),(7,0,0),(6,9,0)],
 [(2,2,0),(4,2,2),(4,2,1),(8,2,0),(6,2,0)],
 [(3,3,0),(4,3,0),(8,3,0),(7,0,0),(5,3,0),(4,3,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,name,arg),exp in zip(ops,res):
        emit(f"                {{ {kind}, {name}, {arg}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round228Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round228Vectors.h")
