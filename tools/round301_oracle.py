#!/usr/bin/env python3
"""第 301 轮 oracle：积分图（和表/平方和表、矩形查询、均值与方差）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round301_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Ii301Case { int width; int height; float image[16]; float integral[25]; float squared[25];")
emit("                       int queries[24]; float sums[6]; float means[6]; float variances[6]; };")
emit("    inline constexpr Ii301Case Ii301Cases[] = {")
def f(v): return ('%.6ff' % v)
def pad(x,n): return x+[0.0]*max(0,n-len(x))

CASES=[
 (4,4,[float(i+1) for i in range(16)],[(0,0,4,4),(1,1,3,3),(0,0,2,2),(2,1,4,3),(1,0,2,2),(3,2,4,4)]),
 (3,3,[1,-2,3, 4,5,-6, 7,8,9],[(0,0,3,3),(1,1,2,2),(0,0,2,2),(1,0,3,2),(2,1,3,3),(0,2,1,3)]),
 (4,2,[0.5,1.5,2.5,3.5, 4.5,5.5,6.5,7.5],[(0,0,4,2),(1,0,3,1),(0,0,2,2),(2,0,4,2),(1,1,2,2),(3,1,4,2)]),
]
for w,h,img,QUERIES in CASES:
    integral=[0.0]*((w+1)*(h+1))
    squared=[0.0]*((w+1)*(h+1))
    for y in range(h):
        for x in range(w):
            v=img[y*w+x]
            integral[(y+1)*(w+1)+(x+1)]=v+integral[y*(w+1)+(x+1)]+integral[(y+1)*(w+1)+x]-integral[y*(w+1)+x]
            squared[(y+1)*(w+1)+(x+1)]=v*v+squared[y*(w+1)+(x+1)]+squared[(y+1)*(w+1)+x]-squared[y*(w+1)+x]
    sums=[];means=[];vars_=[]
    for (x0,y0,x1,y1) in QUERIES:
        s=integral[y1*(w+1)+x1]-integral[y0*(w+1)+x1]-integral[y1*(w+1)+x0]+integral[y0*(w+1)+x0]
        sq=squared[y1*(w+1)+x1]-squared[y0*(w+1)+x1]-squared[y1*(w+1)+x0]+squared[y0*(w+1)+x0]
        n=(x1-x0)*(y1-y0)
        mean=s/n if n else 0.0
        var=(sq/n)-mean*mean if n else 0.0
        sums.append(s);means.append(mean);vars_.append(var)
    emit("        {")
    emit(f"            {w}, {h},")
    emit(f"            {{ {', '.join(f(v) for v in pad(img,16))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(integral,25))} }},")
    emit(f"            {{ {', '.join(f(v) for v in pad(squared,25))} }},")
    emit(f"            {{ {', '.join(str(v) for v in [x for q in QUERIES for x in q])} }},")
    emit(f"            {{ {', '.join(f(v) for v in sums)} }},")
    emit(f"            {{ {', '.join(f(v) for v in means)} }},")
    emit(f"            {{ {', '.join(f(v) for v in vars_)} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round301Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round301Vectors.h")
