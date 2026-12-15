#!/usr/bin/env python3
"""第 242 轮 oracle：GPU 参数结构体镜像生成（C++ 显式 padding + offsetof 断言）。"""
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('\\','\\\\').replace('"','\\"')+'"'
emit("// 由 tools/round242_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct MirrorCase { int layout; const char* name; int count; int types[6];")
emit("                    const char* names[6]; int length; int checksum; long long hash; };")
emit("    inline constexpr MirrorCase MirrorCases[] = {")
SIZE=[4,4,4,4,8,12,16,48,64]
ALIGN=[4,4,4,4,8,16,16,16,16]
BASE=['float','int32_t','uint32_t','uint32_t','float','float','float','float','float']
SUFFIX=['','','','','[2]','[3]','[4]','[12]','[16]']
def roundup(v,a): return (v+a-1)//a*a if a else v
def mirror(layout,name,types,names):
    lines=['struct %s'%name,'{']
    cursor=0; maxalign=1; pad=0; offs=[]
    for t,n in zip(types,names):
        al=ALIGN[t]; off=roundup(cursor,al)
        if off>cursor:
            lines.append('    unsigned char _pad%d[%d];'%(pad,off-cursor)); pad+=1
        offs.append((n,off))
        lines.append('    alignas(%d) %s %s%s;'%(al,BASE[t],n,SUFFIX[t]))
        cursor=off+SIZE[t]; maxalign=max(maxalign,al)
    size=roundup(cursor,16 if layout==0 else maxalign)
    if size>cursor:
        lines.append('    unsigned char _padEnd[%d];'%(size-cursor))
    lines.append('};')
    for n,off in offs:
        lines.append('static_assert(offsetof(%s, %s) == %d, "%s offset");'%(name,n,off,n))
    lines.append('static_assert(sizeof(%s) == %d, "%s size");'%(name,size,name))
    return '\n'.join(lines)+'\n'
def fnv(t):
    h=14695981039346656037
    for ch in t: h=(h^ord(ch))*1099511628211 & ((1<<64)-1)
    return h&0xFFFFFFFF
CASES=[
 (0,'Params',[0],[ 'exposure' ]),
 (0,'Params',[0,5],[ 'exposure','origin' ]),
 (0,'Params',[0,5,7,6],[ 'exposure','origin','viewProj','color' ]),
 (1,'Block',[1,2,4],[ 'count','seed','uv' ]),
 (0,'Empty',[],[],),
]
for c in CASES:
    layout,name,types,names=(c[0],c[1],c[2],c[3])
    text=mirror(layout,name,types,names)
    pt=types+[0]*(6-len(types)); pn=list(names)+['']*(6-len(names))
    emit("        {")
    emit(f"            {layout}, {cq(name)}, {len(types)}, {{ {', '.join(str(x) for x in pt)} }}, "
         f"{{ {', '.join(cq(x) for x in pn)} }}, {len(text)}, {sum(ord(ch) for ch in text)}, {fnv(text)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round242Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round242Vectors.h")
