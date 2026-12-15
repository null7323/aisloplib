#!/usr/bin/env python3
"""第 171 批 oracle：SprintfFormat / DurationFormat / PluralRules / MustacheTemplate。"""
import random
random.seed(1712026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"' + t.replace('"','\\"') + '"'
emit("// 由 tools/round171_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) sprintf 子集：%d %x %s %%
emit("    // sprintf 子集格式化")
emit("    struct SpfCase { const char* format; int i1; const char* s1; const char* expected; };")
emit("    inline constexpr SpfCase SpfCases[] = {")
cases = [
    ("%d", 42, "", "42"),
    ("0x%x", 255, "", "0xff"),
    ("[%s]", 0, "abc", "[abc]"),
    ("%d%%", 7, "", "7%"),
    ("%s=%d", 9, "n", "n=9"),
    ("%%%d%%", 5, "", "%5%"),
]
for fmt,i1,s1,exp in cases:
    emit("        {")
    emit(f"            {cq(fmt)}, {i1}, {cq(s1)}, {cq(exp)}")
    emit("        },")
emit("    };")
emit("")

# 2) 时长格式化：毫秒 -> "1h02m03.456s" 风格
emit("    // 时长格式化")
emit("    struct DurCase { long long millis; const char* expected; };")
emit("    inline constexpr DurCase DurCases[] = {")
def dur(ms):
    neg = ms < 0
    ms = abs(ms)
    h = ms // 3600000; ms %= 3600000
    m = ms // 60000; ms %= 60000
    s = ms // 1000; ms %= 1000
    if h:
        body = f"{h}h{m:02d}m{s:02d}.{ms:03d}s"
    elif m:
        body = f"{m}m{s:02d}.{ms:03d}s"
    else:
        body = f"{s}.{ms:03d}s"
    return ("-" if neg else "") + body
for ms in [0, 456, 1234, 61000, 3661000+23000+456, -2500]:
    emit("        {")
    emit(f'            {ms}LL, {cq(dur(ms))}')
    emit("        },")
emit("    };")
emit("")

# 3) 复数规则：n=1 用单数，否则复数（英语规则）
emit("    // 复数规则")
emit("    struct PlrCase { long long count; const char* expected; };")
emit("    inline constexpr PlrCase PlrCases[] = {")
for n in [0, 1, 2, 5, 11, 21, 100]:
    emit("        {")
    emit(f'            {n}LL, "{ "one" if n == 1 else "many" }"')
    emit("        },")
emit("    };")
emit("")

# 4) Mustache 模板：{{key}} 替换
emit("    // Mustache 模板替换")
emit("    struct MstacheCase { const char* tmpl; const char* key; const char* value; const char* expected; };")
emit("    inline constexpr MstacheCase MstacheCases[] = {")
def mustache(t, k, v):
    return t.replace("{{"+k+"}}", v)
cases = [
    ("Hello, {{name}}!", "name", "World", mustache("Hello, {{name}}!","name","World")),
    ("{{a}}{{a}}", "a", "x", "xx"),
    ("no vars", "a", "x", "no vars"),
    ("[{{k}}]", "k", "", "[]"),
]
for t,k,v,e in cases:
    emit("        {")
    emit(f"            {cq(t)}, {cq(k)}, {cq(v)}, {cq(e)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round171Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round171Vectors.h")
