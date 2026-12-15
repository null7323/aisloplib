#!/usr/bin/env python3
"""第 326 批 oracle：求根（二分/割线/牛顿）与数论筛函数。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round326_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Rf326Case { int method; int function; double a; double b; double tolerance;")
emit("                       int maxIterations; double root; int iterations; };")
emit("    inline constexpr Rf326Case Rf326Cases[] = {")
import math
def f(v): return ('%.8f' % v)

def fun(i):
    return [lambda x:x*x-2.0, lambda x:x*x*x-x-1.0, lambda x:math.sin(x)-x*0.5][i]
def dfun(i):
    return [lambda x:2*x, lambda x:3*x*x-1, lambda x:math.cos(x)-0.5][i]

def bisect(i,a,b,tol,maxit):
    F=fun(i);fa=F(a);fb=F(b)
    if fa*fb>0: return None,0
    for k in range(maxit):
        m=0.5*(a+b);fm=F(m)
        if abs(fm)<tol or 0.5*(b-a)<tol: return m,k+1
        if fa*fm<=0: b=m;fb=fm
        else: a=m;fa=fm
    return 0.5*(a+b),maxit

def secant(i,a,b,tol,maxit):
    x0=a;x1=b;F=fun(i);f0=F(x0);f1=F(x1)
    for k in range(maxit):
        den=f1-f0
        if den==0: return x1,k
        x2=x1-f1*(x1-x0)/den
        if abs(x2-x1)<tol or abs(F(x2))<tol: return x2,k+1
        x0,f0=x1,f1;x1=x2;f1=F(x1)
    return x1,maxit

def newton(i,a,tol,maxit):
    x=a
    F=fun(i);D=dfun(i)
    for k in range(maxit):
        d=D(x)
        if abs(d)<1e-15: return x,k
        nx=x-F(x)/d
        if abs(nx-x)<tol or abs(F(nx))<tol: return nx,k+1
        x=nx
    return x,maxit

CASES=[
 (0,0,0.0,2.0,1e-8,100),
 (0,1,1.0,2.0,1e-8,100),
 (0,2,0.5,2.0,1e-8,100),
 (1,0,1.0,2.0,1e-8,100),
 (1,1,1.0,2.0,1e-8,100),
 (2,0,2.0,0.0,1e-8,100),
 (2,1,2.0,0.0,1e-8,100),
]
for method,i,a,b,tol,maxit in CASES:
    root,it=[bisect,secant,newton][method](i,a,b,tol,maxit) if method!=2 else newton(i,a,tol,maxit)
    emit("        {")
    emit(f"            {method}, {i}, {f(a)}, {f(b)}, {f(tol)}, {maxit}, {f(root)}, {it}")
    emit("        },")
emit("    };")
emit("    inline constexpr int Nt326Sigma[16] = {")

def phi_sieve(n):
    phi=list(range(n+1))
    for p in range(2,n+1):
        if phi[p]==p:
            for k in range(p,n+1,p): phi[k]-=phi[k]//p
    return phi
def mobius_sieve(n):
    mu=[1]*(n+1)
    primes=[]
    comp=[False]*(n+1)
    for p in range(2,n+1):
        if not comp[p]: primes.append(p);mu[p]=-1
        for q in primes:
            if p*q>n: break
            comp[p*q]=True
            if p%q==0: mu[p*q]=0;break
            mu[p*q]=-mu[p]
    return mu
ph=phi_sieve(15);mu=mobius_sieve(15)
def divisor_count(n):
    return sum(1 for d in range(1,n+1) if n%d==0)
def divisor_sum(n):
    return sum(d for d in range(1,n+1) if n%d==0)
vals=[ph[12],ph[7],mu[12],mu[8],divisor_count(12),divisor_sum(12)]
emit(', '.join(str(v) for v in vals))
emit("};")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round326Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round326Vectors.h")
