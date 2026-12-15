// 由 tools/round247_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=分配(大小,对齐)→偏移或 -1 1=释放(偏移)→1/0 2=已用 3=峰值
    //       4=最大空闲块 5=空闲块数 6=碎片率(基点)
    struct HpOp { int kind; long long a; long long b; long long expected; };
    struct HpCase { long long total; int opCount; HpOp ops[20]; };
    inline constexpr HpCase HpCases[] = {
        {
            1024LL, 9, {
                { 0, 256LL, 256LL, 0LL },
                { 0, 256LL, 256LL, 256LL },
                { 2, 0LL, 0LL, 512LL },
                { 3, 0LL, 0LL, 512LL },
                { 4, 0LL, 0LL, 512LL },
                { 5, 0LL, 0LL, 1LL },
                { 0, 512LL, 256LL, 512LL },
                { 4, 0LL, 0LL, 0LL },
                { 5, 0LL, 0LL, 0LL },
            }
        },
        {
            1024LL, 8, {
                { 0, 100LL, 1LL, 0LL },
                { 0, 100LL, 1LL, 100LL },
                { 0, 100LL, 1LL, 200LL },
                { 2, 0LL, 0LL, 300LL },
                { 1, 0LL, 0LL, 1LL },
                { 4, 0LL, 0LL, 724LL },
                { 5, 0LL, 0LL, 2LL },
                { 6, 0LL, 0LL, 1214LL },
            }
        },
        {
            1024LL, 8, {
                { 0, 512LL, 256LL, 0LL },
                { 0, 512LL, 256LL, 512LL },
                { 0, 100LL, 256LL, -1LL },
                { 1, 0LL, 0LL, 1LL },
                { 1, 512LL, 0LL, 1LL },
                { 2, 0LL, 0LL, 0LL },
                { 4, 0LL, 0LL, 1024LL },
                { 5, 0LL, 0LL, 1LL },
            }
        },
        {
            1000LL, 9, {
                { 0, 300LL, 64LL, 0LL },
                { 0, 300LL, 64LL, 320LL },
                { 0, 300LL, 64LL, 640LL },
                { 0, 300LL, 64LL, -1LL },
                { 2, 0LL, 0LL, 900LL },
                { 3, 0LL, 0LL, 900LL },
                { 4, 0LL, 0LL, 60LL },
                { 5, 0LL, 0LL, 3LL },
                { 6, 0LL, 0LL, 4000LL },
            }
        },
        {
            256LL, 7, {
                { 0, 128LL, 128LL, 0LL },
                { 0, 128LL, 128LL, 128LL },
                { 1, 128LL, 0LL, 1LL },
                { 0, 128LL, 128LL, 128LL },
                { 2, 0LL, 0LL, 256LL },
                { 5, 0LL, 0LL, 0LL },
                { 6, 0LL, 0LL, 0LL },
            }
        },
        {
            1024LL, 6, {
                { 0, 0LL, 0LL, -1LL },
                { 0, 2048LL, 0LL, -1LL },
                { 2, 0LL, 0LL, 0LL },
                { 5, 0LL, 0LL, 1LL },
                { 1, 999LL, 0LL, 0LL },
                { 4, 0LL, 0LL, 1024LL },
            }
        },
    };

}  // namespace ASL::Test
