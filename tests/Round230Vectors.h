// 由 tools/round230_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=MakeDispatch(gx,gy,gz,lx,ly,lz)->组数编码 x*10000+y*100+z 
    //       1=总线程数 2=dispatch 合法 3=AlignTo(a,b) 4=绑定合法(slot=a,stride=b) 
    //       5=满足硬件限制(maxThreads=a)
    struct CpOp { int kind; int a; int b; int c; int d; int e; int f; long long expected; };
    struct CpCase { int opCount; CpOp ops[14]; };
    inline constexpr CpCase CpCases[] = {
        {
            7, {
                { 0, 100, 1, 1, 64, 1, 1, 20101 },
                { 1, 0, 0, 0, 0, 0, 0, 128 },
                { 2, 0, 0, 0, 0, 0, 0, 1 },
                { 5, 1024, 0, 0, 0, 0, 0, 1 },
                { 3, 17, 8, 0, 0, 0, 0, 24 },
                { 4, 0, 4, 0, 0, 0, 0, 1 },
                { 4, 8, 4, 0, 0, 0, 0, 0 },
            }
        },
        {
            7, {
                { 0, 129, 65, 33, 8, 8, 4, 170909 },
                { 1, 0, 0, 0, 0, 0, 0, 352512 },
                { 2, 0, 0, 0, 0, 0, 0, 1 },
                { 5, 256, 0, 0, 0, 0, 0, 1 },
                { 0, 0, 0, 0, 8, 8, 4, 0 },
                { 1, 0, 0, 0, 0, 0, 0, 0 },
                { 2, 0, 0, 0, 0, 0, 0, 1 },
            }
        },
        {
            5, {
                { 0, 10, 10, 10, 10, 10, 10, 10101 },
                { 2, 0, 0, 0, 0, 0, 0, 1 },
                { 5, 1024, 0, 0, 0, 0, 0, 1 },
                { 3, 100, 16, 0, 0, 0, 0, 112 },
                { 3, 7, 3, 0, 0, 0, 0, 9 },
            }
        },
    };

}  // namespace ASL::Test
