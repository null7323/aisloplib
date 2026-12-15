#!/usr/bin/env python3
"""第 208 轮 oracle：Trie / 并查集 / 时间戳 KV / 随机集合 / 有序集合。"""
import random
random.seed(2082026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round208_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) Trie：插入/查找/前缀计数
emit("    // Trie")
emit("    struct TrieNOp { int kind; const char* key; int expected; };")
emit("    struct TrieVCase { int opCount; TrieNOp ops[18]; };")
emit("    inline constexpr TrieVCase TrieVCases[] = {")
for _ in range(2):
    words=set(); ops=[]
    for _ in range(14):
        r=random.random(); w=random.choice(["app","apple","banana","bat","car","cat"])
        if r<0.55: words.add(w); ops.append((0,w,0))
        elif r<0.8: ops.append((1,w,1 if w in words else 0))
        else:
            cnt=sum(1 for x in words if x.startswith(w))
            ops.append((2,w,cnt))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, ' % o[0] + cq(o[1]) + ', %d }' % o[2] for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 2) 并查集：union/find/连通分量数
emit("    // 并查集")
emit("    struct DsuNOp { int kind; int a; int b; int expected; };")
emit("    struct DsuVCase { int count; int opCount; DsuNOp ops[16]; };")
emit("    inline constexpr DsuVCase DsuVCases[] = {")
for _ in range(2):
    n=6; parent=list(range(n)); comps=n
    def find(x):
        while parent[x]!=x: parent[x]=parent[parent[x]]; x=parent[x]
        return x
    ops=[]
    for _ in range(14):
        r=random.random(); a=random.randrange(n); b=random.randrange(n)
        if r<0.55:
            ra,rb=find(a),find(b)
            if ra!=rb: parent[ra]=rb; comps-=1
            ops.append((0,a,b,0))
        elif r<0.85:
            ops.append((1,a,b,1 if find(a)==find(b) else 0))
        else:
            ops.append((2,0,0,comps))
    emit("        {")
    emit(f"            {n}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 3) 时间戳 KV：put(key,val,t), get(key,t) 返回当时值或 -1
emit("    // 时间戳 KV")
emit("    struct TkNOp { int kind; int key; int value; int time; int expected; };")
emit("    struct TkVCase { int opCount; TkNOp ops[16]; };")
emit("    inline constexpr TkVCase TkVCases[] = {")
for _ in range(2):
    store={}; ops=[]
    for _ in range(12):
        r=random.random(); k=random.randint(1,4); t=random.randint(0,10)
        if r<0.6:
            v=random.randint(1,50)
            hist=store.setdefault(k,[])
            hist.append((t,v))
            ops.append((0,k,v,t,0))
        else:
            got=-1
            if k in store:
                for ts,val in reversed(store[k]):
                    if ts<=t: got=val; break
            ops.append((1,k,0,t,got))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 4) 随机集合：insert/remove/contains/getRandom（用确定性 LCG 替代随机）
emit("    // 随机集合")
emit("    struct RsNOp { int kind; int value; int expected; };")
emit("    struct RandSetVCase { long long seed; int opCount; RsNOp ops[14]; };")
emit("    inline constexpr RandSetVCase RandSetVCases[] = {")
def random_set(ops,seed):
    s=set(); vals=[]; state=seed; results=[]
    for kind,v,_ in ops:
        if kind==0:
            if v not in s: s.add(v); vals.append(v)
        elif kind==1:
            if v in s:
                s.remove(v); vals.remove(v)
        else:
            if not vals: results.append(-1); continue
            state=(state*6364136223846793005+1442695040888963407)&((1<<64)-1)
            idx=(state>>33)%len(vals)
            results.append(vals[idx])
    return results
for seed in [2082026, 2082027]:
    ops=[]
    for _ in range(12):
        r=random.random(); v=random.randint(1,20)
        ops.append((0,v,0) if r<0.6 else ((1,v,0) if r<0.85 else (2,0,0)))
    res=random_set(ops,seed)
    ops=[(a,b,c if i<len(res) else 0) for i,(a,b,c) in enumerate(ops)]
    # 用 expected 存 getRandom 结果，其余操作 expected 为 0
    outops=[]
    ri=0
    for kind,v,_ in ops:
        exp=0
        if kind==2: exp=res[ri] if ri<len(res) else -1; ri+=1
        outops.append((kind,v,exp))
    emit("        {")
    emit(f"            {seed}LL, {len(outops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in outops)} }}")
    emit("        },")
emit("    };")
emit("")

# 5) 有序集合（SortedSet）：add/contains/lowerBound/size
emit("    // 有序集合")
emit("    struct SsNOp { int kind; int value; int expected; };")
emit("    struct SortedVCase { int opCount; SsNOp ops[16]; };")
emit("    inline constexpr SortedVCase SortedVCases[] = {")
for _ in range(2):
    s=set(); ops=[]
    for _ in range(14):
        r=random.random(); v=random.randint(0,30)
        if r<0.55: s.add(v); ops.append((0,v,0))
        elif r<0.8: ops.append((1,v,1 if v in s else 0))
        else:
            lb=min([x for x in s if x>=v],default=-1)
            ops.append((2,v,lb))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round208Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round208Vectors.h")
