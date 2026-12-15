#!/usr/bin/env python3
"""第 300 轮 oracle：特征缩放（标准化 / 最小-最大）。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round300_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Fs300Case { int rows; int dims; int mode;")
emit("                       float data[24]; float standardized[24]; float minmax[24]; float restored[24]; };")
emit("    inline constexpr Fs300Case Fs300Cases[] = {")
def f(v): return ('%.6ff' % v)

CASES=[
 (3,2,0,[1,10, 2,20, 3,30]),
 (4,3,0,[1,2,3, 4,5,6, 7,8,9, 10,11,12]),
 (3,2,1,[1,10, 2,20, 3,30]),
 (2,4,1,[-1,-2,-3,-4, 1,2,3,4]),
]
def standard(d,rows,dims):
    out=[]
    for j in range(dims):
        vals=[d[i*dims+j] for i in range(rows)]
        m=sum(vals)/rows
        mean_dev=sum((v-m)**2 for v in vals)/rows
        std=mean_dev**0.5
        for i in range(rows):
            out.append((d[i*dims+j]-m)/std if std>0 else 0.0)
    # 按行主序重排
    res=[0.0]*(rows*dims)
    for j in range(dims):
        for i in range(rows): res[i*dims+j]=out[j*rows+i]
    return res
def minmax(d,rows,dims):
    res=[0.0]*(rows*dims)
    for j in range(dims):
        vals=[d[i*dims+j] for i in range(rows)]
        lo=min(vals);hi=max(vals)
        for i in range(rows):
            res[i*dims+j]=(d[i*dims+j]-lo)/(hi-lo) if hi>lo else 0.0
    return res

for rows,dims,mode,d in CASES:
    st=standard(d,rows,dims)
    mm=minmax(d,rows,dims)
    emit("        {")
    emit(f"            {rows}, {dims}, {mode},")
    emit(f"            {{ {', '.join(f(v) for v in d+[0.0]*(24-len(d)))} }},")
    emit(f"            {{ {', '.join(f(v) for v in st+[0.0]*(24-len(st)))} }},")
    emit(f"            {{ {', '.join(f(v) for v in mm+[0.0]*(24-len(mm)))} }},")
    emit(f"            {{ {', '.join(f(v) for v in d+[0.0]*(24-len(d)))} }}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round300Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round300Vectors.h")
