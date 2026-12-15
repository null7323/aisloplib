#!/usr/bin/env python3
"""第 303 轮 oracle：二值连通域标记（两遍扫描 + 并查集）+ 分量统计。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round303_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Cc303Case { int width; int height; int eight; unsigned char mask[36];")
emit("                       unsigned int labels[36]; int components; unsigned int areas[6]; };")
emit("    inline constexpr Cc303Case Cc303Cases[] = {")

def label(mask,w,h,eight):
    labels=[0]*(w*h)
    parent=[0]
    def find(x):
        while parent[x]!=x:
            parent[x]=parent[parent[x]]
            x=parent[x]
        return x
    def union(a,b):
        ra,rb=find(a),find(b)
        if ra==rb: return
        if ra<rb: parent[rb]=ra
        else: parent[ra]=rb
    next_label=1
    for y in range(h):
        for x in range(w):
            if not mask[y*w+x]: continue
            neighbours=[]
            if x>0: neighbours.append(labels[y*w+x-1])
            if y>0: neighbours.append(labels[(y-1)*w+x])
            if eight:
                if x>0 and y>0: neighbours.append(labels[(y-1)*w+x-1])
                if x+1<w and y>0: neighbours.append(labels[(y-1)*w+x+1])
            neighbours=[n for n in neighbours if n]
            if not neighbours:
                labels[y*w+x]=next_label
                parent.append(next_label)
                next_label+=1
            else:
                m=min(neighbours)
                labels[y*w+x]=m
                for n in neighbours: union(m,n)
    for i in range(w*h):
        if labels[i]: labels[i]=find(labels[i])
    # 重新编号为出现顺序
    mapping={}
    nxt=1
    for i in range(w*h):
        v=labels[i]
        if v:
            if v not in mapping: mapping[v]=nxt;nxt+=1
            labels[i]=mapping[v]
    areas=[0]*(nxt-1)
    for i in range(w*h):
        if labels[i]: areas[labels[i]-1]+=1
    return labels,nxt-1,areas

CASES=[
 (6,6,0,[1,1,0,0,1,1, 1,1,0,0,1,0, 0,0,1,0,0,0, 0,0,1,1,0,0, 1,0,0,0,0,1, 1,0,0,0,0,0]),
 (6,6,1,[1,0,0,0,0,1, 0,1,0,0,1,0, 0,0,1,1,0,0, 0,0,1,0,0,0, 0,1,0,0,1,0, 1,0,0,0,0,1]),
 (4,4,1,[1,1,1,1, 1,1,1,1, 0,0,1,1, 0,0,1,1]),
]
for w,h,eight,mask in CASES:
    labels,n,areas=label(mask,w,h,eight)
    pad=lambda x,k: x+[0]*(k-len(x))
    emit("        {")
    emit(f"            {w}, {h}, {eight},")
    emit(f"            {{ {', '.join(str(v) for v in pad(mask,36))} }},")
    emit(f"            {{ {', '.join(str(v)+'u' for v in pad(labels,36))} }},")
    emit(f"            {n}, {{ {', '.join(str(v)+'u' for v in pad(areas,6))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round303Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round303Vectors.h")
