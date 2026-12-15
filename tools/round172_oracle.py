#!/usr/bin/env python3
"""第 172 批 oracle：CidrBlock / MacAddress / RttEstimator / AIMD 拥塞控制。"""
import random
random.seed(1722026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"' + t.replace('"','\\"') + '"'
emit("// 由 tools/round172_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) CIDR：解析/网络地址/广播地址/主机数/包含判定
emit("    // CIDR 网段")
emit("    struct CidrVCase { const char* text; unsigned int network; int prefix; unsigned int broadcast; long long hostCount; };")
emit("    inline constexpr CidrVCase CidrVCases[] = {")
def parse(s):
    ip,pre=s.split('/')
    pre=int(pre)
    parts=[int(x) for x in ip.split('.')]
    val=(parts[0]<<24)|(parts[1]<<16)|(parts[2]<<8)|parts[3]
    mask=(0xFFFFFFFF << (32-pre)) & 0xFFFFFFFF if pre>0 else 0
    net=val & mask
    bcast=net | (~mask & 0xFFFFFFFF)
    hosts = (1<<(32-pre)) if pre<31 else ((2 if pre==31 else 1) if pre==32 else 1<<(32-pre))
    # 常规：可用主机数 = 2^(32-pre) - 2；/31 与 /32 特例
    if pre==32: hosts=1
    elif pre==31: hosts=2
    else: hosts=(1<<(32-pre))-2
    return net,pre,bcast,hosts
for s in ["192.168.1.0/24","10.0.0.0/8","172.16.5.0/22","0.0.0.0/0","192.168.1.1/32"]:
    net,pre,bc,hosts=parse(s)
    emit("        {")
    emit(f'            {cq(s)}, {net}u, {pre}, {bc}u, {hosts}LL')
    emit("        },")
emit("    };")
emit("")

# 2) MAC 地址格式化/解析
emit("    // MAC 地址")
emit("    struct MacVCase { unsigned char bytes[6]; const char* colon; const char* dash; unsigned long long numeric; int isMulticast; int isLocal; };")
emit("    inline constexpr MacVCase MacVCases[] = {")
for data in [[0x00,0x1A,0x2B,0x3C,0x4D,0x5E],[0xFF,0xFF,0xFF,0xFF,0xFF,0xFF],[0x01,0x00,0x5E,0x00,0x00,0x01],[0x02,0x11,0x22,0x33,0x44,0x55]]:
    colon=":".join(f"{b:02x}" for b in data)
    dash="-".join(f"{b:02x}" for b in data)
    num=0
    for b in data: num=(num<<8)|b
    mc=1 if (data[0]&1) else 0
    local=1 if (data[0]&2) else 0
    emit("        {")
    emit(f'            {{ {", ".join(str(b) for b in data)} }}, {cq(colon)}, {cq(dash)}, {num}ull, {mc}, {local}')
    emit("        },")
emit("    };")
emit("")

# 3) RTT 估计器：SRTT/RTTVAR (RFC 6298)
emit("    // RTT 估计")
emit("    struct RttvOp { int kind; int sample; int expectedSrtt; int expectedRttvar; };")
emit("    struct RttvCase { int opCount; RttvOp ops[12]; };")
emit("    inline constexpr RttvCase RttvCases[] = {")
for case_i in range(2):
    srtt=None; rttvar=None; ops=[]
    for _ in range(8):
        s=random.randint(10,500)
        if srtt is None:
            srtt=s; rttvar=s//2
        else:
            rttvar=(3*rttvar + abs(srtt-s))//4
            srtt=(7*srtt + s)//8
        ops.append((0,s,srtt,rttvar))
    emit("        {")
    emit(f"            {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# 4) AIMD 拥塞控制：慢启动/拥塞避免/快重传
emit("    // AIMD 拥塞控制")
emit("    struct AimdSOp { int kind; int expectedCwnd; };")
emit("    struct AimdSCase { int initialCwnd; int ssthresh; int opCount; AimdSOp ops[20]; };")
emit("    inline constexpr AimdSCase AimdSCases[] = {")
for case_i in range(2):
    cwnd=1; ssthresh=16; ops=[]
    for _ in range(14):
        r=random.random()
        if r<0.55:
            if cwnd<ssthresh: cwnd=min(cwnd*2, ssthresh)
            else: cwnd+=1
            ops.append((0,cwnd))
        elif r<0.85:
            ssthresh=max(cwnd//2,2); cwnd=1
            ops.append((1,cwnd))
        else:
            ops.append((2,cwnd))
    emit("        {")
    emit(f"            {1}, {16}, {len(ops)}, {{ {', '.join('{ %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round172Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round172Vectors.h")
