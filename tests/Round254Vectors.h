// 由 tools/round254_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=推进到帧 a 1=分配(大小,对齐)→偏移或 -1 2=驻留字节 3=回收字节
    //       4=活跃分配数 5=回绕次数 6=当前游标 7=能否分配(大小)
    struct Ur254Op { int kind; int a; int b; int expected; };
    struct Ur254Case { long long capacity; int retention; int opCount; Ur254Op ops[20]; };
    inline constexpr Ur254Case Ur254Cases[] = {
        {
            1024LL, 2, 13, {
                { 0, 0LL, 0LL, 0LL },
                { 1, 256LL, 256LL, 0LL },
                { 1, 256LL, 256LL, 256LL },
                { 2, 0LL, 0LL, 512LL },
                { 4, 0LL, 0LL, 2LL },
                { 6, 0LL, 0LL, 512LL },
                { 7, 300LL, 0LL, 1LL },
                { 0, 2LL, 0LL, 0LL },
                { 2, 0LL, 0LL, 0LL },
                { 0, 3LL, 0LL, 0LL },
                { 2, 0LL, 0LL, 0LL },
                { 3, 0LL, 0LL, 512LL },
                { 4, 0LL, 0LL, 0LL },
            }
        },
        {
            1024LL, 1, 11, {
                { 0, 0LL, 0LL, 0LL },
                { 1, 600LL, 1LL, 0LL },
                { 1, 600LL, 1LL, 0LL },
                { 6, 0LL, 0LL, 600LL },
                { 5, 0LL, 0LL, 1LL },
                { 1, 600LL, 1LL, 0LL },
                { 6, 0LL, 0LL, 600LL },
                { 5, 0LL, 0LL, 2LL },
                { 2, 0LL, 0LL, 600LL },
                { 3, 0LL, 0LL, 1200LL },
                { 4, 0LL, 0LL, 1LL },
            }
        },
        {
            1024LL, 4, 8, {
                { 0, 0LL, 0LL, 0LL },
                { 1, 100LL, 0LL, 0LL },
                { 0, 1LL, 0LL, 0LL },
                { 1, 100LL, 0LL, 100LL },
                { 0, 5LL, 0LL, 0LL },
                { 2, 0LL, 0LL, 0LL },
                { 3, 0LL, 0LL, 200LL },
                { 4, 0LL, 0LL, 0LL },
            }
        },
        {
            256LL, 2, 6, {
                { 0, 0LL, 0LL, 0LL },
                { 1, 300LL, 0LL, -1LL },
                { 2, 0LL, 0LL, 0LL },
                { 5, 0LL, 0LL, 1LL },
                { 6, 0LL, 0LL, 0LL },
                { 7, 300LL, 0LL, 0LL },
            }
        },
        {
            512LL, 8, 7, {
                { 0, 0LL, 0LL, 0LL },
                { 1, 64LL, 128LL, 0LL },
                { 1, 64LL, 128LL, 128LL },
                { 1, 64LL, 128LL, 256LL },
                { 6, 0LL, 0LL, 320LL },
                { 2, 0LL, 0LL, 192LL },
                { 4, 0LL, 0LL, 3LL },
            }
        },
    };

}  // namespace ASL::Test
