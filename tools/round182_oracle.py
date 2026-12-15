#!/usr/bin/env python3
"""第 182 批 oracle：CSV / 定宽 / INI 增强 / JSON Pointer / S 表达式 / 表格报告。"""
import random
random.seed(1822026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round182_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) CSV 解析（含引号转义）
emit("    // CSV 解析")
emit("    struct CsvNCase { const char* line; int fieldCount; int firstFieldLength; int checksum; };")
emit("    inline constexpr CsvNCase CsvNCases[] = {")
def csv_parse(line):
    fields=[]; cur=""; i=0; inq=False
    while i<len(line):
        c=line[i]
        if inq:
            if c=='"':
                if i+1<len(line) and line[i+1]=='"': cur+='"'; i+=1
                else: inq=False
            else: cur+=c
        else:
            if c=='"': inq=True
            elif c==',': fields.append(cur); cur=""
            else: cur+=c
        i+=1
    fields.append(cur)
    return fields
for line in ['a,b,c','"x,y",z','"he said ""hi""",ok','single','a,,c']:
    fs=csv_parse(line)
    emit("        {")
    emit(f"            {cq(line)}, {len(fs)}, {len(fs[0])}, {sum(len(f) for f in fs)}")
    emit("        },")
emit("    };")
emit("")

# 2) 定宽解析
emit("    // 定宽解析")
emit("    struct FwxNCase { const char* line; int widths[4]; int fieldCount; int secondLength; };")
emit("    inline constexpr FwxNCase FwxNCases[] = {")
for line,w in [("John  25NY","4,4,2,0"),("AB 1234 XYZ","2,5,3,0"),("hello","5,0,0,0")]:
    widths=[int(x) for x in w.split(',')]
    fields=[]; pos=0
    for wd in widths:
        if wd==0: break
        fields.append(line[pos:pos+wd].strip()); pos+=wd
    emit("        {")
    emit(f"            {cq(line)}, {{ {', '.join(str(x) for x in widths)} }}, {len(fields)}, {len(fields[1]) if len(fields)>1 else 0}")
    emit("        },")
emit("    };")
emit("")

# 3) INI 增强：支持 section 与注释
emit("    // INI 解析")
emit("    struct IniNCase { int lineCount; const char* lines[6]; const char* lookupSection; const char* lookupKey; const char* expectedValue; };")
emit("    inline constexpr IniNCase IniNCases[] = {")
INI_CASES=[
  (["[db]","host=localhost","port=5432"],"db","host","localhost"),
  (["[db]","host=localhost","[net]","host=example.com"],"net","host","example.com"),
  (["; comment","[a]","k=v"],"a","k","v"),
]
for lines,sec,key,val in INI_CASES:
    padded=lines+[""]*(6-len(lines))
    emit("        {")
    emit(f"            {len(lines)}, {{ {', '.join(cq(l) for l in padded)} }}, {cq(sec)}, {cq(key)}, {cq(val)}")
    emit("        },")
emit("    };")
emit("")

# 4) JSON Pointer（RFC 6901）：/a/b/0
emit("    // JSON Pointer")
emit("    struct JpNCase { const char* json; const char* pointer; int expectedInt; };")
emit("    inline constexpr JpNCase JpNCases[] = {")
import json as jsonmod
def jptr(doc, ptr):
    cur=doc
    if ptr=="": return cur
    for token in ptr.split('/')[1:]:
        token=token.replace('~1','/').replace('~0','~')
        if isinstance(cur,list): cur=cur[int(token)]
        else: cur=cur[token]
    return cur
cases=[('{"a":{"b":[10,20]}}','/a/b/1'),('{"x":5}','/x'),('{"a":[{"v":3}]}','/a/0/v'),('{"a/b":7}','/a~1b')]
for js,ptr in cases:
    try: v=jptr(jsonmod.loads(js),ptr); exp=int(v)
    except Exception: exp=-1
    emit("        {")
    emit(f"            {cq(js)}, {cq(ptr)}, {exp}")
    emit("        },")
emit("    };")
emit("")

# 5) S 表达式解析：算 ( + 1 2 )、( * 3 ( + 4 5 ) )
emit("    // S 表达式求值")
emit("    struct SxNCase { const char* expr; int expected; };")
emit("    inline constexpr SxNCase SxNCases[] = {")
def sx_eval(expr):
    tokens=expr.replace('(',' ( ').replace(')',' ) ').split()
    pos=[0]
    def parse():
        tok=tokens[pos[0]]; pos[0]+=1
        if tok=='(':
            op=tokens[pos[0]]; pos[0]+=1
            args=[]
            while tokens[pos[0]]!=')': args.append(parse())
            pos[0]+=1
            if op=='+': return sum(args)
            if op=='*':
                r=1
                for a in args: r*=a
                return r
            if op=='-': return args[0]-sum(args[1:])
            return 0
        return int(tok)
    return parse()
for e in ["( + 1 2 )","( * 3 ( + 4 5 ) )","( - 10 3 2 )","42"]:
    emit("        {")
    emit(f"            {cq(e)}, {sx_eval(e)}")
    emit("        },")
emit("    };")
emit("")

# 6) 表格报告：列宽对齐 + 分隔线
emit("    // 表格报告")
emit("    struct TabNCase { int rowCount; int colCount; int widths[4]; int totalWidth; int expectedLineCount; };")
emit("    inline constexpr TabNCase TabNCases[] = {")
for rows,cols,widths in [(3,2,[10,8]),(2,3,[5,5,5]),(4,1,[20])]:
    total=sum(widths)+3*(cols-1)
    emit("        {")
    emit(f"            {rows}, {cols}, {{ {', '.join(str(x) for x in widths)}, 0 }}, {total}, {rows+2}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round182Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round182Vectors.h")
