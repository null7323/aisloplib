#!/usr/bin/env python3
"""第 177 批 oracle：蓄水池抽样 / 一致性哈希 / Rendezvous / TTL 缓存 / MinHash / HLL。"""
import random
random.seed(1772026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round177_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 蓄水池抽样（确定性 LCG，k=3）
emit("    // 蓄水池抽样")
emit("    struct RsvNOp { int kind; int value; int expected; };")
emit("    struct RsvNCase { int reservoirSize; long long seed; int opCount; RsvNOp ops[24]; };")
emit("    inline constexpr RsvNCase RsvNCases[] = {")

def reservoir(stream, k, seed):
    # 确定性 LCG 与 C++ 侧一致
    state=[seed]
    def next_rand():
        state[0]=(state[0]*6364136223846793005+1442695040888963407)&((1<<64)-1)
        return (state[0]>>33)
    res=[]
    for i,v in enumerate(stream):
        if len(res)<k:
            res.append(v)
        else:
            j=next_rand()%(i+1)
            if j<k: res[j]=v
    return res

for case_i in range(2):
    stream=[random.randint(1,100) for _ in range(20)]
    sample=reservoir(stream,3,1772026+case_i)
    ops=[]
    for v in stream:
        ops.append((0,v,0))
    # 最后期望：抽样结果（用 kind=1 触发汇总，返回值之和）
    ops.append((1,0,sum(sample)))
    emit("        {")
    emit(f"            3, {1772026+case_i}LL, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 2) 一致性哈希环：查找键归属节点
emit("    // 一致性哈希")
emit("    struct ChRVCase { int nodeCount; int vnodeCount; int keyCount; int keys[8]; int expected[8]; };")
emit("    inline constexpr ChRVCase ChRVCases[] = {")
def chash_owner(key, nodes, vnodes):
    # 环形：每个节点 vnodes 个虚拟点，位置 = hash(node*1000+v)
    ring=[]
    for n in nodes:
        for v in range(vnodes):
            ring.append((hash((n*1000+v)*2654435761 & 0xffffffff) % 360, n))
    ring.sort()
    h=hash(key*2654435761 & 0xffffffff) % 360
    for pos,n in ring:
        if h<=pos: return n
    return ring[0][1]
# 用简单确定性哈希（与 C++ 侧一致）
def h32(x):
    x=(x*2654435761)&0xFFFFFFFF
    x^=x>>16
    return x
def owner(key,nodes,vnodes):
    ring=[]
    for n in nodes:
        for v in range(vnodes):
            ring.append((h32(n*1000+v)%360,n))
    ring.sort(key=lambda x:(x[0],x[1]))
    h=h32(key)%360
    for pos,n in ring:
        if h<=pos: return n
    return ring[0][1]
for case_i in range(2):
    nodes=[1,2,3]
    keys=[10,20,30,40,50]
    exp=[owner(k,nodes,50) for k in keys]
    emit("        {")
    emit(f"            3, 50, {len(keys)}, {{ {', '.join(str(k) for k in keys)}, 0,0,0 }}, {{ {', '.join(str(e) for e in exp)}, 0,0,0 }}")
    emit("        },")
emit("    };")
emit("")

# 3) Rendezvous 哈希
emit("    // Rendezvous 哈希")
emit("    struct RvHVCase { int nodeCount; int keyCount; int keys[8]; int expected[8]; };")
emit("    inline constexpr RvHVCase RvHVCases[] = {")
def rendezvous(key,nodes):
    best=None;bestw=-1
    for n in nodes:
        w=h32((key<<8)^n)
        if w>bestw: bestw=w; best=n
    return best
for _ in range(2):
    nodes=[1,2,3]
    keys=[7,14,21,28]
    exp=[rendezvous(k,nodes) for k in keys]
    emit("        {")
    emit(f"            3, {len(keys)}, {{ {', '.join(str(k) for k in keys)}, 0,0,0,0 }}, {{ {', '.join(str(e) for e in exp)}, 0,0,0,0 }}")
    emit("        },")
emit("    };")
emit("")

# 4) TTL 缓存（LRU + 过期）
emit("    // TTL LRU 缓存")
emit("    struct TcNOp { int kind; int key; int value; int time; int expected; };")
emit("    struct TcNCase { int capacity; int ttl; int opCount; TcNOp ops[20]; };")
emit("    inline constexpr TcNCase TcNCases[] = {")
for _ in range(2):
    cap=2; ttl=5
    store={}  # key -> (value, expire)
    ops=[]
    for _ in range(16):
        r=random.random()
        k=random.randint(1,5)
        t=random.randint(0,20)
        if r<0.4:
            ops.append((0,k,random.randint(1,100),t,0))
            store[k]=(ops[-1][2],t+ttl)
            if len(store)>cap:
                oldest=min(store.items(),key=lambda x:x[1][1])
                del store[oldest[0]]
        else:
            hit=-1
            if k in store and store[k][1]>t: hit=store[k][0]
            ops.append((1,k,0,t,hit))
    emit("        {")
    emit(f"            {cap}, {ttl}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 5) MinHash：Jaccard 估计（精确值，因确定性哈希）
emit("    // MinHash Jaccard")
emit("    struct MhVCase { int setASize; int setBSize; int setA[8]; int setB[8]; int exactIntersection; };")
emit("    inline constexpr MhVCase MhVCases[] = {")
for _ in range(2):
    A=set(random.sample(range(1,20),5))
    B=set(random.sample(range(1,20),5))
    inter=len(A&B)
    al=list(A)+[0]*(8-len(A)); bl=list(B)+[0]*(8-len(B))
    emit("        {")
    emit(f"            {len(A)}, {len(B)}, {{ {', '.join(str(x) for x in al)} }}, {{ {', '.join(str(x) for x in bl)} }}, {inter}")
    emit("        },")
emit("    };")
emit("")

# 6) HyperLogLog（小基数精确计数，用寄存器最大值估计）
emit("    // HyperLogLog 估计")
emit("    struct HllVCase { int count; int values[16]; int registerBits; int expectedEstimate; };")
emit("    inline constexpr HllVCase HllVCases[] = {")
def hll(vals, bits):
    m=1<<bits
    regs=[0]*m
    for v in vals:
        h=h32(v)
        idx=h&(m-1)
        w=h>>bits
        rank=0
        if w==0: rank=64-bits
        else:
            while not (w&1):
                rank+=1; w>>=1
            rank+=1
        regs[idx]=max(regs[idx],rank)
    # 简化估计：线性计数（小范围）
    Z=sum(2.0**(-r) for r in regs)
    alpha=0.7213/(1+1.079/m)
    E=alpha*m*m/Z
    return int(round(E))
for _ in range(2):
    vals=[random.randint(1,1000) for _ in range(12)]
    est=hll(vals,4)
    emit("        {")
    emit(f"            {len(vals)}, {{ {', '.join(str(v) for v in vals)}, 0,0,0,0 }}, 4, {est}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round177Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round177Vectors.h")
