#!/usr/bin/env python3
"""第 204 轮 oracle：每日温度 / 下一个更大元素 / 最小栈 / 字符串解码 / 括号分数。"""
import random
random.seed(2042026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round204_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 每日温度（距下一个更高温度的天数）
emit("    // 每日温度")
emit("    struct DtNCase { int count; int temps[10]; int expected[10]; };")
emit("    inline constexpr DtNCase DtNCases[] = {")
def daily(t):
    n=len(t); res=[0]*n; st=[]
    for i in range(n):
        while st and t[st[-1]]<t[i]:
            j=st.pop(); res[j]=i-j
        st.append(i)
    return res
for t in [[73,74,75,71,69,72,76,73],[30,40,50,60],[30,60,90],[90,80,70]]:
    r=daily(t); pt=t+[0]*(10-len(t)); pr=r+[0]*(10-len(r))
    emit("        {")
    emit(f"            {len(t)}, {{ {', '.join(str(x) for x in pt)} }}, {{ {', '.join(str(x) for x in pr)} }}")
    emit("        },")
emit("    };")
emit("")

# 2) 下一个更大元素（循环数组）-1 表示无
emit("    // 下一个更大元素")
emit("    struct NgNCase { int count; int values[10]; int expected[10]; };")
emit("    inline constexpr NgNCase NgNCases[] = {")
def next_greater(v):
    n=len(v); res=[-1]*n; st=[]
    for i in range(2*n):
        while st and v[st[-1]%n]<v[i%n]:
            idx=st.pop()%n
            if res[idx]==-1: res[idx]=v[i%n]
        if i<n: st.append(i)
    return res
for v in [[1,2,1],[1,2,3,4,3],[5,4,3,2,1],[2,2,2]]:
    r=next_greater(v); pv=v+[0]*(10-len(v)); pr=r+[0]*(10-len(r))
    emit("        {")
    emit(f"            {len(v)}, {{ {', '.join(str(x) for x in pv)} }}, {{ {', '.join(str(x) for x in pr)} }}")
    emit("        },")
emit("    };")
emit("")

# 3) 最小栈：push/pop/top/getMin 序列
emit("    // 最小栈")
emit("    struct MsNOp { int kind; int value; int expected; };")
emit("    struct MsNCase { int opCount; MsNOp ops[16]; };")
emit("    inline constexpr MsNCase MsNCases[] = {")
for _ in range(2):
    st=[]; mn=[]; ops=[]
    for _ in range(12):
        r=random.random()
        if r<0.5 or not st:
            v=random.randint(-20,20); st.append(v)
            mn.append(v if not mn else min(mn[-1],v)); ops.append((0,v,0))
        elif r<0.7:
            st.pop(); mn.pop(); ops.append((1,0,0))
        elif r<0.85:
            ops.append((2,0,st[-1] if st else -1))
        else:
            ops.append((3,0,mn[-1] if mn else -1))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 4) 字符串解码（3[a2[c]] -> accaccacc）
emit("    // 字符串解码")
emit("    struct DsNCase { const char* text; int outLength; int checksum; };")
emit("    inline constexpr DsNCase DsNCases[] = {")
def decode(s):
    stack=[]; cur=""; num=0
    for ch in s:
        if ch.isdigit(): num=num*10+int(ch)
        elif ch=='[': stack.append((cur,num)); cur=""; num=0
        elif ch==']':
            prev,k=stack.pop(); cur=prev+cur*k
        else: cur+=ch
    return cur
for s in ["3[a]","3[a2[c]]","2[abc]3[cd]ef","abc"]:
    r=decode(s)
    emit("        {")
    emit(f"            {cq(s)}, {len(r)}, {sum(ord(c) for c in r)}")
    emit("        },")
emit("    };")
emit("")

# 5) 括号分数（()=1, (A)=2*A, AB=A+B）
emit("    // 括号分数")
emit("    struct SpNCase { const char* text; int expected; };")
emit("    inline constexpr SpNCase SpNCases[] = {")
def score(s):
    st=[0]
    for ch in s:
        if ch=='(': st.append(0)
        else:
            v=st.pop()
            st[-1]+= (1 if v==0 else 2*v)
    return st[0]
for s in ["()","(())","()()","(()(()))"]:
    emit("        {")
    emit(f"            {cq(s)}, {score(s)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round204Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round204Vectors.h")
