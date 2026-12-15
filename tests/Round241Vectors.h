// 由 tools/round241_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct RedCase { long long elements; int tpg; int ipt; long long threads;
                     long long groups; int stages; long long shared; int secondPass; };
    struct ScanCase { long long elements; int tpg; int ipt; long long padded;
                      long long groups; int levels; long long tempBytes; int lookback; };
    struct HistCase { int bins; int groups; int limit; long long shared; int fits; };
    inline constexpr RedCase RedCases[] = {
        { 1000000LL, 256, 4, 250000LL, 977LL, 11, 1024LL, 1 },
        { 1024LL, 256, 4, 256LL, 1LL, 1, 1024LL, 0 },
        { 0LL, 256, 4, 0LL, 0LL, 0, 1024LL, 0 },
        { 100LL, 32, 8, 13LL, 1LL, 1, 128LL, 0 },
    };

    inline constexpr ScanCase ScanCases[] = {
        { 1000LL, 256, 4, 1024LL, 1LL, 0, 16LL, 0 },
        { 100000LL, 256, 4, 100352LL, 98LL, 7, 400LL, 1 },
        { 0LL, 256, 4, 0LL, 0LL, 0, 16LL, 0 },
        { 2048LL, 128, 4, 2048LL, 4LL, 2, 16LL, 1 },
    };

    inline constexpr HistCase HistCases[] = {
        { 256, 8, 4096, 1024LL, 1 },
        { 1024, 1, 4096, 4096LL, 1 },
        { 2048, 1, 4096, 8192LL, 0 },
        { 64, 4, 1024, 256LL, 1 },
    };

}  // namespace ASL::Test
