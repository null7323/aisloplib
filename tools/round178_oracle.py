#!/usr/bin/env python3
"""第 178 批 oracle：AVL / B 树 / Rope / PieceTable / LSM MemTable / 分形树。"""
import random
random.seed(1782026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round178_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) AVL
emit("    // AVL 树")
emit("    struct AvlNOp { int kind; int key; int expected; };")
emit("    struct AvlNCase { int opCount; AvlNOp ops[28]; };")
emit("    inline constexpr AvlNCase AvlNCases[] = {")
for _ in range(3):
    keys=set(); ops=[]
    for _ in range(24):
        r=random.random(); k=random.randint(0,60)
        if r<0.55: keys.add(k); ops.append((0,k,0))
        elif r<0.8: ops.append((1,k,1 if k in keys else 0))
        elif r<0.92:
            removed=1 if k in keys else 0
            keys.discard(k); ops.append((2,k,removed))
        else: ops.append((3,0,len(keys)))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 2) B 树（阶 4）：插入/查找/有序遍历校验
emit("    // B 树")
emit("    struct BtNOp { int kind; int key; int expected; };")
emit("    struct BtNCase { int order; int opCount; BtNOp ops[24]; };")
emit("    inline constexpr BtNCase BtNCases[] = {")
for _ in range(2):
    keys=set(); ops=[]
    for _ in range(20):
        r=random.random(); k=random.randint(0,50)
        if r<0.6: keys.add(k); ops.append((0,k,0))
        elif r<0.85: ops.append((1,k,1 if k in keys else 0))
        else: ops.append((2,0,len(keys)))
    emit("        {")
    emit(f"            4, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 3) Rope：字符串拼接/索引/子串
emit("    // Rope 文本")
emit("    struct RopeNOp { int kind; const char* text; int index; int expected; };")
emit("    struct RopeNCase { int opCount; RopeNOp ops[16]; };")
emit("    inline constexpr RopeNCase RopeNCases[] = {")
for _ in range(2):
    rope=""; ops=[]
    for _ in range(12):
        r=random.random()
        if r<0.6:
            s=random.choice(["abc","de","fgh","ij"])
            rope+=s; ops.append((0,s,0,0))
        elif r<0.85:
            if rope:
                i=random.randrange(len(rope))
                ops.append((1,"",i,ord(rope[i])))
            else: ops.append((1,"",0,-1))
        else:
            ops.append((2,"",0,len(rope)))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, ' % o[0] + cq(o[1]) + ', %d, %d }' % (o[2],o[3]) for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 4) PieceTable：原始文本 + 追加缓冲，插入/删除后取文本哈希
emit("    // Piece Table")
emit("    struct PtNOp { int kind; int pos; const char* text; int expected; };")
emit("    struct PtNCase { const char* original; int opCount; PtNOp ops[14]; };")
emit("    inline constexpr PtNCase PtNCases[] = {")
for _ in range(2):
    orig="hello world"
    text=list(orig); ops=[]
    for _ in range(10):
        r=random.random()
        if r<0.5:
            p=random.randint(0,len(text))
            ins=random.choice(["X","YZ","Q"])
            text[p:p]=list(ins); ops.append((0,p,ins,0))
        elif r<0.8 and text:
            p=random.randrange(len(text))
            del text[p]; ops.append((1,p,"",0))
        else:
            ops.append((2,0,"",sum(ord(c) for c in text)))
    emit("        {")
    emit(f"            {cq(orig)}, {len(ops)}, {{ {', '.join('{ %d, %d, ' % (o[0],o[1]) + cq(o[2]) + ', %d }' % o[3] for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 5) LSM MemTable：有序跳表式内存表，插入/查找/范围计数
emit("    // LSM MemTable")
emit("    struct MtNOp { int kind; int key; int expected; };")
emit("    struct MtNCase { int opCount; MtNOp ops[22]; };")
emit("    inline constexpr MtNCase MtNCases[] = {")
for _ in range(2):
    table={}; ops=[]
    for _ in range(18):
        r=random.random(); k=random.randint(0,40)
        if r<0.6: table[k]=1; ops.append((0,k,0))
        elif r<0.85: ops.append((1,k,1 if k in table else 0))
        else:
            # 范围计数：[0, k]
            cnt=sum(1 for x in table if x<=k)
            ops.append((2,k,cnt))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 6) 分形树索引：多层有序数组（插入/查询/层数）
emit("    // 分形树索引")
emit("    struct FtNOp { int kind; int key; int expected; };")
emit("    struct FtNCase { int fanout; int opCount; FtNOp ops[22]; };")
emit("    inline constexpr FtNCase FtNCases[] = {")
for _ in range(2):
    values=[]; ops=[]
    for _ in range(18):
        r=random.random(); k=random.randint(0,50)
        if r<0.65:
            if k not in values: values.append(k)
            ops.append((0,k,0))
        elif r<0.9: ops.append((1,k,1 if k in values else 0))
        else: ops.append((2,0,len(values)))
    emit("        {")
    emit(f"            4, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round178Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round178Vectors.h")
