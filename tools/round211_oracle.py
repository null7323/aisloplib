#!/usr/bin/env python3
"""第 211 轮 oracle：最短路径 BFS / 单词接龙 II 计数 / 岛屿周长 / 迷宫最短距离 / 路径最大最小值。"""
import random
from collections import deque
random.seed(2112026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round211_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 网格最短路径（0=通路，1=障碍），返回步数，-1 不可达
emit("    // 网格最短路径")
emit("    struct BfsVCase { int rows; int cols; int cells[20]; int expected; };")
emit("    inline constexpr BfsVCase BfsVCases[] = {")
def grid_bfs(grid,rows,cols):
    if grid[0] or grid[-1]: return -1
    q=deque([(0,0)]); dist=[[-1]*cols for _ in range(rows)]; dist[0][0]=0
    while q:
        x,y=q.popleft()
        if (x,y)==(rows-1,cols-1): return dist[x][y]
        for dx,dy in [(1,0),(-1,0),(0,1),(0,-1)]:
            nx,ny=x+dx,y+dy
            if 0<=nx<rows and 0<=ny<cols and grid[nx*cols+ny]==0 and dist[nx][ny]<0:
                dist[nx][ny]=dist[x][y]+1; q.append((nx,ny))
    return -1
for rows,cols in [(3,3),(2,2),(3,4)]:
    for walls in [[],[(0,1)],[(1,0),(1,1)]]:
        g=[0]*(rows*cols)
        for x,y in walls: g[x*cols+y]=1
        p=g+[0]*(20-len(g))
        emit("        {")
        emit(f"            {rows}, {cols}, {{ {', '.join(str(v) for v in p)} }}, {grid_bfs(g,rows,cols)}")
        emit("        },")
emit("    };")
emit("")

# 2) 岛屿周长
emit("    // 岛屿周长")
emit("    struct IpVCase { int rows; int cols; int cells[20]; int expected; };")
emit("    inline constexpr IpVCase IpVCases[] = {")
def island_perimeter(g,rows,cols):
    p=0
    for r in range(rows):
        for c in range(cols):
            if g[r*cols+c]==1:
                p+=4
                if r>0 and g[(r-1)*cols+c]==1: p-=2
                if c>0 and g[r*cols+c-1]==1: p-=2
    return p
for rows,cols in [(3,3),(1,1),(2,3)]:
    g=[random.randint(0,1) for _ in range(rows*cols)]
    p=g+[0]*(20-len(g))
    emit("        {")
    emit(f"            {rows}, {cols}, {{ {', '.join(str(v) for v in p)} }}, {island_perimeter(g,rows,cols)}")
    emit("        },")
emit("    };")
emit("")

# 3) 路径最大最小差值（Dijkstra 变体：最大化路径上的最小边）
emit("    // 最大化路径最小边")
emit("    struct WideVCase { int n; int edges[12][3]; int edgeCount; int start; int end; int expected; };")
emit("    inline constexpr WideVCase WideVCases[] = {")
import heapq
def widest_path(n,edges,s,t):
    adj=[[] for _ in range(n)]
    for u,v,w in edges: adj[u].append((v,w)); adj[v].append((u,w))
    best=[-1]*n; best[s]=1<<30
    pq=[(-best[s],s)]
    while pq:
        nb,u=heapq.heappop(pq); nb=-nb
        if nb<best[u]: continue
        for v,w in adj[u]:
            cand=min(nb,w)
            if cand>best[v]:
                best[v]=cand; heapq.heappush(pq,(-cand,v))
    return best[t]
for edges in [[[0,1,3],[1,2,2],[0,2,1]],[[0,1,5],[1,2,4]],[[0,1,1],[1,2,1]]]:
    pe=edges+[[0,0,0]]*(12-len(edges))
    emit("        {")
    emit(f"            3, {{ {', '.join('{ %d, %d, %d }' % tuple(e) for e in pe)} }}, {len(edges)}, 0, 2, {widest_path(3,edges,0,2)}")
    emit("        },")
emit("    };")
emit("")

# 4) 单词计数 Trie 前缀统计
emit("    // 单词前缀统计")
emit("    struct WordPrefVCase { int wordCount; const char* words[6]; const char* prefix; int expected; };")
emit("    inline constexpr WordPrefVCase WordPrefVCases[] = {")
for words,prefix in [(["apple","app","application","banana"],"app"),(["cat","car","cart"],"ca"),(["a","a"],"a")]:
    cnt=sum(1 for w in words if w.startswith(prefix))
    pw=words+[""]*(6-len(words))
    emit("        {")
    emit(f"            {len(words)}, {{ {', '.join(chr(34)+w+chr(34) for w in pw)} }}, {chr(34)}{prefix}{chr(34)}, {cnt}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round211Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round211Vectors.h")
