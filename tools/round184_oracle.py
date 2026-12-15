#!/usr/bin/env python3
"""第 184 批 oracle：CRC16 / Adler32 / Luhn / Damm / FNV-1a / Murmur3 / SipHash / xxHash。"""
import random, zlib
random.seed(1842026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round184_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

DATA=[b"", b"a", b"hello", b"123456789", b"The quick brown fox"]

# 1) CRC16-CCITT
emit("    // CRC16-CCITT")
emit("    struct Crc16VCase { int length; unsigned char data[20]; unsigned short expected; };")
emit("    inline constexpr Crc16VCase Crc16VCases[] = {")
def crc16(data):
    crc=0xFFFF
    for b in data:
        crc^=b<<8
        for _ in range(8):
            crc=((crc<<1)^0x1021)&0xFFFF if crc&0x8000 else (crc<<1)&0xFFFF
    return crc
for d in DATA:
    padded=list(d)+[0]*(20-len(d))
    emit("        {")
    emit(f"            {len(d)}, {{ {', '.join(str(b) for b in padded)} }}, {crc16(d)}")
    emit("        },")
emit("    };")
emit("")

# 2) Adler32
emit("    // Adler-32")
emit("    struct AdlVCase { int length; unsigned char data[20]; unsigned int expected; };")
emit("    inline constexpr AdlVCase AdlVCases[] = {")
for d in DATA:
    padded=list(d)+[0]*(20-len(d))
    emit("        {")
    emit(f"            {len(d)}, {{ {', '.join(str(b) for b in padded)} }}, {zlib.adler32(d)&0xFFFFFFFF}u")
    emit("        },")
emit("    };")
emit("")

# 3) Luhn 校验
emit("    // Luhn 校验")
emit("    struct LuhnVCase { const char* digits; int valid; };")
emit("    inline constexpr LuhnVCase LuhnVCases[] = {")
def luhn(s):
    total=0; alt=False
    for ch in reversed(s):
        d=int(ch)
        if alt:
            d*=2
            if d>9: d-=9
        total+=d; alt=not alt
    return 1 if total%10==0 else 0
for s in ["4539578763621486","79927398713","79927398710","0","1234567812345670"]:
    emit("        {")
    emit(f"            {cq(s)}, {luhn(s)}")
    emit("        },")
emit("    };")
emit("")

# 4) Damm 校验
emit("    // Damm 校验")
emit("    struct DammVCase { const char* digits; int valid; };")
emit("    inline constexpr DammVCase DammVCases[] = {")
DM=[[0,3,1,7,5,9,8,6,4,2],[7,0,9,2,1,5,4,8,6,3],[4,2,0,6,8,7,1,3,5,9],
    [1,7,5,0,9,8,3,4,2,6],[6,1,2,3,0,4,5,9,7,8],[3,6,7,4,2,0,9,5,8,1],
    [5,8,6,9,7,2,0,1,3,4],[8,9,4,5,3,6,2,0,1,7],[9,4,3,8,6,1,7,2,0,5],
    [2,5,8,1,4,3,6,7,9,0]]
def damm(s):
    interim=0
    for ch in s: interim=DM[interim][int(ch)]
    return 1 if interim==0 else 0
# 生成有效码：前 n-1 位任意，最后一位补校验
def damm_full(prefix):
    interim=0
    for ch in prefix: interim=DM[interim][int(ch)]
    for c in range(10):
        if DM[interim][c]==0: return prefix+str(c)
    return prefix+"0"
for s in [damm_full("572"), damm_full("1234"), "5724" if not damm("5724") else damm_full("572")]:
    emit("        {")
    emit(f"            {cq(s)}, {damm(s)}")
    emit("        },")
emit("    };")
emit("")

# 5) FNV-1a 32
emit("    // FNV-1a 32")
emit("    struct FnvVCase { int length; unsigned char data[20]; unsigned int expected; };")
emit("    inline constexpr FnvVCase FnvVCases[] = {")
def fnv1a(data):
    h=0x811C9DC5
    for b in data:
        h^=b; h=(h*0x01000193)&0xFFFFFFFF
    return h
for d in DATA:
    padded=list(d)+[0]*(20-len(d))
    emit("        {")
    emit(f"            {len(d)}, {{ {', '.join(str(b) for b in padded)} }}, {fnv1a(d)}u")
    emit("        },")
emit("    };")
emit("")

# 6) MurmurHash3 x86_32（seed=0）
emit("    // MurmurHash3 x86_32")
emit("    struct MmrVCase { int length; unsigned char data[20]; unsigned int seed; unsigned int expected; };")
emit("    inline constexpr MmrVCase MmrVCases[] = {")
def murmur3_32(data, seed=0):
    c1=0xcc9e2d51; c2=0x1b873593
    h=seed & 0xFFFFFFFF
    n=len(data)//4*4
    for i in range(0,n,4):
        k=int.from_bytes(data[i:i+4],'little')
        k=(k*c1)&0xFFFFFFFF; k=((k<<15)|(k>>17))&0xFFFFFFFF; k=(k*c2)&0xFFFFFFFF
        h^=k; h=((h<<13)|(h>>19))&0xFFFFFFFF; h=(h*5+0xe6546b64)&0xFFFFFFFF
    tail=data[n:]
    k=0
    if len(tail)>=3: k^=tail[2]<<16
    if len(tail)>=2: k^=tail[1]<<8
    if len(tail)>=1:
        k^=tail[0]
        k=(k*c1)&0xFFFFFFFF; k=((k<<15)|(k>>17))&0xFFFFFFFF; k=(k*c2)&0xFFFFFFFF; h^=k
    h^=len(data)
    h^=h>>16; h=(h*0x85ebca6b)&0xFFFFFFFF; h^=h>>13; h=(h*0xc2b2ae35)&0xFFFFFFFF; h^=h>>16
    return h
for d in DATA:
    padded=list(d)+[0]*(20-len(d))
    emit("        {")
    emit(f"            {len(d)}, {{ {', '.join(str(b) for b in padded)} }}, 0, {murmur3_32(d)}u")
    emit("        },")
emit("    };")
emit("")

# 7) SipHash-2-4（简化为 32 位输出？用标准 64 位）
emit("    // SipHash-2-4")
emit("    struct SipVCase { int length; unsigned char data[20]; unsigned long long expected; };")
emit("    inline constexpr SipVCase SipVCases[] = {")
M=(1<<64)-1
def rotl(x,b): return ((x<<b)|(x>>(64-b)))&M
def sipround(v):
    v[0]=(v[0]+v[1])&M; v[1]=rotl(v[1],13); v[1]^=v[0]; v[0]=rotl(v[0],32)
    v[2]=(v[2]+v[3])&M; v[3]=rotl(v[3],16); v[3]^=v[2]
    v[0]=(v[0]+v[3])&M; v[3]=rotl(v[3],21); v[3]^=v[0]
    v[2]=(v[2]+v[1])&M; v[1]=rotl(v[1],17); v[1]^=v[2]; v[2]=rotl(v[2],32)
def siphash24(data,k0=0,k1=0):
    v=[k0^0x736f6d6570736575,k1^0x646f72616e646f6d,k0^0x6c7967656e657261,k1^0x7465646279746573]
    n=len(data)//8*8
    for i in range(0,n,8):
        m=int.from_bytes(data[i:i+8],'little')
        v[3]^=m; sipround(v); sipround(v); v[0]^=m
    tail=data[n:]
    b=((len(data)&0xFF)<<56) | int.from_bytes(tail+b'\x00'*(8-len(tail)),'little') if tail else ((len(data)&0xFF)<<56)
    v[3]^=b; sipround(v); sipround(v); v[0]^=b
    v[2]^=0xFF
    sipround(v); sipround(v); sipround(v); sipround(v)
    return (v[0]^v[1]^v[2]^v[3])&M
for d in DATA:
    padded=list(d)+[0]*(20-len(d))
    emit("        {")
    emit(f"            {len(d)}, {{ {', '.join(str(b) for b in padded)} }}, {siphash24(d)}ull")
    emit("        },")
emit("    };")
emit("")

# 8) xxHash32（seed=0）
emit("    // xxHash32")
emit("    struct XxVCase { int length; unsigned char data[20]; unsigned int expected; };")
emit("    inline constexpr XxVCase XxVCases[] = {")
P1=0x9E3779B1; P2=0x85EBCA77; P3=0xC2B2AE3D; P4=0x27D4EB2F; P5=0x165667B1
def rotl32(x,b): return ((x<<b)|(x>>(32-b)))&0xFFFFFFFF
def xxh32(data,seed=0):
    n=len(data); i=0
    if n>=16:
        v1=(seed+P1+P2)&0xFFFFFFFF; v2=(seed+P2)&0xFFFFFFFF
        v3=seed&0xFFFFFFFF; v4=(seed-P1)&0xFFFFFFFF
        while i<=n-16:
            for idx,v in enumerate([v1,v2,v3,v4]):
                lane=int.from_bytes(data[i+idx*4:i+idx*4+4],'little')
                v=(v+lane*P2)&0xFFFFFFFF; v=rotl32(v,13); v=(v*P1)&0xFFFFFFFF
                if idx==0: v1=v
                elif idx==1: v2=v
                elif idx==2: v3=v
                else: v4=v
            i+=16
        h=(rotl32(v1,1)+rotl32(v2,7)+rotl32(v3,12)+rotl32(v4,18))&0xFFFFFFFF
    else:
        h=(seed+P5)&0xFFFFFFFF
    h=(h+n)&0xFFFFFFFF
    while i<=n-4:
        lane=int.from_bytes(data[i:i+4],'little')
        h=(h+lane*P3)&0xFFFFFFFF; h=rotl32(h,17); h=(h*P4)&0xFFFFFFFF; i+=4
    while i<n:
        h=(h+data[i]*P5)&0xFFFFFFFF; h=rotl32(h,11); h=(h*P1)&0xFFFFFFFF; i+=1
    h^=h>>15; h=(h*P2)&0xFFFFFFFF; h^=h>>13; h=(h*P3)&0xFFFFFFFF; h^=h>>16
    return h
for d in DATA:
    padded=list(d)+[0]*(20-len(d))
    emit("        {")
    emit(f"            {len(d)}, {{ {', '.join(str(b) for b in padded)} }}, {xxh32(d)}u")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round184Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round184Vectors.h")
