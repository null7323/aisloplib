// 由 tools/round249_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=分析(flops,bytes,峰值GFLOPs,带宽GBps) 1=计算耗时 2=访存耗时
    //       3=下界 4=瓶颈(0平衡/1算力/2带宽) 5=算术强度(x1000) 6=达成率
    struct Rf249Op { int kind; long long a; long long b; int c; int d; long long expected; };
    struct Rf249Case { int opCount; Rf249Op ops[12]; };
    inline constexpr Rf249Case Rf249Cases[] = {
        {
            7, {
                { 0, 1000000LL, 4000000LL, 10, 1000, 0LL },
                { 1, 0LL, 0LL, 0, 0, 100LL },
                { 2, 0LL, 0LL, 0, 0, 4LL },
                { 3, 0LL, 0LL, 0, 0, 100LL },
                { 4, 0LL, 0LL, 0, 0, 1LL },
                { 5, 0LL, 0LL, 0, 0, 250LL },
                { 6, 1000LL, 0LL, 0, 0, 1000LL },
            }
        },
        {
            6, {
                { 0, 5000000LL, 1000000LL, 20, 500, 0LL },
                { 1, 0LL, 0LL, 0, 0, 250LL },
                { 2, 0LL, 0LL, 0, 0, 2LL },
                { 3, 0LL, 0LL, 0, 0, 250LL },
                { 4, 0LL, 0LL, 0, 0, 1LL },
                { 5, 0LL, 0LL, 0, 0, 5000LL },
            }
        },
        {
            6, {
                { 0, 2000000LL, 2000000LL, 10, 200, 0LL },
                { 1, 0LL, 0LL, 0, 0, 200LL },
                { 2, 0LL, 0LL, 0, 0, 10LL },
                { 4, 0LL, 0LL, 0, 0, 1LL },
                { 5, 0LL, 0LL, 0, 0, 1000LL },
                { 6, 2500LL, 0LL, 0, 0, 800LL },
            }
        },
        {
            6, {
                { 0, 1000LL, 0LL, 10, 100, 0LL },
                { 1, 0LL, 0LL, 0, 0, 0LL },
                { 2, 0LL, 0LL, 0, 0, 0LL },
                { 3, 0LL, 0LL, 0, 0, 0LL },
                { 4, 0LL, 0LL, 0, 0, 0LL },
                { 5, 0LL, 0LL, 0, 0, 0LL },
            }
        },
        {
            6, {
                { 0, 0LL, 1000LL, 10, 100, 0LL },
                { 1, 0LL, 0LL, 0, 0, 0LL },
                { 2, 0LL, 0LL, 0, 0, 0LL },
                { 3, 0LL, 0LL, 0, 0, 0LL },
                { 4, 0LL, 0LL, 0, 0, 0LL },
                { 5, 0LL, 0LL, 0, 0, 0LL },
            }
        },
        {
            5, {
                { 0, 1000000LL, 1000LL, 0, 0, 0LL },
                { 1, 0LL, 0LL, 0, 0, 0LL },
                { 2, 0LL, 0LL, 0, 0, 0LL },
                { 4, 0LL, 0LL, 0, 0, 0LL },
                { 6, 0LL, 0LL, 0, 0, 0LL },
            }
        },
    };

}  // namespace ASL::Test
