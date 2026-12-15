#!/usr/bin/env python3
"""第 160 轮 oracle：MortonCode / BallTree / DinicMaxFlow / RollbackUnionFind。"""
import random

random.seed(1602026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round160_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) MortonCode：2D/3D 交织（分别 16 位坐标 -> 32/48 位 Morton）
#    kind: 0=encode2(x,y) 1=decode2x 2=decode2y 3=encode3(x,y,z)
# ---------------------------------------------------------------------------
emit("    // Morton 编码（2D/3D）")
emit("    struct ZorderOp { int kind; unsigned int a; unsigned int b; unsigned int c; unsigned long long expected; };")
emit("    struct ZorderCase { int opCount; ZorderOp ops[24]; };")
emit("    inline constexpr ZorderCase ZorderCases[] = {")

def spread16(v):
    r = 0
    for i in range(16):
        r |= ((v >> i) & 1) << (2 * i)
    return r

def spread16_3(v):
    r = 0
    for i in range(16):
        r |= ((v >> i) & 1) << (3 * i)
    return r

def compact32(v):
    r = 0
    for i in range(16):
        r |= ((v >> (2 * i)) & 1) << i
    return r

def morton2(x, y):
    return spread16(x) | (spread16(y) << 1)

for case_i in range(3):
    ops = []
    for _ in range(20):
        x = random.randrange(1 << 16)
        y = random.randrange(1 << 16)
        z = random.randrange(1 << 16)
        code = morton2(x, y)
        k = random.choice([0, 1, 2, 3])
        if k == 0:
            ops.append((k, x, y, 0, code))
        elif k == 1:
            ops.append((k, code, 0, 0, x))
        elif k == 2:
            ops.append((k, code, 0, 0, y))
        else:
            c3 = spread16_3(x) | (spread16_3(y) << 1) | (spread16_3(z) << 2)
            ops.append((k, x, y, z, c3))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %du, %du, %du, %dull }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) BallTree：一维度量树，构造后查询最近邻（真值：Python 暴力扫描）
#    kind: 0=insert(value) 1=nearest(query)->value
# ---------------------------------------------------------------------------
emit("    // Ball 树最近邻")
emit("    struct BtOp { int kind; int value; int expected; };")
emit("    struct BtCase { int opCount; BtOp ops[24]; };")
emit("    inline constexpr BtCase BtCases[] = {")

for case_i in range(4):
    values = []
    ops = []
    for _ in range(20):
        if random.random() < 0.6 or not values:
            v = random.randint(0, 200)
            values.append(v)
            ops.append((0, v, 0))
        else:
            q = random.randint(0, 200)
            best = min(values, key=lambda v: (abs(v - q), v))
            ops.append((1, q, best))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) Dinic 最大流：小规模网络，真值 Python Edmonds-Karp 暴力
#    kind: 0=addEdge(u,v,cap) 1=maxflow(s,t)
# ---------------------------------------------------------------------------
emit("    // Dinic 最大流")
emit("    struct DfOp { int kind; int a; int b; int c; int expected; };")
emit("    struct DfCase { int nodeCount; int opCount; DfOp ops[24]; };")
emit("    inline constexpr DfCase DfCases[] = {")

def edmonds_karp(n, edges, s, t):
    cap = [[0] * n for _ in range(n)]
    for u, v, c in edges:
        cap[u][v] += c
    flow = 0
    while True:
        parent = [-1] * n
        parent[s] = s
        queue = [s]
        while queue and parent[t] == -1:
            u = queue.pop(0)
            for v in range(n):
                if parent[v] == -1 and cap[u][v] > 0:
                    parent[v] = u
                    queue.append(v)
        if parent[t] == -1:
            break
        # 增广
        bottleneck = 1 << 60
        v = t
        while v != s:
            bottleneck = min(bottleneck, cap[parent[v]][v])
            v = parent[v]
        v = t
        while v != s:
            cap[parent[v]][v] -= bottleneck
            cap[v][parent[v]] += bottleneck
            v = parent[v]
        flow += bottleneck
    return flow

for case_i in range(4):
    n = random.randint(4, 6)
    edges = []
    ops = []
    s, t = 0, n - 1
    for _ in range(12):
        u = random.randrange(n)
        v = random.randrange(n)
        if u == v:
            continue
        c = random.randint(1, 10)
        edges.append((u, v, c))
        ops.append((0, u, v, c, 0))
    expected = edmonds_karp(n, edges, s, t)
    ops.append((1, s, t, 0, expected))
    emit("        {")
    emit(f"            {n}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) RollbackUnionFind：可回滚并查集
#    kind: 0=snapshot()->token 1=union(a,b)->bool 2=connected(a,b) 3=rollback(token)
# ---------------------------------------------------------------------------
emit("    // 可回滚并查集")
emit("    struct RuOp { int kind; int a; int b; int expected; };")
emit("    struct RuCase { int nodeCount; int opCount; RuOp ops[28]; };")
emit("    inline constexpr RuCase RuCases[] = {")

for case_i in range(3):
    n = 6
    parent = list(range(n))
    size = [1] * n
    stack = []
    tokens = []
    ops = []
    def find(x):
        while parent[x] != x:
            x = parent[x]
        return x
    for _ in range(24):
        r = random.random()
        if r < 0.2:
            token = len(stack)
            tokens.append(token)
            ops.append((0, token, 0, token))
        elif r < 0.55:
            a, b = random.randrange(n), random.randrange(n)
            ra, rb = find(a), find(b)
            if ra == rb:
                ops.append((1, a, b, 0))
            else:
                if size[ra] < size[rb]: ra, rb = rb, ra
                stack.append((rb, ra, size[ra]))
                parent[rb] = ra
                size[ra] += size[rb]
                ops.append((1, a, b, 1))
        elif r < 0.85:
            a, b = random.randrange(n), random.randrange(n)
            ops.append((2, a, b, 1 if find(a) == find(b) else 0))
        else:
            if tokens:
                token = tokens.pop()
                while len(stack) > token:
                    rb, ra, old_size = stack.pop()
                    parent[rb] = rb
                    size[ra] = old_size
                ops.append((3, token, 0, 0))
    emit("        {")
    emit(f"            {n}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round160Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round160Vectors.h")
