#!/usr/bin/env python3
"""第 257 轮 oracle：按 GPU 布局生成 HLSL/GLSL/WGSL 结构体（显式 padding + 类型映射）。"""
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('\\','\\\\').replace('"','\\"')+'"'
emit("// 由 tools/round257_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Sb257Case { int language; int layout; const char* name; int count; int types[6];")
emit("                       const char* names[6]; int length; int checksum; long long hash; };")
emit("    inline constexpr Sb257Case Sb257Cases[] = {")

SIZE=[4,4,4,4,8,12,16,48,64]
ALIGN=[4,4,4,4,8,16,16,16,16]
HL=['float','int','uint','uint','float2','float3','float4','float3x3','float4x4']
GL=['float','int','uint','uint','vec2','vec3','vec4','mat3','mat4']
WG=['f32','i32','u32','u32','vec2<f32>','vec3<f32>','vec4<f32>','mat3x3<f32>','mat4x4<f32>']
def roundup(v,a): return (v+a-1)//a*a if a else v
def fnv(t):
    h=14695981039346656037
    for ch in t: h=((h^ord(ch))*1099511628211)&((1<<64)-1)
    return h&0xFFFFFFFF

def generate(lang,layout,name,types,names):
    lines=[]
    if lang==0: lines.append('cbuffer %s'%name)
    elif lang==1: lines.append('layout(%s) uniform %s'%('std140' if layout==0 else 'std430',name))
    else: lines.append('struct %s {'%name)
    if lang!=2: lines.append('{')
    cur=0; pad=0
    for t,n in zip(types,names):
        al=ALIGN[t]; off=roundup(cur,al)
        if off>cur:
            count=(off-cur)//4
            lines.append(('  float _pad%d[%d];' if lang!=2 else '  _pad%d: array<f32, %d>,')%(pad,count))
            pad+=1
        if lang==2:
            lines.append('  %s: %s,'%(n,WG[t]))
        else:
            lines.append('  %s %s;'%((HL if lang==0 else GL)[t],n))
        cur=off+SIZE[t]
    total=roundup(cur,16 if layout==0 else max([1]+[ALIGN[t] for t in types]))
    if total>cur:
        count=(total-cur)//4
        lines.append(('  float _padEnd[%d];' if lang!=2 else '  _padEnd: array<f32, %d>,')%count)
    lines.append('};')
    return '\n'.join(lines)+'\n'

CASES=[
 (0,0,'Frame',[0,5],[ 'exposure','origin' ]),
 (1,1,'Block',[1,2,4],[ 'count','seed','uv' ]),
 (2,2,'Params',[0,5,7,6],[ 'exposure','origin','viewProj','color' ]),
 (0,0,'Empty',[],[]),
 (1,0,'Padded',[0,6],[ 'x','color' ]),
]
for lang,layout,name,types,names in CASES:
    text=generate(lang,layout,name,types,names)
    pt=types+[0]*(6-len(types)); pn=list(names)+['']*(6-len(names))
    emit("        {")
    emit(f"            {lang}, {layout}, {cq(name)}, {len(types)}, {{ {', '.join(map(str,pt))} }}, "
         f"{{ {', '.join(cq(x) for x in pn)} }}, {len(text)}, {sum(ord(c) for c in text)}, {fnv(text)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round257Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round257Vectors.h")
