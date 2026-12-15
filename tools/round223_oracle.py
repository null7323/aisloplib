#!/usr/bin/env python3
"""第 223 轮 oracle：模块宿主（依赖拓扑排序 / 生命周期 / 循环检测 / 失败注入）。"""
from collections import deque
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round223_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=注册模块(name, dep1, dep2) 1=初始化(failIndex=name,-1 无失败) ")
emit("    //       2=启动 3=停止 4=日志数 5=模块状态(name) 6=清空 7=日志项(dep1=下标)")
emit("    struct ModHostOp { int kind; int name; int dep1; int dep2; int expected; };")
emit("    struct ModHostCase { int opCount; ModHostOp ops[18]; };")
emit("    inline constexpr ModHostCase ModHostCases[] = {")
# 状态: 0=已注册 1=已初始化 2=已启动 3=已停止 4=失败 5=不存在
def simulate(ops):
    mods=[]; log=[]; order=[]; result=[]
    def name_of(i): return 'm%d'%i
    def build_order():
        n=len(mods); indeg=[0]*n; adj=[[] for _ in range(n)]
        for i,m in enumerate(mods):
            for d in (m[0],m[1]):
                if d>=0 and 0<=d<n:
                    adj[d].append(i); indeg[i]+=1
                elif d>=0:
                    return None
        q=deque(i for i in range(n) if indeg[i]==0); res=[]
        while q:
            u=q.popleft(); res.append(u)
            for v in adj[u]:
                indeg[v]-=1
                if indeg[v]==0: q.append(v)
        return res if len(res)==n else None
    for kind,name,dep1,dep2 in ops:
        if kind==0:
            ok = name>=0 and all(d==-1 or 0<=d<len(mods) for d in (dep1,dep2)) \
                 and name not in [i for i,_ in enumerate(mods)] \
                 and name==len(mods) and name!=dep1 and name!=dep2
            if ok: mods.append((dep1,dep2,0))
            result.append(1 if ok else 0)
        elif kind==1:
            if not mods: result.append(1); continue
            if order and all(m[2]!=0 for m in mods): result.append(1); continue
            built=build_order()
            if built is None: order=[]; result.append(0); continue
            order=built; failed=False
            for idx in order:
                log.append((1,idx))
                if idx==name:
                    log.append((4,idx)); mods[idx]=(mods[idx][0],mods[idx][1],4); failed=True; break
                mods[idx]=(mods[idx][0],mods[idx][1],1)
            result.append(0 if failed else 1)
        elif kind==2:
            if not order: result.append(0); continue
            for idx in order: log.append((2,idx)); mods[idx]=(mods[idx][0],mods[idx][1],2)
            result.append(1)
        elif kind==3:
            if not order: result.append(0); continue
            for idx in reversed(order): log.append((3,idx)); mods[idx]=(mods[idx][0],mods[idx][1],3)
            result.append(1)
        elif kind==4: result.append(len(log))
        elif kind==5: result.append(mods[name][2] if 0<=name<len(mods) else 5)
        elif kind==6:
            mods=[]; log=[]; order=[]; result.append(1)
        else:
            i=dep1
            result.append(log[i][0]*100+log[i][1] if 0<=i<len(log) else -1)
    return result

CASES=[
 # 线性依赖 A<-B<-C，注册顺序即拓扑序
 [(0,0,-1,-1),(0,1,0,-1),(0,2,1,-1),(5,0,0,0),(1,-1,0,0),(4,0,0,0),
  (7,0,-1,0),(7,0,-1,1),(7,0,-1,2),(2,0,0,0),(3,0,0,0),
  (7,0,-1,3),(7,0,-1,4),(7,0,-1,5),(5,2,0,0)],
 # 菱形：A, B(A), C(A), D(B,C)
 [(0,0,-1,-1),(0,1,0,-1),(0,2,0,-1),(0,3,1,2),(1,-1,0,0),(4,0,0,0),
  (7,0,-1,0),(7,0,-1,1),(7,0,-1,2),(7,0,-1,3),(2,0,0,0),(5,3,0,0)],
 # 循环依赖：A(B), B(A)
 [(0,0,1,-1),(0,1,0,-1),(1,-1,0,0),(4,0,0,0),(5,0,0,0),(5,1,0,0)],
 # 初始化失败注入：A, B(A)，B 初始化失败
 [(0,0,-1,-1),(0,1,0,-1),(1,1,0,0),(4,0,0,0),(5,0,0,0),(5,1,0,0),
  (7,0,-1,0),(7,0,-1,1),(2,0,0,0),(6,0,0,0),(4,0,0,0),(1,-1,0,0),(4,0,0,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,name,d1,d2),exp in zip(ops,res):
        emit(f"                {{ {kind}, {name}, {d1}, {d2}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round223Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round223Vectors.h")
