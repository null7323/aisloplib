#!/usr/bin/env python3
"""第 226 轮 oracle：包含依赖分析器（解析/计数/查环/拓扑序/传递闭包）。"""
import re
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('\\','\\\\').replace('"','\\"').replace('\n','\\n')+'"'
emit("// 由 tools/round226_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=添加源(arg1=编号, content=源码) 1=是否有包含 2=是否有环 3=拓扑排序 ")
emit("    //       4=拓扑序第 arg1 项(返回路径编号) 5=传递闭包大小 6=include 数 7=源文件数")
emit("    struct IaOp { int kind; int arg1; int arg2; const char* content; int expected; };")
emit("    struct IaCase { int opCount; IaOp ops[16]; };")
emit("    inline constexpr IaCase IaCases[] = {")
def path(i): return 'h%d.h'%i
PAT=re.compile(r'^\s*#include\s*[<"]([^>"]+)[>"]')
def simulate(ops):
    sources={}; edges={}; include_count=0; order=[]; result=[]
    def graph():
        g={k:set() for k in sources}
        for s,incs in edges.items():
            for target,quoted in incs:
                if quoted and target in sources: g[s].add(target)
        return g
    def reachable(start):
        g=graph(); seen=set(); stack=list(g.get(start,()))
        while stack:
            u=stack.pop()
            if u in seen: continue
            seen.add(u); stack.extend(g.get(u,()))
        seen.discard(start); return len(seen)
    def topo():
        g=graph(); rev={k:set() for k in g}
        for u,vs in g.items():
            for v in vs: rev[v].add(u)
        indeg={k:0 for k in rev}
        for u,vs in rev.items():
            for v in vs: indeg[v]+=1
        ready=sorted(k for k in rev if indeg[k]==0); res=[]
        while ready:
            u=ready.pop(0); res.append(u)
            for v in sorted(rev[u]):
                indeg[v]-=1
                if indeg[v]==0: ready.append(v); ready.sort()
        return res if len(res)==len(g) else None
    def has_cycle():
        g=graph(); color={k:0 for k in g}; found=[False]
        def dfs(u):
            color[u]=1
            for v in g[u]:
                if color[v]==1: found[0]=True
                elif color[v]==0: dfs(v)
            color[u]=2
        for k in g:
            if color[k]==0: dfs(k)
        return found[0]
    for kind,a1,a2,content in ops:
        if kind==0:
            p=path(a1)
            ok = p not in sources
            if ok:
                sources[p]=content
                incs=[]
                for line in content.split('\n'):
                    m=PAT.match(line)
                    if m:
                        include_count+=1
                        quoted='"' in line
                        incs.append((m.group(1),quoted))
                edges[p]=incs
            result.append(1 if ok else 0)
        elif kind==1: result.append(1 if path(a2) in dict((t,q) for t,q in edges.get(path(a1),())) else 0)
        elif kind==2: result.append(1 if has_cycle() else 0)
        elif kind==3:
            t=topo(); order=t or []; result.append(1 if t is not None else 0)
        elif kind==4:
            if a1<len(order): result.append(int(order[a1][1:].split('.')[0]))
            else: result.append(-1)
        elif kind==5: result.append(reachable(path(a1)))
        elif kind==6: result.append(include_count)
        else: result.append(len(sources))
    return result

CASES=[
 [(0,0,0,'#include "h1.h"\n#include "h2.h"\n'),(0,1,0,'#include "h3.h"\n'),
  (0,2,0,'#include "h3.h"\n'),(0,3,0,''),(7,0,0,''),(6,0,0,''),
  (1,0,1,''),(1,0,3,''),(2,0,0,''),(3,0,0,''),
  (4,0,0,''),(4,1,0,''),(4,2,0,''),(4,3,0,''),(5,0,0,'')],
 [(0,0,0,'#include "h1.h"\n'),(0,1,0,'#include "h0.h"\n'),
  (2,0,0,''),(3,0,0,''),(7,0,0,'')],
 [(0,0,0,'#include <h1.h>\n'),(0,1,0,''),(6,0,0,''),(3,0,0,''),
  (4,0,0,''),(4,1,0,''),(5,0,0,''),(0,0,0,''),(7,0,0,'')],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,a1,a2,content),exp in zip(ops,res):
        emit(f"                {{ {kind}, {a1}, {a2}, {cq(content)}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round226Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round226Vectors.h")
