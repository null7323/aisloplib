#!/usr/bin/env python3
"""第 179 批 oracle：分句 / 标题大小写 / 姓名解析 / URL 规范化 / 文本相似度 / 自动换行。"""
import random, re
random.seed(1792026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round179_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) 分句：按 . ! ? 切分，返回句数
emit("    // 分句")
emit("    struct SenNCase { const char* text; int sentenceCount; int firstLength; };")
emit("    inline constexpr SenNCase SenNCases[] = {")
def sentences(t):
    parts=[p.strip() for p in re.split(r'[.!?]+', t) if p.strip()]
    return parts
for t in ["Hello world. How are you? I am fine!", "One two three", "A. B. C.", "No punctuation here"]:
    s=sentences(t)
    emit("        {")
    emit(f"            {cq(t)}, {len(s)}, {len(s[0]) if s else 0}")
    emit("        },")
emit("    };")
emit("")

# 2) 标题大小写：每词首字母大写，保留小词（a/an/the/of/in/on/at/to）
emit("    // 标题大小写")
emit("    struct TitNCase { const char* input; const char* expected; };")
emit("    inline constexpr TitNCase TitNCases[] = {")
SMALL={'a','an','the','of','in','on','at','to','and','or','for'}
def title_case(t):
    words=t.split(' ')
    out=[]
    for i,w in enumerate(words):
        if not w: out.append(w); continue
        lw=w.lower()
        if i>0 and lw in SMALL: out.append(lw)
        else: out.append(w[0].upper()+w[1:].lower())
    return ' '.join(out)
for t in ["the quick brown fox","a tale of two cities","war and peace","hello world"]:
    emit("        {")
    emit(f"            {cq(t)}, {cq(title_case(t))}")
    emit("        },")
emit("    };")
emit("")

# 3) 姓名解析：拆成 first/last
emit("    // 姓名解析")
emit("    struct NamNCase { const char* full; const char* first; const char* last; };")
emit("    inline constexpr NamNCase NamNCases[] = {")
for full,first,last in [("John Smith","John","Smith"),("Mary Jane Watson","Mary Jane","Watson"),("Cher","Cher",""),("van Gogh Vincent","van Gogh","Vincent")]:
    emit("        {")
    emit(f"            {cq(full)}, {cq(first)}, {cq(last)}")
    emit("        },")
emit("    };")
emit("")

# 4) URL 规范化：小写 scheme/host，去默认端口，去末尾 /
emit("    // URL 规范化")
emit("    struct UrlNCase { const char* input; const char* expected; };")
emit("    inline constexpr UrlNCase UrlNCases[] = {")
def normalize_url(u):
    u=u.strip()
    m=re.match(r'^([A-Za-z][A-Za-z0-9+.-]*)://([^/:]+)(?::(\d+))?(/.*)?$', u)
    if not m: return u
    scheme=m.group(1).lower()
    host=m.group(2).lower()
    port=m.group(3)
    path=m.group(4) or ""
    if port and ((scheme=="http" and port=="80") or (scheme=="https" and port=="443")):
        port=None
    netloc=host+(":"+port if port else "")
    if path=="/": path=""
    return f"{scheme}://{netloc}{path}"
for u in ["HTTP://Example.COM:80/","https://Example.com:443/a/b","http://example.com/path/","ftp://Host:21/x"]:
    emit("        {")
    emit(f"            {cq(u)}, {cq(normalize_url(u))}")
    emit("        },")
emit("    };")
emit("")

# 5) 文本相似度：Levenshtein 距离与相似率
emit("    // 文本相似度")
emit("    struct SimNCase { const char* a; const char* b; int distance; };")
emit("    inline constexpr SimNCase SimNCases[] = {")
def lev(a,b):
    m,n=len(a),len(b)
    dp=[[0]*(n+1) for _ in range(m+1)]
    for i in range(m+1): dp[i][0]=i
    for j in range(n+1): dp[0][j]=j
    for i in range(1,m+1):
        for j in range(1,n+1):
            cost=0 if a[i-1]==b[j-1] else 1
            dp[i][j]=min(dp[i-1][j]+1, dp[i][j-1]+1, dp[i-1][j-1]+cost)
    return dp[m][n]
for a,b in [("kitten","sitting"),("flaw","lawn"),("abc","abc"),("","abc")]:
    emit("        {")
    emit(f"            {cq(a)}, {cq(b)}, {lev(a,b)}")
    emit("        },")
emit("    };")
emit("")

# 6) 自动换行：按宽度切词
emit("    // 自动换行")
emit("    struct WrapNCase { const char* text; int width; int lineCount; int maxLineLength; };")
emit("    inline constexpr WrapNCase WrapNCases[] = {")
def wrap(t,w):
    words=t.split()
    lines=[]; cur=""
    for word in words:
        if not cur: cur=word
        elif len(cur)+1+len(word)<=w: cur+=" "+word
        else: lines.append(cur); cur=word
    if cur: lines.append(cur)
    return lines
for t,w in [("the quick brown fox jumps",10),("a bb ccc dddd",5),("one",3),("aaa bbb ccc",3)]:
    lines=wrap(t,w)
    emit("        {")
    emit(f"            {cq(t)}, {w}, {len(lines)}, {max((len(l) for l in lines), default=0)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round179Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round179Vectors.h")
