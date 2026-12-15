#!/usr/bin/env python3
"""第 227 轮 oracle：动态 Variant（整数/实数/布尔/文本/空，短文本内联存储）。"""
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('\\','\\\\').replace('"','\\"')+'"'
emit("// 由 tools/round227_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=设整数 1=设实数(arg/10) 2=设布尔 3=设文本 4=清空 ")
emit("    //       5=类型 6=整数值 7=实数值*100 8=布尔 9=文本长度 10=内联文本 11=文本校验和")
emit("    struct VarOp { int kind; int arg; const char* text; int expected; };")
emit("    struct VarCase { int opCount; VarOp ops[14]; };")
emit("    inline constexpr VarCase VarCases[] = {")
KIND={'empty':0,'int':1,'real':2,'bool':3,'text':5}
def simulate(ops):
    state=('empty',0,''); result=[]
    for kind,arg,text in ops:
        if kind==0: state=('int',arg,'')
        elif kind==1: state=('real',arg/10.0,'')
        elif kind==2: state=('bool',arg,'')
        elif kind==3: state=('text',0,text)
        elif kind==4: state=('empty',0,'')
        elif kind==5: result.append(KIND[state[0]]); continue
        elif kind==6:
            v=state[1]
            result.append(int(v) if state[0] in ('int','bool','real') else 0); continue
        elif kind==7:
            v=state[1]
            result.append(int(round(v*100)) if state[0]=='real' else (v*100 if state[0] in ('int','bool') else 0)); continue
        elif kind==8:
            result.append(1 if (state[1]!=0 and state[0] in ('int','real','bool')) else 0); continue
        elif kind==9: result.append(len(state[2]) if state[0]=='text' else 0); continue
        elif kind==10: result.append(1 if state[0]=='text' and len(state[2])<=15 else 0); continue
        else: result.append(sum(ord(c) for c in state[2]) if state[0]=='text' else 0); continue
        result.append(0)
    return result

CASES=[
 [(0,42,''),(5,0,''),(6,0,''),(7,0,''),(8,0,''),(9,0,''),(4,0,''),(5,0,'')],
 [(1,25,''),(5,0,''),(6,0,''),(7,0,''),(8,0,'')],
 [(2,0,''),(5,0,''),(6,0,''),(8,0,''),(2,1,''),(8,0,'')],
 [(3,0,'hello'),(5,0,''),(9,0,''),(10,0,''),(11,0,'')],
 [(3,0,'abcdefghijklmnopqrst'),(9,0,''),(10,0,''),(11,0,'')],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,arg,text),exp in zip(ops,res):
        emit(f"                {{ {kind}, {arg}, {cq(text)}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round227Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round227Vectors.h")
