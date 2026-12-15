// 由 tools/round248_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=加资源(大小,对齐,常驻) 1=加 pass(读掩码,写掩码) 2=编译→1/0
    //       3=屏障数 4=峰值 5=资源 a 的偏移 6=序中第 a 位 7=资源 a 首次使用
    //       8=资源 a 最后使用 9=pass 数
    struct Fg248Op { int kind; long long a; long long b; long long c; long long expected; };
    struct Fg248Case { int opCount; Fg248Op ops[24]; };
    inline constexpr Fg248Case Fg248Cases[] = {
        {
            15, {
                { 0, 256LL, 16LL, 0LL, 0LL },
                { 0, 256LL, 16LL, 0LL, 1LL },
                { 0, 512LL, 16LL, 0LL, 2LL },
                { 1, 0LL, 1LL, 0LL, 0LL },
                { 1, 1LL, 2LL, 0LL, 1LL },
                { 1, 2LL, 0LL, 0LL, 2LL },
                { 2, 0LL, 0LL, 0LL, 1LL },
                { 3, 0LL, 0LL, 0LL, 2LL },
                { 4, 0LL, 0LL, 0LL, 768LL },
                { 5, 0LL, 0LL, 0LL, 0LL },
                { 5, 1LL, 0LL, 0LL, 256LL },
                { 5, 2LL, 0LL, 0LL, 256LL },
                { 6, 0LL, 0LL, 0LL, 0LL },
                { 6, 1LL, 0LL, 0LL, 1LL },
                { 6, 2LL, 0LL, 0LL, 2LL },
            }
        },
        {
            13, {
                { 0, 128LL, 16LL, 0LL, 0LL },
                { 0, 128LL, 16LL, 0LL, 1LL },
                { 1, 0LL, 1LL, 0LL, 0LL },
                { 1, 0LL, 2LL, 0LL, 1LL },
                { 1, 0LL, 4LL, 0LL, 2LL },
                { 2, 0LL, 0LL, 0LL, 1LL },
                { 3, 0LL, 0LL, 0LL, 0LL },
                { 4, 0LL, 0LL, 0LL, 128LL },
                { 7, 0LL, 0LL, 0LL, 0LL },
                { 8, 0LL, 0LL, 0LL, 0LL },
                { 5, 0LL, 0LL, 0LL, 0LL },
                { 5, 1LL, 0LL, 0LL, 0LL },
                { 5, 2LL, 0LL, 0LL, -1LL },
            }
        },
        {
            11, {
                { 0, 64LL, 16LL, 1LL, 0LL },
                { 0, 64LL, 16LL, 0LL, 1LL },
                { 1, 0LL, 1LL, 0LL, 0LL },
                { 1, 1LL, 2LL, 0LL, 1LL },
                { 2, 0LL, 0LL, 0LL, 1LL },
                { 4, 0LL, 0LL, 0LL, 128LL },
                { 5, 0LL, 0LL, 0LL, 0LL },
                { 5, 1LL, 0LL, 0LL, 64LL },
                { 7, 0LL, 0LL, 0LL, 0LL },
                { 8, 0LL, 0LL, 0LL, 1LL },
                { 9, 0LL, 0LL, 0LL, 2LL },
            }
        },
        {
            10, {
                { 0, 100LL, 32LL, 0LL, 0LL },
                { 0, 100LL, 16LL, 0LL, 1LL },
                { 1, 0LL, 1LL, 0LL, 0LL },
                { 1, 1LL, 2LL, 0LL, 1LL },
                { 1, 2LL, 0LL, 0LL, 2LL },
                { 2, 0LL, 0LL, 0LL, 1LL },
                { 4, 0LL, 0LL, 0LL, 224LL },
                { 5, 0LL, 0LL, 0LL, 0LL },
                { 5, 1LL, 0LL, 0LL, 112LL },
                { 3, 0LL, 0LL, 0LL, 2LL },
            }
        },
        {
            8, {
                { 0, 32LL, 16LL, 0LL, 0LL },
                { 0, 32LL, 16LL, 0LL, 1LL },
                { 1, 1LL, 0LL, 0LL, 0LL },
                { 1, 0LL, 1LL, 0LL, 1LL },
                { 2, 0LL, 0LL, 0LL, 0LL },
                { 6, 0LL, 0LL, 0LL, -1LL },
                { 6, 1LL, 0LL, 0LL, -1LL },
                { 3, 0LL, 0LL, 0LL, 0LL },
            }
        },
        {
            9, {
                { 0, 32LL, 16LL, 0LL, 0LL },
                { 0, 32LL, 16LL, 0LL, 1LL },
                { 1, 0LL, 2LL, 0LL, 0LL },
                { 1, 2LL, 3LL, 0LL, 1LL },
                { 1, 3LL, 0LL, 0LL, 2LL },
                { 2, 0LL, 0LL, 0LL, 0LL },
                { 4, 0LL, 0LL, 0LL, 0LL },
                { 3, 0LL, 0LL, 0LL, 0LL },
                { 9, 0LL, 0LL, 0LL, 3LL },
            }
        },
    };

}  // namespace ASL::Test
