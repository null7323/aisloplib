#!/usr/bin/env python3
"""第 324 批 oracle（二）：WordPiece 贪心最长匹配分词。"""
out=[]
def emit(s=""): out.append(s)
emit("// 由 tools/round324b_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")
emit("    struct Wp324Case { int pieceCount; const char* pieces[12];")
emit("                       const char* word; int ids[12]; int idCount; };")
emit("    inline constexpr Wp324Case Wp324Cases[] = {")

def encode(word,pieces):
    ids=[]
    start=0
    while start<len(word):
        best=None;bestLen=0
        end=len(word)
        while end>start:
            sub=word[start:end]
            token=sub if start==0 else '##'+sub
            if token in pieces:
                best=pieces[token];bestLen=end-start;break
            end-=1
        if best is None:
            return [0],1
        ids.append(best);start+=bestLen
    return ids,len(ids)

CASES=[
 (["[UNK]","ab","##c","a","##b","d","##e"],"abc"),
 (["[UNK]","ab","##c","a","##b","d","##e"],"abd"),
 (["[UNK]","ab","##c","a","##b","d","##e"],"axyz"),
 (["[UNK]","a","##b","##c"],"abc"),
 (["[UNK]","a","##b","##c"],""),
 (["[UNK]","hello","##world"],"helloworld"),
]
for pieces,word in CASES:
    ids,n=encode(word,{p:i for i,p in enumerate(pieces)})
    emit("        {")
    emit(f"            {len(pieces)}, {{ {', '.join('\"'+p+'\"' for p in pieces+['']*(12-len(pieces)))} }},")
    emit(f"            \"{word}\", {{ {', '.join(str(v) for v in ids+[0]*(12-len(ids)))} }}, {n}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round324bVectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round324bVectors.h")
