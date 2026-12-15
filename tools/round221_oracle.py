#!/usr/bin/env python3
"""第 221 轮 oracle：服务容器（单例/工厂/实例/瞬态、依赖解析、循环检测、父作用域）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round221_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=注册单例(value=arg) 1=注册工厂(dep=arg,delta=extra) ")
emit("    //       2=注册外部实例(index=arg) 3=解析 4=注册数 5=是否注册 6=注册瞬态工厂")
emit("    struct ServiceRegOp { int kind; int key; int arg; int extra; int expected; };")
emit("    struct ServiceRegCase { int opCount; ServiceRegOp ops[16]; };")
emit("    inline constexpr ServiceRegCase ServiceRegCases[] = {")
INST=[100,101,102,103]
def simulate(ops):
    entries={}; result=[]; cache={}
    def resolve(key,resolving):
        if key in cache: return cache[key]
        e=entries.get(key)
        if e is None: return None
        if e[0]!='factory': return e[1]
        if key in resolving: return None
        base=resolve(e[1],resolving|{key})
        value=(base if base is not None else 0)+e[2]
        cache[key]=value
        return value
    for kind,key,arg,extra in ops:
        k='k%d'%key
        if kind in (0,1,2,6):
            if k in entries: result.append(0)
            else:
                if kind==0: entries[k]=('value',arg)
                elif kind==2: entries[k]=('value',INST[arg])
                else: entries[k]=('factory','k%d'%arg,extra)
                result.append(1)
        elif kind==3:
            v=resolve(k,set()); result.append(v if v is not None else -1)
        elif kind==4: result.append(len(entries))
        else: result.append(1 if k in entries else 0)
    return result

CASES=[
 # 单例：重复注册失败；解析拿到同一值
 [(0,0,5,0),(0,0,9,0),(3,0,0,0),(4,0,0,0),(5,0,0,0),(5,1,0,0)],
 # 工厂依赖链 + 循环依赖
 [(0,0,10,0),(1,1,0,1),(1,2,1,2),(3,2,0,0),(3,1,0,0),(1,3,4,7),(1,4,3,7),(3,3,0,0),(3,4,0,0)],
 # 外部实例 + 瞬态 + 失败解析
 [(2,0,1,0),(6,1,0,3),(3,0,0,0),(3,1,0,0),(4,0,0,0),(3,9,0,0),(5,1,0,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,key,arg,extra),exp in zip(ops,res):
        emit(f"                {{ {kind}, {key}, {arg}, {extra}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round221Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round221Vectors.h")
