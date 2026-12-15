#!/usr/bin/env python3
"""第 324 批 oracle：损失函数（MSE/MAE/Huber/BCE/Logits 交叉熵）与梯度。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round324_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Lf324Case { int kind; int count; double delta; double eps;")
emit("                       double prediction[8]; double target[8];")
emit("                       double loss; double gradient[8]; };")
emit("    struct Ce324Case { int samples; int classes; int labels[4]; double logits[16];")
emit("                       double loss; double gradient[16]; };")
emit("    inline constexpr Lf324Case Lf324Cases[] = {")
import math
def f(v): return ('%.8f' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

def loss_grad(kind,p,t,n,delta,eps):
    vals=[];grads=[]
    if kind==0:  # MSE
        for a,b in zip(p,t):
            vals.append((a-b)*(a-b));grads.append(2*(a-b)/n)
    elif kind==1:  # MAE
        for a,b in zip(p,t):
            d=a-b;vals.append(abs(d));grads.append((1 if d>0 else (-1 if d<0 else 0))/n)
    elif kind==2:  # Huber
        for a,b in zip(p,t):
            d=a-b;ad=abs(d)
            vals.append(0.5*d*d if ad<=delta else delta*(ad-0.5*delta))
            grads.append(max(-delta,min(delta,d))/n)
    else:  # BCE
        for a,b in zip(p,t):
            q=max(eps,min(1-eps,a))
            vals.append(-(b*math.log(q)+(1-b)*math.log(1-q)))
            grads.append((q-b)/(q*(1-q))/n)
    return sum(vals)/n,grads

CASES=[
 (0,4,1.0,1e-7,[1.0,2.0,3.0,4.0],[0.0,1.0,2.0,5.0]),
 (1,4,1.0,1e-7,[1.0,2.0,3.0,4.0],[2.0,1.0,1.0,4.0]),
 (2,4,1.0,1e-7,[1.0,2.0,3.0,4.0],[0.0,1.0,5.0,4.0]),
 (3,4,1.0,1e-7,[0.1,0.9,0.5,0.3],[0,1,1,0]),
]
for kind,n,delta,eps,p,t in CASES:
    val,grad=loss_grad(kind,p,t,n,delta,eps)
    emit("        {")
    emit(f"            {kind}, {n}, {f(delta)}, {f(eps)},")
    emit(f"            {{ {', '.join(f(v) for v in pad(p,8))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(t,8))} }},")
    emit(f"            {f(val)}, {{ {', '.join(f(v) for v in pad(grad,8))} }}")
    emit("        },")
emit("    };")
emit("    inline constexpr Ce324Case Ce324Cases[] = {")

def ce(lines,labels,samples,classes):
    loss=0.0;grad=[0.0]*(samples*classes)
    for s in range(samples):
        row=lines[s*classes:(s+1)*classes]
        mx=max(row);ex=[math.exp(v-mx) for v in row];tot=sum(ex);pr=[v/tot for v in ex]
        loss+= -math.log(max(pr[labels[s]],1e-12))
        for c in range(classes):
            grad[s*classes+c]=(pr[c]-(1 if c==labels[s] else 0))/samples
    return loss/samples,grad

CE_CASES=[
 ([0,1,2, 2,1,0],[0,2],2,3),
 ([1,1,1,1, 5,2,-1,0],[0,1],2,4),
]
for lines,labels,samples,classes in CE_CASES:
    val,grad=ce(lines,labels,samples,classes)
    emit("        {")
    emit(f"            {samples}, {classes}, {{ {', '.join(str(int(x)) for x in pad(labels,4))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad([float(v) for v in lines],16))} }},")
    emit(f"            {f(val)}, {{ {', '.join(f(v) for v in pad(grad,16))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round324Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round324Vectors.h")
