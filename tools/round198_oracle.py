#!/usr/bin/env python3
"""第 198 轮 oracle：逆波兰式 / 两数相加链表 / 合并 K 个有序链表。"""
import random
random.seed(1982026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round198_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 逆波兰式求值
emit("    // 逆波兰式求值")
emit("    struct RpnNCase { int count; const char* tokens[14]; int expected; };")
emit("    inline constexpr RpnNCase RpnNCases[] = {")
def rpn(tokens):
    st=[]
    for t in tokens:
        if t in ['+','-','*','/']:
            b=st.pop(); a=st.pop()
            if t=='+': st.append(a+b)
            elif t=='-': st.append(a-b)
            elif t=='*': st.append(a*b)
            else: st.append(int(a/b))  # 向零截断
        else: st.append(int(t))
    return st[0] if st else 0
CASES=[
 ["2","1","+","3","*"],
 ["4","13","5","/","+"],
 ["10","6","9","3","+","-11","*","/","*","17","+","5","+"],
 ["42"],
]
for toks in CASES:
    padded=toks+[""]*(14-len(toks))
    emit("        {")
    emit(f"            {len(toks)}, {{ {', '.join(cq(t) for t in padded)} }}, {rpn(toks)}")
    emit("        },")
emit("    };")
emit("")

# 2) 两数相加（逆序链表：低位在前）
emit("    // 两数相加链表")
emit("    struct AddNCase { int na; int a[8]; int nb; int b[8]; int result[9]; };")
emit("    inline constexpr AddNCase AddNCases[] = {")
def add_list(a,b):
    res=[]; carry=0; i=0
    while i<len(a) or i<len(b) or carry:
        x=a[i] if i<len(a) else 0
        y=b[i] if i<len(b) else 0
        s=x+y+carry
        res.append(s%10); carry=s//10; i+=1
    return res
for a,b in [([2,4,3],[5,6,4]),([0],[0]),([9,9,9,9],[1])]:
    res=add_list(a,b)
    pa=a+[0]*(8-len(a)); pb=b+[0]*(8-len(b)); pr=res+[0]*(9-len(res))
    emit("        {")
    emit(f"            {len(a)}, {{ {', '.join(str(v) for v in pa)} }}, {len(b)}, {{ {', '.join(str(v) for v in pb)} }}, {{ {', '.join(str(v) for v in pr)} }}")
    emit("        },")
emit("    };")
emit("")

# 3) 合并 K 个有序链表
emit("    // 合并 K 个有序链表")
emit("    struct MklNCase { int listCount; int lengths[4]; int values[20]; int result[16]; int resultCount; };")
emit("    inline constexpr MklNCase MklNCases[] = {")
import heapq
def merge_k(lists):
    heap=[]; res=[]
    for li,lst in enumerate(lists):
        if lst: heapq.heappush(heap,(lst[0],li,0))
    while heap:
        v,li,idx=heapq.heappop(heap); res.append(v)
        if idx+1<len(lists[li]): heapq.heappush(heap,(lists[li][idx+1],li,idx+1))
    return res
CASES=[
 [[1,4,7],[2,5,8],[3,6,9]],
 [[1,2],[3,4]],
 [[],[1]],
]
for lists in CASES:
    flat=[]; lengths=[]
    for lst in lists:
        lengths.append(len(lst)); flat+=lst
    lengths+= [0]*(4-len(lengths))
    flat+= [0]*(20-len(flat))
    res=merge_k(lists); padded_res=res+[0]*(16-len(res))
    emit("        {")
    emit(f"            {len(lists)}, {{ {', '.join(str(v) for v in lengths)} }}, {{ {', '.join(str(v) for v in flat)} }}, {{ {', '.join(str(v) for v in padded_res)} }}, {len(res)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round198Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round198Vectors.h")
