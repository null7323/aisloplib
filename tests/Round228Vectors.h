// 由 tools/round228_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=注册f0(10) 1=注册f1(20) 2=注册绑定add 3=注册大捕获 
    //       4=调用(name, argcount=arg) 5=注销 6=是否注册 7=注册数 8=是否内联存储
    struct HbOp { int kind; int name; int arg; int expected; };
    struct HbCase { int opCount; HbOp ops[16]; };
    inline constexpr HbCase HbCases[] = {
        {
            12, {
                { 0, 0, 0, 1 },
                { 1, 1, 0, 1 },
                { 4, 0, 3, 10 },
                { 4, 1, 0, 20 },
                { 6, 0, 0, 1 },
                { 7, 0, 0, 2 },
                { 8, 0, 0, 1 },
                { 8, 1, 0, 1 },
                { 5, 0, 0, 1 },
                { 4, 0, 0, -1 },
                { 7, 0, 0, 1 },
                { 6, 9, 0, 0 },
            }
        },
        {
            5, {
                { 2, 2, 0, 1 },
                { 4, 2, 2, 3 },
                { 4, 2, 1, -1 },
                { 8, 2, 0, 1 },
                { 6, 2, 0, 1 },
            }
        },
        {
            6, {
                { 3, 3, 0, 1 },
                { 4, 3, 0, 40 },
                { 8, 3, 0, 0 },
                { 7, 0, 0, 1 },
                { 5, 3, 0, 1 },
                { 4, 3, 0, -1 },
            }
        },
    };

}  // namespace ASL::Test
