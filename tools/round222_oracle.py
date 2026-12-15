#!/usr/bin/env python3
"""第 222 轮 oracle：命令栈（执行/撤销/重做/批量事务/深度上限/清空）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round222_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=执行加法(arg) 1=执行赋值(arg) 2=撤销 3=重做 4=开始批量 ")
emit("    //       5=结束批量 6=清空 7=设置上限(arg) 8=查询状态(无副作用)")
emit("    struct CmdStackOp { int kind; int arg; int state; int undoCount; int redoCount; };")
emit("    struct CmdStackCase { int opCount; CmdStackOp ops[18]; };")
emit("    inline constexpr CmdStackCase CmdStackCases[] = {")
def simulate(ops):
    state=0; undo=[]; redo=[]; batch=[]; batching=False; limit=10**9
    result=[]
    def push(rec):
        undo.append(rec)
        while len(undo)>limit: undo.pop(0)
    def record(rec):
        nonlocal state
        state=rec[0](state)
        redo.clear()
        if batching: batch.append(rec)
        else: push(rec)
    for kind,arg in ops:
        if kind==0:
            d=arg
            record((lambda s,d=d:s+d, lambda s,d=d:s-d))
        elif kind==1:
            old=state
            record((lambda s,n=arg:n, lambda s,o=old:o))
        elif kind==2:
            if undo:
                rec=undo.pop(); state=rec[1](state); redo.append(rec)
        elif kind==3:
            if redo:
                rec=redo.pop(); state=rec[0](state); push(rec)
        elif kind==4:
            batching=True; batch=[]
        elif kind==5:
            if batching and batch:
                forwards=[f for f,_ in batch]
                backwards=[g for _,g in reversed(batch)]
                def do(s, ds=forwards):
                    for f in ds: s=f(s)
                    return s
                def un(s, us=backwards):
                    for g in us: s=g(s)
                    return s
                push((do,un))
            batch=[]; batching=False
        elif kind==6:
            undo=[]; redo=[]; batch=[]; batching=False
        elif kind==7:
            limit=arg
            while len(undo)>limit: undo.pop(0)
        result.append((state,len(undo),len(redo)))
    return result

CASES=[
 [(0,5),(0,3),(8,0),(2,0),(8,0),(3,0),(8,0),(2,0),(2,0),(3,0),(8,0)],
 [(1,9),(0,2),(2,0),(2,0),(3,0),(3,0),(8,0),(6,0),(8,0),(2,0),(8,0)],
 [(0,1),(4,0),(0,2),(0,3),(8,0),(5,0),(8,0),(2,0),(8,0),(3,0),(8,0)],
 [(7,2),(0,1),(0,2),(0,3),(8,0),(2,0),(8,0),(2,0),(8,0),(7,0),(8,0),(0,4),(8,0)],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,arg),(st,u,r) in zip(ops,res):
        emit(f"                {{ {kind}, {arg}, {st}, {u}, {r} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round222Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round222Vectors.h")
