#!/usr/bin/env python3
"""第 195 轮 oracle：课程表 II / 单词接龙 / 岛屿数量 / 被围绕的区域。"""
import random
from collections import deque
random.seed(1952026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round195_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 课程表 II：拓扑排序长度（可行返回课程数，否则 -1）
emit("    // 课程表 II")
emit("    struct CsNCase { int n; int edgeCount; int from[16]; int to[16]; int expected; };")
emit("    inline constexpr CsNCase CsNCases[] = {")
def course_schedule(n, edges):
    adj=[[] for _ in range(n)]; indeg=[0]*n
    for u,v in edges: adj[u].append(v); indeg[v]+=1
    q=deque(i for i in range(n) if indeg[i]==0)
    count=0
    while q:
        u=q.popleft(); count+=1
        for v in adj[u]:
            indeg[v]-=1
            if indeg[v]==0: q.append(v)
    return count if count==n else -1
for _ in range(3):
    n=5; edges=[]
    for _ in range(6):
        u=random.randrange(n); v=random.randrange(n)
        if u!=v: edges.append((u,v))
    fr=[e[0] for e in edges]+[0]*(16-len(edges)); to=[e[1] for e in edges]+[0]*(16-len(edges))
    emit("        {")
    emit(f"            {n}, {len(edges)}, {{ {', '.join(str(x) for x in fr)} }}, {{ {', '.join(str(x) for x in to)} }}, {course_schedule(n,edges)}")
    emit("        },")
# 无环特例
emit("        { 4, 3, { 0, 1, 2, 0,0,0,0,0,0,0,0,0,0,0,0,0 }, { 1, 2, 3, 0,0,0,0,0,0,0,0,0,0,0,0,0 }, 4 },")
emit("    };")
emit("")

# 2) 单词接龙最短步数
emit("    // 单词接龙")
emit("    struct WlNCase { const char* begin; const char* end; int dictCount; const char* words[8]; int expected; };")
emit("    inline constexpr WlNCase WlNCases[] = {")
def word_ladder(begin, end, words):
    wordset=set(words)
    if end not in wordset: return -1
    q=deque([(begin,0)]); seen={begin}
    while q:
        w,d=q.popleft()
        if w==end: return d
        for i in range(len(w)):
            for ch in 'abcdefghijklmnopqrstuvwxyz':
                nxt=w[:i]+ch+w[i+1:]
                if nxt in wordset and nxt not in seen:
                    seen.add(nxt); q.append((nxt,d+1))
    return -1
CASES=[
 ("hit","cog",["hot","dot","dog","lot","log","cog"]),
 ("a","c",["a","b","c"]),
 ("hit","cog",["hot","dot","dog","lot","log"]),
]
for begin,end,words in CASES:
    padded=words+[""]*(8-len(words))
    emit("        {")
    emit(f"            {cq(begin)}, {cq(end)}, {len(words)}, {{ {', '.join(cq(w) for w in padded)} }}, {word_ladder(begin,end,words)}")
    emit("        },")
emit("    };")
emit("")

# 3) 岛屿数量
emit("    // 岛屿数量")
emit("    struct IsNCase { int rows; int cols; int cells[36]; int expected; };")
emit("    inline constexpr IsNCase IsNCases[] = {")
def islands(flat,rows,cols):
    grid=[flat[r*cols:(r+1)*cols] for r in range(rows)]
    seen=set(); count=0
    for r in range(rows):
        for c in range(cols):
            if grid[r][c] and (r,c) not in seen:
                count+=1; stack=[(r,c)]; seen.add((r,c))
                while stack:
                    x,y=stack.pop()
                    for dx,dy in [(1,0),(-1,0),(0,1),(0,-1)]:
                        nx,ny=x+dx,y+dy
                        if 0<=nx<rows and 0<=ny<cols and grid[nx][ny] and (nx,ny) not in seen:
                            seen.add((nx,ny)); stack.append((nx,ny))
    return count
G=[
 ([1,1,0,0,0, 1,1,0,0,0, 0,0,1,0,0, 0,0,0,1,1],4,5),
 ([1,0,1,0, 0,1,0,1, 1,0,1,0],3,4),
 ([0,0,0,0],1,4),
]
for grid,rows,cols in G:
    padded=grid+[0]*(36-len(grid))
    emit("        {")
    emit(f"            {rows}, {cols}, {{ {', '.join(str(v) for v in padded)} }}, {islands(grid,rows,cols)}")
    emit("        },")
emit("    };")
emit("")

# 4) 被围绕的区域：把不与边界相连的 O 变成 X（统计剩余 O 数）
emit("    // 被围绕的区域")
emit("    struct SrNCase { int rows; int cols; int cells[36]; int remainingO; };")
emit("    inline constexpr SrNCase SrNCases[] = {")
def surrounded(board,rows,cols):
    # 从边界 O 出发标记安全
    safe=set(); stack=[]
    for r in range(rows):
        for c in (0,cols-1):
            if board[r][c]=='O': stack.append((r,c)); safe.add((r,c))
    for c in range(cols):
        for r in (0,rows-1):
            if board[r][c]=='O': stack.append((r,c)); safe.add((r,c))
    while stack:
        x,y=stack.pop()
        for dx,dy in [(1,0),(-1,0),(0,1),(0,-1)]:
            nx,ny=x+dx,y+dy
            if 0<=nx<rows and 0<=ny<cols and board[nx][ny]=='O' and (nx,ny) not in safe:
                safe.add((nx,ny)); stack.append((nx,ny))
    rem=0
    for r in range(rows):
        for c in range(cols):
            if board[r][c]=='O' and (r,c) not in safe: rem+=1
    return rem
B=[
 ([list("XXXX"),list("XOOX"),list("XXOX"),list("XPXX")], 4, 4),
 ([list("OOO"),list("OOO"),list("OOO")], 3, 3),
 ([list("XOX"),list("OXO"),list("XOX")], 3, 3),
]
for board,rows,cols in B:
    flat=[1 if c=='O' else 0 for row in board for c in row]
    padded=flat+[0]*(36-len(flat))
    emit("        {")
    emit(f"            {rows}, {cols}, {{ {', '.join(str(v) for v in padded)} }}, {surrounded(board,rows,cols)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round195Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round195Vectors.h")
