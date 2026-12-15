#!/usr/bin/env python3
"""第 200 批 oracle：相同树 / 对称树 / 验证 BST / LCA / 第K小 / 路径和存在 / 层序 / 最大深度。
树用层序扁平数组表示，None 用 -999999 表示。"""
import random
from collections import deque
random.seed(2002026)
out=[]
def emit(s=""): out.append(s)
NIL=-999999
emit("// 由 tools/round200_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

def build(arr, i=0):
    if i>=len(arr) or arr[i]==NIL: return None
    return (arr[i], build(arr,2*i+1), build(arr,2*i+2))

def same(a,b):
    if a is None or b is None: return a is b
    return a[0]==b[0] and same(a[1],b[1]) and same(a[2],b[2])
emit("    // 相同树")
emit("    struct StTreeCase { int a[14]; int b[14]; int same; };")
emit("    inline constexpr StTreeCase StTreeCases[] = {")
TREES=[
 ([1,2,3],[1,2,3]),
 ([1,2,3],[1,3,2]),
 ([1,2,3,NIL,3],[1,2,3,NIL,3]),
]
for a,b in TREES:
    pa=a+[NIL]*(14-len(a)); pb=b+[NIL]*(14-len(b))
    emit("        {")
    emit(f"            {{ {', '.join(str(v) for v in pa)} }}, {{ {', '.join(str(v) for v in pb)} }}, {1 if same(build(a),build(b)) else 0}")
    emit("        },")
emit("    };")
emit("")

def mirror(a,b):
    if a is None or b is None: return a is b
    return a[0]==b[0] and mirror(a[1],b[2]) and mirror(a[2],b[1])
emit("    // 对称树")
emit("    struct SyTreeCase { int values[14]; int symmetric; };")
emit("    inline constexpr SyTreeCase SyTreeCases[] = {")
for t in [[1,2,2,3,4,4,3],[1,2,2,NIL,3,NIL,3],[1],[1,2,2,NIL,3,NIL,4]]:
    p=t+[NIL]*(14-len(t))
    emit("        {")
    emit(f"            {{ {', '.join(str(v) for v in p)} }}, {1 if mirror(build(t),build(t)) else 0}")
    emit("        },")
emit("    };")
emit("")

def is_bst(t, lo=float('-inf'), hi=float('inf')):
    if t is None: return True
    v=t[0]
    if not (lo<v<hi): return False
    return is_bst(t[1],lo,v) and is_bst(t[2],v,hi)
emit("    // 验证 BST")
emit("    struct BsvCase { int values[14]; int valid; };")
emit("    inline constexpr BsvCase BsvCases[] = {")
for t in [[2,1,3],[5,1,4,NIL,NIL,3,6],[1,2,3],[3,1,5,NIL,2,4,6]]:
    p=t+[NIL]*(14-len(t))
    emit("        {")
    emit(f"            {{ {', '.join(str(v) for v in p)} }}, {1 if is_bst(build(t)) else 0}")
    emit("        },")
emit("    };")
emit("")

def lca(t,p,q):
    if t is None: return None
    if t[0]==p or t[0]==q: return t
    left=lca(t[1],p,q); right=lca(t[2],p,q)
    if left and right: return t
    return left or right
emit("    // 最近公共祖先")
emit("    struct LcaNCase { int values[14]; int p; int q; int expected; };")
emit("    inline constexpr LcaNCase LcaNCases[] = {")
for t,p,q in [([3,5,1,6,2,0,8,NIL,NIL,7,4],5,1),([3,5,1,6,2,0,8,NIL,NIL,7,4],5,4),([1,2,3],2,3)]:
    p2=t+[NIL]*(14-len(t))
    r=lca(build(t),p,q)
    emit("        {")
    emit(f"            {{ {', '.join(str(v) for v in p2)} }}, {p}, {q}, {r[0] if r else -1}")
    emit("        },")
emit("    };")
emit("")

def inorder(t,out):
    if t is None: return
    inorder(t[1],out); out.append(t[0]); inorder(t[2],out)
emit("    // BST 第 K 小")
emit("    struct KthNCase { int values[14]; int k; int expected; };")
emit("    inline constexpr KthNCase KthNCases[] = {")
for t,k in [([3,1,4,NIL,2],1),([3,1,4,NIL,2],2),([5,3,7,2,4,6,8],5)]:
    p=t+[NIL]*(14-len(t)); vals=[]; inorder(build(t),vals)
    emit("        {")
    emit(f"            {{ {', '.join(str(v) for v in p)} }}, {k}, {vals[k-1]}")
    emit("        },")
emit("    };")
emit("")

def has_path_sum(t,target):
    if t is None: return False
    if t[1] is None and t[2] is None: return t[0]==target
    return has_path_sum(t[1],target-t[0]) or has_path_sum(t[2],target-t[0])
emit("    // 路径和存在")
emit("    struct PsumNCase { int values[14]; int target; int expected; };")
emit("    inline constexpr PsumNCase PsumNCases[] = {")
for t,target in [([5,4,8,11,NIL,13,4,7,2,NIL,NIL,NIL,1],22),([1,2,3],3),([1,2,3],10)]:
    p=t+[NIL]*(14-len(t))
    emit("        {")
    emit(f"            {{ {', '.join(str(v) for v in p)} }}, {target}, {1 if has_path_sum(build(t),target) else 0}")
    emit("        },")
emit("    };")
emit("")

def level_order(t):
    if t is None: return []
    q=deque([t]); res=[]
    while q:
        node=q.popleft(); res.append(node[0])
        if node[1]: q.append(node[1])
        if node[2]: q.append(node[2])
    return res
emit("    // 层序遍历")
emit("    struct LevelNCase { int values[14]; int size; int result[14]; };")
emit("    inline constexpr LevelNCase LevelNCases[] = {")
for t in [[3,9,20,NIL,NIL,15,7],[1],[1,2,3,4,5]]:
    p=t+[NIL]*(14-len(t)); r=level_order(build(t)); pr=r+[NIL]*(14-len(r))
    emit("        {")
    emit(f"            {{ {', '.join(str(v) for v in p)} }}, {len(r)}, {{ {', '.join(str(v) for v in pr)} }}")
    emit("        },")
emit("    };")
emit("")

def depth(t):
    if t is None: return 0
    return 1+max(depth(t[1]),depth(t[2]))
emit("    // 二叉树最大深度")
emit("    struct DepthNCase { int values[14]; int expected; };")
emit("    inline constexpr DepthNCase DepthNCases[] = {")
for t in [[3,9,20,NIL,NIL,15,7],[1],[],[1,2,2,3,3,NIL,NIL,4]]:
    p=t+[NIL]*(14-len(t))
    emit("        {")
    emit(f"            {{ {', '.join(str(v) for v in p)} }}, {depth(build(t))}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round200Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round200Vectors.h")
