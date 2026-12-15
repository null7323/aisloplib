#!/usr/bin/env python3
"""第 183 批 oracle：工作窃取池 / Future / MPMC / 令牌桶 / 滑动限流 /
退避重试 / 熔断器 / 防抖节流。"""
import random
random.seed(1832026)
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round183_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 工作窃取池：kind0=push(worker,task) kind1=popLocal(worker) kind2=steal(thief)
emit("    // 工作窃取池（单线程模拟）")
emit("    struct WspNOp { int kind; int worker; int task; int expected; };")
emit("    struct WspNCase { int workerCount; int opCount; WspNOp ops[20]; };")
emit("    inline constexpr WspNCase WspNCases[] = {")
for _ in range(2):
    queues = [[], [], []]
    ops = []
    for _ in range(16):
        r = random.random()
        w = random.randrange(3)
        if r < 0.5:
            t = random.randint(1, 50)
            queues[w].append(t)
            ops.append((0, w, t, 0))
        elif r < 0.8:
            got = queues[w].pop() if queues[w] else -1
            ops.append((1, w, 0, got))
        else:
            best = -1
            bestLen = 0
            for i, q in enumerate(queues):
                if i != w and len(q) > bestLen:
                    bestLen = len(q)
                    best = i
            got = queues[best].pop(0) if best >= 0 and queues[best] else -1
            ops.append((2, w, 0, got))
    emit("        {")
    emit(f"            3, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 2) Future/Promise：set/get/then 链
emit("    // Future/Promise")
emit("    struct FtpNOp { int kind; int value; int expected; };")
emit("    struct FtpNCase { int opCount; FtpNOp ops[12]; };")
emit("    inline constexpr FtpNCase FtpNCases[] = {")
for _ in range(2):
    value=None; ops=[]
    for _ in range(10):
        r=random.random()
        if r<0.5 and value is None:
            v=random.randint(1,100); value=v; ops.append((0,v,0))
        elif r<0.8:
            ops.append((1,0,value if value is not None else -1))
        else:
            ops.append((2,0,1 if value is not None else 0))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 3) MPMC 环形队列
emit("    // MPMC 环形队列")
emit("    struct ChqNOp { int kind; int value; int expected; };")
emit("    struct ChqNCase { int capacity; int opCount; ChqNOp ops[20]; };")
emit("    inline constexpr ChqNCase ChqNCases[] = {")
for _ in range(2):
    cap=3; q=[]; ops=[]
    for _ in range(16):
        r=random.random()
        if r<0.55:
            v=random.randint(0,100)
            if len(q)<cap: q.append(v); ops.append((0,v,0))
            else: ops.append((0,v,-1))
        else:
            if q: ops.append((1,0,q.pop(0)))
            else: ops.append((1,0,-1))
    emit("        {")
    emit(f"            {cap}, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 4) 令牌桶：只测"允许/拒绝"，时间单调递增，避免浮点与倒退歧义
emit("    // 令牌桶")
emit("    struct TkbNOp { int kind; int time; int cost; int expected; };")
emit("    struct TkbNCase { int capacity; int ratePerSec; int opCount; TkbNOp ops[16]; };")
emit("    inline constexpr TkbNCase TkbNCases[] = {")
for _ in range(2):
    cap = 5
    rate = 2
    tokens = float(cap)
    lastMs = 0
    ops = []
    now = 0
    for _ in range(12):
        now += random.randint(0, 3000)      # 单调递增毫秒
        tokens = min(float(cap), tokens + rate * (now - lastMs) / 1000.0)
        lastMs = now
        cost = 1
        if tokens >= cost:
            tokens -= cost
            ops.append((0, now, cost, 1))
        else:
            ops.append((0, now, cost, 0))
    emit("        {")
    emit(f"            {cap}, {rate}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 5) 滑动窗口限流
emit("    // 滑动窗口限流")
emit("    struct SwlNOp { int time; int expected; };")
emit("    struct SwlNCase { int windowMs; int limit; int opCount; SwlNOp ops[14]; };")
emit("    inline constexpr SwlNCase SwlNCases[] = {")
for _ in range(2):
    windowMs=1000; limit=3; events=[]; ops=[]
    for _ in range(12):
        t=random.randint(0,3000)
        # 移除窗口外
        events=[e for e in events if t-e<=windowMs]
        if len(events)<limit:
            events.append(t); ops.append((t,1))
        else:
            ops.append((t,0))
    emit("        {")
    emit(f"            {windowMs}, {limit}, {len(ops)}, {{ {', '.join('{ %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 6) 指数退避重试
emit("    // 指数退避")
emit("    struct BofNOp { int attempt; int expected; };")
emit("    struct BofNCase { int baseMs; int capMs; int opCount; BofNOp ops[8]; };")
emit("    inline constexpr BofNCase BofNCases[] = {")
def backoff(attempt,base,cap):
    d=base*(2**attempt)
    return min(d,cap)
for _ in range(2):
    base=100; cap=5000
    ops=[(a,backoff(a,base,cap)) for a in range(5)]
    emit("        {")
    emit(f"            {base}, {cap}, {len(ops)}, {{ {', '.join('{ %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 7) 熔断器状态机
emit("    // 熔断器")
emit("    struct CbrNOp { int kind; int expected; };")
emit("    struct CbrNCase { int threshold; int opCount; CbrNOp ops[16]; };")
emit("    inline constexpr CbrNCase CbrNCases[] = {")
for _ in range(2):
    threshold=3
    state=0  # 0=closed 1=open 2=half-open
    failures=0; ops=[]
    for _ in range(12):
        r=random.random()
        if r<0.5:
            # 成功
            if state==2: state=0; failures=0
            elif state==0: failures=0
            ops.append((0,state))
        elif r<0.85:
            # 失败
            if state==0:
                failures+=1
                if failures>=threshold: state=1
            elif state==2: state=1
            ops.append((1,state))
        else:
            # 尝试半开
            if state==1: state=2
            ops.append((2,state))
    emit("        {")
    emit(f"            {threshold}, {len(ops)}, {{ {', '.join('{ %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 8) 防抖/节流
emit("    // 防抖与节流")
emit("    struct DbnNOp { int kind; int time; int expected; };")
emit("    struct DbnNCase { int delay; int opCount; DbnNOp ops[14]; };")
emit("    inline constexpr DbnNCase DbnNCases[] = {")
# kind0=event(time) -> 防抖是否触发(1/0)；kind1=flush
for _ in range(2):
    delay=200
    pending=None; ops=[]
    for _ in range(10):
        t=random.randint(0,2000)
        if random.random()<0.7:
            # 事件：覆盖 pending
            triggered = 1 if (pending is not None and t-pending>=delay) else 0
            pending=t
            ops.append((0,t,triggered))
        else:
            trig=1 if pending is not None else 0
            pending=None
            ops.append((1,t,trig))
    emit("        {")
    emit(f"            {delay}, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round183Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round183Vectors.h")
