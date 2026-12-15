// 由 tools/round226_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=添加源(arg1=编号, content=源码) 1=是否有包含 2=是否有环 3=拓扑排序 
    //       4=拓扑序第 arg1 项(返回路径编号) 5=传递闭包大小 6=include 数 7=源文件数
    struct IaOp { int kind; int arg1; int arg2; const char* content; int expected; };
    struct IaCase { int opCount; IaOp ops[16]; };
    inline constexpr IaCase IaCases[] = {
        {
            15, {
                { 0, 0, 0, "#include \"h1.h\"\n#include \"h2.h\"\n", 1 },
                { 0, 1, 0, "#include \"h3.h\"\n", 1 },
                { 0, 2, 0, "#include \"h3.h\"\n", 1 },
                { 0, 3, 0, "", 1 },
                { 7, 0, 0, "", 4 },
                { 6, 0, 0, "", 4 },
                { 1, 0, 1, "", 1 },
                { 1, 0, 3, "", 0 },
                { 2, 0, 0, "", 0 },
                { 3, 0, 0, "", 1 },
                { 4, 0, 0, "", 3 },
                { 4, 1, 0, "", 1 },
                { 4, 2, 0, "", 2 },
                { 4, 3, 0, "", 0 },
                { 5, 0, 0, "", 3 },
            }
        },
        {
            5, {
                { 0, 0, 0, "#include \"h1.h\"\n", 1 },
                { 0, 1, 0, "#include \"h0.h\"\n", 1 },
                { 2, 0, 0, "", 1 },
                { 3, 0, 0, "", 0 },
                { 7, 0, 0, "", 2 },
            }
        },
        {
            9, {
                { 0, 0, 0, "#include <h1.h>\n", 1 },
                { 0, 1, 0, "", 1 },
                { 6, 0, 0, "", 1 },
                { 3, 0, 0, "", 1 },
                { 4, 0, 0, "", 0 },
                { 4, 1, 0, "", 1 },
                { 5, 0, 0, "", 0 },
                { 0, 0, 0, "", 0 },
                { 7, 0, 0, "", 2 },
            }
        },
    };

}  // namespace ASL::Test
