#!/usr/bin/env python3
"""第 215 轮 oracle：数据流第K大 / 最近K点 / 数据流中位数 / 任务调度 / 重构字符串 / 会议室。"""
import random, heapq
random.seed(2152026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round215_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 数据流第 K 大
emit("    // 数据流第 K 大")
emit("    struct KthStreamOp { int value; int expected; };")
emit("    struct KthStreamCase { int k; int initialCount; int initial[8]; int addCount; KthStreamOp adds[8]; };")
emit("    inline constexpr KthStreamCase KthStreamCases[] = {")
for k,init,adds in [(3,[4,5,8,2],[3,5,10,9,4]),(1,[],[1,2]),(2,[0],[-1,3])]:
    h=[]
    for v in init: heapq.heappush(h,v)
    while len(h)>k: heapq.heappop(h)
    res=[]
    for v in adds:
        heapq.heappush(h,v)
        if len(h)>k: heapq.heappop(h)
        res.append(h[0])
    pi=init+[0]*(8-len(init)); pa=[(v,res[i]) for i,v in enumerate(adds)]+[(0,0)]*(8-len(adds))
    emit("        {")
    emit(f"            {k}, {len(init)}, {{ {', '.join(str(x) for x in pi)} }}, {len(adds)}, {{ {', '.join('{ %d, %d }' % p for p in pa)} }}")
    emit("        },")
emit("    };")
emit("")

# 2) 最近 K 个点（返回距离平方，升序）
emit("    // 最近 K 个点")
emit("    struct KClosestCase { int count; int points[10][2]; int k; int expectedCount; int expected[6]; };")
emit("    inline constexpr KClosestCase KClosestCases[] = {")
for pts,k in [([[1,3],[-2,2],[2,-2]],2),([[3,3],[5,-1],[-2,4]],2),([[0,1],[1,0]],1)]:
    d=sorted([x*x+y*y for x,y in pts])[:k]
    pp=pts+[[0,0]]*(10-len(pts)); pd=d+[0]*(6-len(d))
    emit("        {")
    emit(f"            {len(pts)}, {{ {', '.join('{ %d, %d }' % tuple(p) for p in pp)} }}, {k}, {len(d)}, {{ {', '.join(str(x) for x in pd)} }}")
    emit("        },")
emit("    };")
emit("")

# 3) 数据流中位数（2*median 整数化）
emit("    // 数据流中位数（2 倍整数化）")
emit("    struct MedianOp { int kind; int value; int expected; };")
emit("    struct MedianCase { int opCount; MedianOp ops[14]; };")
emit("    inline constexpr MedianCase MedianCases[] = {")
for _ in range(2):
    low=[]; high=[]; ops=[]
    for _ in range(12):
        if random.random()<0.6:
            v=random.randint(-10,10); ops.append((0,v,0))
            heapq.heappush(low,-v)
            if high and -low[0]>high[0]: heapq.heappush(high,-heapq.heappop(low))
            if len(low)>len(high)+1: heapq.heappush(high,-heapq.heappop(low))
            if len(high)>len(low): heapq.heappush(low,-heapq.heappop(high))
        else:
            if not low and not high: ops.append((1,0,0)); continue
            if len(low)>len(high): ops.append((1,0,2*(-low[0])))
            else: ops.append((1,0,(-low[0])+high[0]))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 4) 任务调度最短时间
emit("    // 任务调度（冷却 n）")
emit("    struct TaskCoolCase { int count; char tasks[14]; int cooldown; int expected; };")
emit("    inline constexpr TaskCoolCase TaskCoolCases[] = {")
for tasks,cd in [("AAABBB",2),("AAABBB",0),("A",2),("AAABBBCC",2)]:
    from collections import Counter
    freq=sorted(Counter(tasks).values(),reverse=True)
    maxf=freq[0]; cnt=sum(1 for f in freq if f==maxf)
    t=(maxf-1)*(cd+1)+cnt
    exp=max(len(tasks),t)
    pt=list(tasks)+['Z']*(14-len(tasks))
    emit("        {")
    emit(f"            {len(tasks)}, {{ {', '.join(chr(39)+c+chr(39) for c in pt)} }}, {cd}, {exp}")
    emit("        },")
emit("    };")
emit("")

# 5) 重构字符串可行性
emit("    // 重构字符串（相邻不同）")
emit("    struct ReorgCase { const char* text; int expected; };")
emit("    inline constexpr ReorgCase ReorgCases[] = {")
for s in ["aab","aaab","vvlohh","aaabc"]:
    from collections import Counter
    f=Counter(s); ok=1 if max(f.values())<= (len(s)+1)//2 else 0
    emit("        {")
    emit(f"            {cq(s)}, {ok}")
    emit("        },")
emit("    };")
emit("")

# 6) 最少会议室（最大重叠数）
emit("    // 最少会议室")
emit("    struct MeetingCase { int count; int intervals[10][2]; int expected; };")
emit("    inline constexpr MeetingCase MeetingCases[] = {")
for ivs in [[[0,30],[5,10],[15,20]],[[7,10],[2,4]],[[1,5],[5,10],[10,15]],[[1,10],[2,3],[3,4]]]:
    ev=[]
    for a,b in ivs: ev.append((a,1)); ev.append((b,-1))
    ev.sort(key=lambda x:(x[0],x[1]))
    cur=0; best=0
    for _,d in ev: cur+=d; best=max(best,cur)
    p=ivs+[[0,0]]*(10-len(ivs))
    emit("        {")
    emit(f"            {len(ivs)}, {{ {', '.join('{ %d, %d }' % tuple(x) for x in p)} }}, {best}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round215Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round215Vectors.h")
