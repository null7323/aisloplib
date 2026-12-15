// 由 tools/round256_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=开始(时间戳) 1=结束(时间戳)→样本纳入 2=样本数 3=总纳秒 4=最小微秒
    //       5=最大微秒 6=中位微秒(排序后 count/2) 7=平均微秒 8=回绕次数
    struct Tp256Op { int kind; long long a; long long expected; };
    struct Tp256Case { int opCount; Tp256Op ops[24]; };
    inline constexpr Tp256Case Tp256Cases[] = {
        {
            13, {
                { 0, 1000LL, 0LL },
                { 1, 3000LL, 0LL },
                { 0, 10000LL, 0LL },
                { 1, 16000LL, 0LL },
                { 0, 20000LL, 0LL },
                { 1, 27000LL, 0LL },
                { 2, 0LL, 3LL },
                { 3, 0LL, 15000LL },
                { 4, 0LL, 2LL },
                { 5, 0LL, 7LL },
                { 6, 0LL, 6LL },
                { 7, 0LL, 5LL },
                { 8, 0LL, 0LL },
            }
        },
        {
            7, {
                { 0, 0LL, 0LL },
                { 1, 0LL, 0LL },
                { 2, 0LL, 1LL },
                { 4, 0LL, 0LL },
                { 5, 0LL, 0LL },
                { 6, 0LL, 0LL },
                { 7, 0LL, 0LL },
            }
        },
        {
            10, {
                { 0, 100LL, 0LL },
                { 1, 50LL, 0LL },
                { 2, 0LL, 1LL },
                { 4, 0LL, 0LL },
                { 3, 0LL, 0LL },
                { 0, 1000LL, 0LL },
                { 1, 1100LL, 0LL },
                { 2, 0LL, 2LL },
                { 4, 0LL, 0LL },
                { 5, 0LL, 0LL },
            }
        },
        {
            22, {
                { 0, 0LL, 0LL },
                { 1, 1000LL, 0LL },
                { 0, 1000LL, 0LL },
                { 1, 3000LL, 0LL },
                { 0, 3000LL, 0LL },
                { 1, 6000LL, 0LL },
                { 0, 6000LL, 0LL },
                { 1, 10000LL, 0LL },
                { 0, 10000LL, 0LL },
                { 1, 15000LL, 0LL },
                { 0, 15000LL, 0LL },
                { 1, 21000LL, 0LL },
                { 0, 21000LL, 0LL },
                { 1, 28000LL, 0LL },
                { 0, 28000LL, 0LL },
                { 1, 36000LL, 0LL },
                { 0, 36000LL, 0LL },
                { 1, 45000LL, 0LL },
                { 2, 0LL, 8LL },
                { 3, 0LL, 44000LL },
                { 8, 0LL, 1LL },
                { 6, 0LL, 6LL },
            }
        },
    };

}  // namespace ASL::Test
