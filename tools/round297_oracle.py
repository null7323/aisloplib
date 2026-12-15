#!/usr/bin/env python3
"""第 297 轮 oracle：MFCC（Hann 窗 → 实数 FFT → 梅尔带 → log → DCT）+ delta。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round297_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Mfcc297Case { int count; int frameLength; int hopLength; int filters; int cepstra;")
emit("                        float sampleRate; float lowHz; float highHz;")
emit("                        float samples[128]; float features[32]; float deltas[32]; };")
emit("    inline constexpr Mfcc297Case Mfcc297Cases[] = {")
import math
def f(v): return ('%.6ff' % v)

def hz2mel(hz): return 2595.0*math.log10(1.0+hz/700.0)
def mel2hz(m): return 700.0*(10.0**(m/2595.0)-1.0)

def dft(x):
    n=len(x)
    re=[];im=[]
    for k in range(n//2+1):
        sr=0.0;si=0.0
        for t in range(n):
            ang=-2*math.pi*k*t/n
            sr+=x[t]*math.cos(ang); si+=x[t]*math.sin(ang)
        re.append(sr);im.append(si)
    return re,im

def mfcc(samples,frameLen,hop,filters,cepstra,fs,low,high):
    n=len(samples)
    frames=max(0,(n-frameLen)//hop+1)
    melLow=hz2mel(low);melHigh=hz2mel(high)
    points=[mel2hz(melLow+(melHigh-melLow)*i/(filters+1)) for i in range(filters+2)]
    bins=frameLen//2+1
    weights=[]
    for m in range(filters):
        row=[0.0]*bins
        for b in range(bins):
            hz=b*fs/(2.0*(bins-1))
            if points[m]<hz<points[m+1]: row[b]=(hz-points[m])/(points[m+1]-points[m])
            elif points[m+1]<=hz<points[m+2]: row[b]=(points[m+2]-hz)/(points[m+2]-points[m+1])
        weights.append(row)
    feats=[]
    for fi in range(frames):
        frame=samples[fi*hop:fi*hop+frameLen]
        w=[0.5-0.5*math.cos(2*math.pi*i/(frameLen-1)) for i in range(frameLen)]
        windowed=[frame[i]*w[i] for i in range(frameLen)]
        re,im=dft(windowed)
        power=[re[b]*re[b]+im[b]*im[b] for b in range(bins)]
        mel=[sum(weights[m][b]*power[b] for b in range(bins)) for m in range(filters)]
        logmel=[math.log(max(v,1e-10)) for v in mel]
        row=[]
        for k in range(cepstra):
            s=0.0
            for m in range(filters):
                s+=logmel[m]*math.cos(math.pi*(m+0.5)*k/filters)
            scale=math.sqrt(1.0/filters) if k==0 else math.sqrt(2.0/filters)
            row.append(scale*s)
        feats.append(row)
    return feats

def deltas(feats,width=2):
    frames=len(feats);dims=len(feats[0]) if frames else 0
    out=[]
    for t in range(frames):
        row=[]
        for d in range(dims):
            num=0.0;den=0
            for n in range(1,width+1):
                a=max(0,t-n);b=min(frames-1,t+n)
                num+=n*(feats[b][d]-feats[a][d]);den+=2*n*n
            row.append(num/den if den else 0.0)
        out.append(row)
    return out

CASES=[(128,64,32,6,4,8000.0,0.0,4000.0),
       (128,64,64,4,3,8000.0,100.0,3000.0)]
for n,fl,hop,filters,ceps,fs,low,high in CASES:
    sig=[math.sin(2*math.pi*300*t/fs)+0.5*math.sin(2*math.pi*1200*t/fs) for t in range(n)]
    feats=mfcc(sig,fl,hop,filters,ceps,fs,low,high)
    d=deltas(feats)
    flat=[v for row in feats for v in row]
    dflat=[v for row in d for v in row]
    emit("        {")
    emit(f"            {n}, {fl}, {hop}, {filters}, {ceps}, {f(fs)}, {f(low)}, {f(high)},")
    emit(f"            {{ {', '.join(f(v) for v in sig)} }},")
    emit(f"            {{ {', '.join(f(v) for v in (flat+[0.0]*(32-len(flat))))} }},")
    emit(f"            {{ {', '.join(f(v) for v in (dflat+[0.0]*(32-len(dflat))))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round297Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round297Vectors.h")
