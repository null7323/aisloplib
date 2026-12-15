#!/usr/bin/env python3
"""第 176 批 oracle：Base32 / Base85 / Morse / Braille / ROT13 / 布谷鸟过滤器。"""
import random
random.seed(1762026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round176_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) Base32 (RFC4648)
emit("    // Base32 编码")
emit("    struct B32VCase { int byteCount; unsigned char bytes[12]; const char* encoded; };")
emit("    inline constexpr B32VCase B32VCases[] = {")
import base64
for data in [b'Hello', b'abc', b'\x00\x01\x02', b'foobar']:
    enc=base64.b32encode(data).decode()
    padded=list(data)+[0]*(12-len(data))
    emit("        {")
    emit(f"            {len(data)}, {{ {', '.join(str(b) for b in padded)} }}, {cq(enc)}")
    emit("        },")
emit("    };")
emit("")

# 2) Base85 (Ascii85 变体，这里用 Z85 风格简化：4字节->5字符)
emit("    // Base85 编码")
emit("    struct B85VCase { int byteCount; unsigned char bytes[12]; const char* encoded; };")
emit("    inline constexpr B85VCase B85VCases[] = {")
Z85="0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-:+=^!/*?&<>()[]{}@%$#"
def b85(data):
    # 按 4 字节分组；不足补 0 并记录
    res=""
    for i in range(0,len(data),4):
        chunk=data[i:i+4]
        pad=4-len(chunk)
        v=int.from_bytes(chunk+b'\x00'*pad,'big')
        chars=[]
        for _ in range(5):
            chars.append(Z85[v%85]); v//=85
        res+=''.join(reversed(chars))
    return res
def b85_decode(s):
    res=bytearray()
    for i in range(0,len(s),5):
        chunk=s[i:i+5]
        v=0
        for c in chunk: v=v*85+Z85.index(c)
        res+=v.to_bytes(4,'big')
    return bytes(res)
for data in [b'abcd', b'Hello!', b'\x00\x00\x00\x00']:
    enc=b85(data)
    padded=list(data)+[0]*(12-len(data))
    emit("        {")
    emit(f"            {len(data)}, {{ {', '.join(str(b) for b in padded)} }}, {cq(enc)}")
    emit("        },")
emit("    };")
emit("")

# 3) 摩尔斯电码
emit("    // 摩尔斯电码")
emit("    struct MorsVCase { const char* text; const char* encoded; };")
emit("    inline constexpr MorsVCase MorsVCases[] = {")
MORSE={'A':'.-','B':'-...','C':'-.-.','D':'-..','E':'.','F':'..-.','G':'--.','H':'....','I':'..','J':'.---','K':'-.-','L':'.-..','M':'--','N':'-.','O':'---','P':'.--.','Q':'--.-','R':'.-.','S':'...','T':'-','U':'..-','V':'...-','W':'.--','X':'-..-','Y':'-.--','Z':'--..','0':'-----','1':'.----','2':'..---','3':'...--','4':'....-','5':'.....','6':'-....','7':'--...','8':'---..','9':'----.'}
for text in ["SOS","HELLO","AB","123"]:
    enc=' '.join(MORSE[c] for c in text)
    emit("        {")
    emit(f"            {cq(text)}, {cq(enc)}")
    emit("        },")
emit("    };")
emit("")

# 4) 盲文点阵（Braille）：字母 a-z 映射到 6 点阵
emit("    // 盲文点阵")
emit("    struct BrlVCase { char letter; int dots; };")
emit("    inline constexpr BrlVCase BrlVCases[] = {")
# 标准英文一级盲文
BRAILLE={'a':0x01,'b':0x03,'c':0x09,'d':0x19,'e':0x11,'f':0x0B,'g':0x1B,'h':0x13,'i':0x0A,'j':0x1A,
         'k':0x05,'l':0x07,'m':0x0D,'n':0x1D,'o':0x15,'p':0x0F,'q':0x1F,'r':0x17,'s':0x0E,'t':0x1E,
         'u':0x25,'v':0x27,'w':0x3A,'x':0x2D,'y':0x3D,'z':0x35}
for ch in ['a','m','z','w']:
    emit("        {")
    emit(f"            '{ch}', {BRAILLE[ch]}")
    emit("        },")
emit("    };")
emit("")

# 5) ROT13 / 凯撒
emit("    // ROT13 与凯撒")
emit("    struct RotVCase { const char* input; int shift; const char* expected; };")
emit("    inline constexpr RotVCase RotVCases[] = {")
def caesar(s,shift):
    r=""
    for c in s:
        if 'a'<=c<='z': r+=chr((ord(c)-97+shift)%26+97)
        elif 'A'<=c<='Z': r+=chr((ord(c)-65+shift)%26+65)
        else: r+=c
    return r
for s,sh in [("hello",13),("Attack at dawn",13),("abc",3),("xyz",3)]:
    emit("        {")
    emit(f"            {cq(s)}, {sh}, {cq(caesar(s,sh))}")
    emit("        },")
emit("    };")
emit("")

# 6) 布谷鸟过滤器：插入/查找（4 槽桶，2 哈希，简单淘汰）
emit("    // 布谷鸟过滤器")
emit("    struct CfNOp { int kind; int value; int expected; };")
emit("    struct CfNCase { int bucketCount; int opCount; CfNOp ops[24]; };")
emit("    inline constexpr CfNCase CfNCases[] = {")
for _ in range(2):
    buckets=[[0,0,0,0] for _ in range(4)]  # 4 桶 x 4 槽，0 空
    inserted=set(); ops=[]
    def h1(v): return v%4
    def h2(v): return (v//4)%4
    for _ in range(20):
        r=random.random()
        v=random.randint(1,64)
        if r<0.55:
            ok=False
            if v in inserted: ok=True
            else:
                for h in (h1(v),h2(v)):
                    if 0 in buckets[h]:
                        buckets[h][buckets[h].index(0)]=v; inserted.add(v); ok=True; break
            ops.append((0,v,1 if ok else 0))
        else:
            got=1 if any(v in b for b in buckets) else 0
            ops.append((1,v,got))
    emit("        {")
    emit(f"            {len(buckets)}, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round176Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round176Vectors.h")
