#!/usr/bin/env python3
"""第 224 轮 oracle：通用词法分析器（标识符/数字/字符串/注释/标点/错误/位置）。"""
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('\\','\\\\').replace('"','\\"').replace('\n','\\n').replace('\t','\\t').replace('\r','\\r')+'"'
emit("// 由 tools/round224_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct LexTok { int kind; const char* text; int line; int column; };")
emit("    struct LexCase { const char* source; int count; LexTok tokens[16]; };")
emit("    inline constexpr LexCase LexCases[] = {")
KIND={'Identifier':1,'Number':2,'String':3,'Punctuator':4,'Comment':5,'Invalid':6,'End':7}
PUNCT=set('{}()[];,.:=+-*/<>!&|?~%^')
def lex(src):
    i=0; line=1; col=1; out=[]
    def advance(text):
        nonlocal line,col
        for ch in text:
            if ch=='\n': line+=1; col=1
            else: col+=1
    while i<len(src):
        ch=src[i]; start=i; sl=line; sc=col
        if ch.isspace():
            advance(ch); i+=1; continue
        if ch.isalpha() or ch=='_':
            j=i+1
            while j<len(src) and (src[j].isalnum() or src[j]=='_'): j+=1
            text=src[i:j]; out.append(('Identifier',text,sl,sc)); advance(text); i=j; continue
        if ch.isdigit():
            j=i+1
            while j<len(src) and src[j].isdigit(): j+=1
            if j<len(src) and src[j]=='.' and j+1<len(src) and src[j+1].isdigit():
                j+=1
                while j<len(src) and src[j].isdigit(): j+=1
            text=src[i:j]; out.append(('Number',text,sl,sc)); advance(text); i=j; continue
        if ch=='"':
            j=i+1; terminated=False
            while j<len(src):
                if src[j]=='\\' and j+1<len(src): j+=2; continue
                if src[j]=='"': j+=1; terminated=True; break
                j+=1
            text=src[i:j]
            out.append(('String' if terminated else 'Invalid',text,sl,sc)); advance(text); i=j; continue
        if src.startswith('//',i):
            j=src.find('\n',i)
            if j<0: j=len(src)
            text=src[i:j]; out.append(('Comment',text,sl,sc)); advance(text); i=j; continue
        if src.startswith('/*',i):
            j=src.find('*/',i+2)
            j=len(src) if j<0 else j+2
            text=src[i:j]; out.append(('Comment',text,sl,sc)); advance(text); i=j; continue
        if ch in PUNCT:
            out.append(('Punctuator',ch,sl,sc)); advance(ch); i+=1; continue
        out.append(('Invalid',ch,sl,sc)); advance(ch); i+=1
    out.append(('End','',line,col))
    return out

SOURCES=[
 "int foo = 42;",
 "  // hi\nif (x) { return 1.5; }",
 '"hello \\"world\\""; /* block\ncomment */ Color::Red;',
 "@",
 "",
]
for src in SOURCES:
    toks=lex(src)
    emit("        {")
    emit(f"            {cq(src)}, {len(toks)}, {{")
    for kind,text,line,col in toks:
        emit(f"                {{ {KIND[kind]}, {cq(text)}, {line}, {col} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round224Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round224Vectors.h")
