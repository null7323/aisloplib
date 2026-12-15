#!/usr/bin/env python3
"""第 225 轮 oracle：源码生成器（struct 声明 / 枚举转字符串 / 相等比较 / 前向声明）。"""
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('\\','\\\\').replace('"','\\"')+'"'
emit("// 由 tools/round225_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=struct 声明 1=枚举转字符串 2=相等比较 3=前向声明；items 为 \"type name\" 或名字")
emit("    struct GenCase { int kind; const char* name; int itemCount; const char* items[6]; int length; int checksum; int lineCount; };")
emit("    inline constexpr GenCase GenCases[] = {")

def generate(kind,name,items):
    if kind==0:
        lines=["struct "+name,"{"]+["    %s %s{};"%tuple(x.split()) for x in items]+["};",""]
    elif kind==1:
        lines=["inline const char* ToString(%s value) {"%name,"    switch (value)","    {"]
        lines+=['        case %s::%s: return "%s";'%(name,v,v) for v in items]
        lines+=['        default: return "";',"    }","}",""]
    elif kind==2:
        fields=[x.split()[1] for x in items]
        lines=["inline bool operator==(const %s& lhs, const %s& rhs) {"%(name,name),
               "    return "+" && ".join("lhs.%s == rhs.%s"%(f,f) for f in fields)+";","}",""]
    else:
        lines=["struct %s;"%n for n in items]+[""]
    return "\n".join(lines)

CASES=[
 (0,"Point",["int x","int y"]),
 (0,"Empty",[]),
 (0,"Record",["String name","int age","bool active"]),
 (1,"Color",["Red","Green","Blue"]),
 (1,"Flag",["None"]),
 (2,"Point",["int x","int y"]),
 (3,"",["Alpha","Beta","Gamma"]),
]
for kind,name,items in CASES:
    if not name and kind==3: name="Forward"
    text=generate(kind,name,items)
    pi=items+[""]*(6-len(items))
    emit("        {")
    emit(f"            {kind}, {cq(name)}, {len(items)}, {{ {', '.join(cq(x) for x in pi)} }}, "
         f"{len(text)}, {sum(ord(c) for c in text)}, {text.count(chr(10))}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round225Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round225Vectors.h")
