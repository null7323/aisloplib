// 由 tools/round221_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=注册单例(value=arg) 1=注册工厂(dep=arg,delta=extra) 
    //       2=注册外部实例(index=arg) 3=解析 4=注册数 5=是否注册 6=注册瞬态工厂
    struct ServiceRegOp { int kind; int key; int arg; int extra; int expected; };
    struct ServiceRegCase { int opCount; ServiceRegOp ops[16]; };
    inline constexpr ServiceRegCase ServiceRegCases[] = {
        {
            6, {
                { 0, 0, 5, 0, 1 },
                { 0, 0, 9, 0, 0 },
                { 3, 0, 0, 0, 5 },
                { 4, 0, 0, 0, 1 },
                { 5, 0, 0, 0, 1 },
                { 5, 1, 0, 0, 0 },
            }
        },
        {
            9, {
                { 0, 0, 10, 0, 1 },
                { 1, 1, 0, 1, 1 },
                { 1, 2, 1, 2, 1 },
                { 3, 2, 0, 0, 13 },
                { 3, 1, 0, 0, 11 },
                { 1, 3, 4, 7, 1 },
                { 1, 4, 3, 7, 1 },
                { 3, 3, 0, 0, 14 },
                { 3, 4, 0, 0, 7 },
            }
        },
        {
            7, {
                { 2, 0, 1, 0, 1 },
                { 6, 1, 0, 3, 1 },
                { 3, 0, 0, 0, 101 },
                { 3, 1, 0, 0, 104 },
                { 4, 0, 0, 0, 2 },
                { 3, 9, 0, 0, -1 },
                { 5, 1, 0, 0, 1 },
            }
        },
    };

}  // namespace ASL::Test
