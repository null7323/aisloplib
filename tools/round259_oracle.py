#!/usr/bin/env python3
"""第 259 轮 oracle：GPU 缓冲视图（偏移/步长/元素数、越界判定、子视图）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round259_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=构造(容量,偏移,步长,数量)→合法 1=字节长度 2=第 a 项字节偏移")
emit("    //       3=是否含下标 a 4=子视图(a=起,b=数)→偏移 5=子视图字节长度")
emit("    //       6=对齐到 16 后的起点 7=剩余字节")
emit("    struct Bv259Op { int kind; int a; int b; int c; int d; long long expected; };")
emit("    struct Bv259Case { int opCount; Bv259Op ops[16]; };")
emit("    inline constexpr Bv259Case Bv259Cases[] = {")

def roundup(v,a): return (v+a-1)//a*a if a else v
class V:
    def __init__(self,cap,off,stride,count):
        self.cap=cap;self.off=off;self.stride=stride;self.count=count
    def valid(self):
        if self.stride==0 or self.count==0: return False
        end=self.off+self.stride*self.count
        return self.off<=self.cap and end<=self.cap
    def length(self): return self.stride*self.count
    def elem_off(self,i): return self.off+i*self.stride
    def contains(self,i): return 0<=i<self.count
    def sub(self,i,n):
        if i<0 or n<=0 or i+n>self.count: return None
        return V(self.cap,self.off+i*self.stride,self.stride,n)
    def aligned(self): return roundup(self.off,16)
    def remaining(self):
        if not self.valid(): return 0
        return self.cap-(self.off+self.length())

def simulate(ops):
    cur=None;res=[]
    for kind,a,b,c,d in ops:
        if kind==0:
            cur=V(a,b,c,d);res.append(1 if cur.valid() else 0)
        elif cur is None: res.append(-1)
        elif kind==1: res.append(cur.length())
        elif kind==2: res.append(cur.elem_off(a))
        elif kind==3: res.append(1 if cur.contains(a) else 0)
        elif kind==4:
            s=cur.sub(a,b);res.append(-1 if s is None else s.off)
        elif kind==5:
            s=cur.sub(a,b);res.append(-1 if s is None else s.length())
        elif kind==6: res.append(cur.aligned())
        else: res.append(cur.remaining())
    return res

CASES=[
 [(0,1024,64,16,8),(1,0,0,0,0),(2,3,0,0,0),(3,3,0,0,0),(3,8,0,0,0),
  (4,2,4,0,0),(5,2,4,0,0),(6,0,0,0,0),(7,0,0,0,0)],
 [(0,1024,60,16,8),(1,0,0,0,0),(6,0,0,0,0),(7,0,0,0,0),(0,1024,0,16,8),(1,0,0,0,0)],
 [(0,1024,64,16,8),(4,7,2,0,0),(4,8,1,0,0),(4,0,9,0,0),(5,0,8,0,0)],
 [(0,100,90,16,8),(1,0,0,0,0),(7,0,0,0,0),(2,0,0,0,0),(6,0,0,0,0)],
 [(0,1024,68,4,4),(1,0,0,0,0),(2,1,0,0,0),(4,1,2,0,0),(2,1,0,0,0)],
]
for case in CASES:
    res=simulate(case)
    emit("        {")
    emit(f"            {len(case)}, {{")
    for (kind,a,b,c,d),exp in zip(case,res):
        emit(f"                {{ {kind}, {a}, {b}, {c}, {d}, {exp}LL }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round259Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round259Vectors.h")
