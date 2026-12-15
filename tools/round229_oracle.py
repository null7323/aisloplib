#!/usr/bin/env python3
"""第 229 轮 oracle：增量代码生成（FNV-1a 指纹 / 缓存 / 流水线跳过未变更任务）。"""
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('\\','\\\\').replace('"','\\"')+'"'
emit("// 由 tools/round229_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    // kind: 0=指纹(低32位) 1=是否需生成 2=记录 3=结果长度 4=失效 5=缓存数 ")
emit("    //       6=命中数 7=未命中数 8=清空 9=添加任务 10=执行(返回生成数) 11=跳过数")
emit("    struct IgOp { int kind; int path; int fingerprint; const char* text; long long expected; };")
emit("    struct IgCase { int opCount; IgOp ops[16]; };")
emit("    inline constexpr IgCase IgCases[] = {")
def fnv(text):
    h=14695981039346656037
    for b in text.encode('utf-8'):
        h=(h^b)*1099511628211 & ((1<<64)-1)
    return h
def simulate(ops):
    cache={}; tasks=[]; hits=0; misses=0; generated=0; skipped=0; result=[]
    def path(i): return 'p%d'%i
    for kind,p,fp,text in ops:
        if kind==0: result.append(fnv(text)&0xFFFFFFFF)
        elif kind==1:
            e=cache.get(path(p))
            if e is None or e[0]!=fp: misses+=1; result.append(1)
            else: hits+=1; result.append(0)
        elif kind==2:
            cache[path(p)]=(fp,text); result.append(len(cache))
        elif kind==3:
            e=cache.get(path(p)); result.append(len(e[1]) if e else 0)
        elif kind==4:
            if path(p) in cache: del cache[path(p)]; result.append(1)
            else: result.append(0)
        elif kind==5: result.append(len(cache))
        elif kind==6: result.append(hits)
        elif kind==7: result.append(misses)
        elif kind==8:
            cache={}; tasks=[]; hits=0; misses=0; generated=0; skipped=0; result.append(1)
        elif kind==9:
            tasks.append((path(p),fp)); result.append(len(tasks))
        elif kind==10:
            generated=0; skipped=0
            for tp,tfp in tasks:
                e=cache.get(tp)
                if e is None or e[0]!=tfp:
                    out='generated:%d'%tfp
                    cache[tp]=(tfp,out); generated+=1
                else: skipped+=1
            result.append(generated)
        else: result.append(skipped)
    return result

CASES=[
 [(0,0,0,''),(0,0,0,'hello'),(0,0,0,'a'),
  (1,1,100,''),(2,1,100,'output-100'),(1,1,100,''),(1,1,101,''),
  (3,1,0,''),(4,1,0,''),(5,0,0,''),(3,1,0,'')],
 [(9,1,10,''),(9,2,20,''),(10,0,0,''),(11,0,0,''),(3,1,0,''),(3,2,0,''),
  (10,0,0,''),(11,0,0,''),(9,1,99,''),(10,0,0,''),(11,0,0,''),(5,0,0,'')],
 [(8,0,0,''),(5,0,0,''),(6,0,0,''),(7,0,0,''),(9,1,7,''),(10,0,0,''),
  (10,0,0,''),(6,0,0,''),(7,0,0,'')],
]
for ops in CASES:
    res=simulate(ops)
    emit("        {")
    emit(f"            {len(ops)}, {{")
    for (kind,p,fp,text),exp in zip(ops,res):
        emit(f"                {{ {kind}, {p}, {fp}, {cq(text)}, {exp} }},")
    emit("            }")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round229Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round229Vectors.h")
