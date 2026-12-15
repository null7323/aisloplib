#!/usr/bin/env python3
"""第 231 轮 oracle：计算着色器生成（HLSL / GLSL / WGSL，含边界保护与绑定声明）。"""
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('\\','\\\\').replace('"','\\"')+'"'
emit("// 由 tools/round231_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct CgCase { int language; const char* name; int gx; int gy; int gz;")
emit("                    int lx; int ly; int lz; int bindings; int bounds;")
emit("                    int length; int checksum; int lineCount; long long hash; };")
emit("    inline constexpr CgCase CgCases[] = {")

def hash32(text):
    h=14695981039346656037
    for ch in text:
        h=(h^ord(ch))*1099511628211 & ((1<<64)-1)
    return h & 0xFFFFFFFF

def generate(lang,name,g,local,bindings,bounds):
    gx,gy,gz=g; lx,ly,lz=local
    lines=[]
    if lang==0:  # HLSL
        lines.append('[numthreads(%d, %d, %d)]'%(lx,ly,lz))
        for i in range(bindings): lines.append('// slot %d: StructuredBuffer'%i)
        lines.append('void %s(uint3 tid : SV_DispatchThreadID)'%name)
        lines.append('{')
        if bounds: lines.append('    if (tid.x >= %d || tid.y >= %d || tid.z >= %d) { return; }'%(gx,gy,gz))
        lines.append('}')
    elif lang==1:  # GLSL
        lines.append('#version 450')
        lines.append('layout(local_size_x = %d, local_size_y = %d, local_size_z = %d) in;'%(lx,ly,lz))
        for i in range(bindings): lines.append('layout(std430, binding = %d) buffer Slot%d { uint data%d[]; };'%(i,i,i))
        lines.append('void main()')
        lines.append('{')
        if bounds: lines.append('    if (gl_GlobalInvocationID.x >= %d || gl_GlobalInvocationID.y >= %d || gl_GlobalInvocationID.z >= %d) { return; }'%(gx,gy,gz))
        lines.append('}')
    else:  # WGSL
        lines.append('@compute @workgroup_size(%d, %d, %d)'%(lx,ly,lz))
        lines.append('fn %s(@builtin(global_invocation_id) tid: vec3<u32>) {'%name)
        if bounds: lines.append('    if (tid.x >= %du || tid.y >= %du || tid.z >= %du) { return; }'%(gx,gy,gz))
        lines.append('}')
    return '\n'.join(lines)+'\n'

CASES=[
 (0,'Clear',[1024,1,1],[64,1,1],0,1),
 (0,'Reduce',[256,256,1],[8,8,1],2,1),
 (0,'NoGuard',[10,10,10],[4,4,4],1,0),
 (1,'clear',[1024,1,1],[64,1,1],0,1),
 (1,'reduce',[64,64,1],[8,8,1],2,1),
 (2,'clear',[2048,1,1],[256,1,1],0,1),
 (2,'scan',[512,8,1],[64,1,1],3,0),
]
for lang,name,g,local,bindings,bounds in CASES:
    text=generate(lang,name,g,local,bindings,bounds)
    emit("        {")
    emit(f"            {lang}, {cq(name)}, {g[0]}, {g[1]}, {g[2]}, {local[0]}, {local[1]}, {local[2]}, "
         f"{bindings}, {bounds}, {len(text)}, {sum(ord(c) for c in text)}, {text.count(chr(10))}, {hash32(text)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round231Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round231Vectors.h")
