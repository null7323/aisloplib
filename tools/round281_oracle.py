#!/usr/bin/env python3
"""第 281 轮 oracle：位压缩内核（LSB-first 打包/解包、popcount、rank）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round281_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Bp281Case { int bits; int count; unsigned int values[8]; unsigned char packed[8];")
emit("                       unsigned int unpacked[8]; int popcount; int rank[4]; int packedBytes; };")
emit("    inline constexpr Bp281Case Bp281Cases[] = {")

def pack(values,bits):
    out=bytearray()
    acc=0; used=0
    for v in values:
        acc |= (v & ((1<<bits)-1)) << used
        used += bits
        while used >= 8:
            out.append(acc & 0xFF); acc >>= 8; used -= 8
    if used > 0: out.append(acc & 0xFF)
    return out
def unpack(data,count,bits):
    res=[]
    for i in range(count):
        bit=i*bits; val=0
        for k in range(bits):
            b=bit+k; byte=b//8; off=b%8
            if byte<len(data) and (data[byte]>>off)&1: val |= 1<<k
        res.append(val)
    return res
def rank(data,bitindex):
    total=0
    for b in range(bitindex):
        byte=b//8; off=b%8
        if byte<len(data) and (data[byte]>>off)&1: total+=1
    return total

CASES=[
 (3,8,[0,1,2,3,4,5,6,7]),
 (5,8,[31,0,17,1,30,2,29,3]),
 (1,8,[1,0,1,1,0,0,1,0]),
 (8,8,[255,0,128,1,64,2,32,3]),
]
for bits,count,values in CASES:
    packed=pack(values,bits)
    un=unpack(packed,count,bits)
    pop=sum(bin(b).count('1') for b in packed)
    ranks=[rank(packed,i) for i in (0,3,9,count*bits)]
    pb=(count*bits+7)//8
    emit("        {")
    emit(f"            {bits}, {count},")
    emit(f"            {{ {', '.join(str(v)+'u' for v in values)} }},")
    emit(f"            {{ {', '.join(str(b)+'u' for b in (list(packed)+[0]*8)[:8])} }},")
    emit(f"            {{ {', '.join(str(v)+'u' for v in un)} }},")
    emit(f"            {pop}, {{ {', '.join(str(r) for r in ranks)} }}, {pb}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round281Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round281Vectors.h")
