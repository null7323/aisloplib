// 由 tools/round192_oracle.py 生成，请勿手改。
// 真值：股票交易用指数枚举非重叠交易区间；多数元素用字典计数；
//       加油站用逐起点模拟 + 前缀亏空。
// 重新生成：python tools/round192_oracle.py
#pragma once

namespace ASL::Test
{
    struct Round192StockCase final
    {
        const char* Name;
        unsigned int Count;
        long long Prices[32];
        unsigned int K;
        long long Fee;
        long long One;
        long long Unlimited;
        long long AtMostK;
        long long Cooldown;
        long long FeeProfit;
    };

    struct Round192MajorityCase final
    {
        const char* Name;
        unsigned int Count;
        long long Data[32];
        int HasMajority;
        long long Majority;
        unsigned int ThirdCount;
        long long ThirdValues[2];
    };

    struct Round192GasCase final
    {
        const char* Name;
        unsigned int Count;
        long long Gas[16];
        long long Cost[16];
        unsigned long long Start;
        long long MinFuel;
    };

    inline constexpr Round192StockCase Round192StockCases[] = {
        { "classic", 6u, { 7, 1, 5, 3, 6, 4 }, 2u, 0, 5, 7, 7, 5, 7 },
        { "increasing", 5u, { 1, 2, 3, 4, 5 }, 3u, 0, 4, 4, 4, 4, 4 },
        { "decreasing", 5u, { 7, 6, 4, 3, 1 }, 2u, 0, 0, 0, 0, 0, 0 },
        { "single", 1u, { 5 }, 1u, 0, 0, 0, 0, 0, 0 },
        { "two", 2u, { 1, 5 }, 1u, 0, 4, 4, 4, 4, 4 },
        { "two-down", 2u, { 5, 1 }, 1u, 0, 0, 0, 0, 0, 0 },
        { "cooldown", 5u, { 1, 2, 3, 0, 2 }, 2u, 0, 2, 4, 4, 3, 4 },
        { "fee", 6u, { 1, 3, 2, 8, 4, 9 }, 4u, 2, 8, 13, 13, 8, 8 },
        { "big-fee", 6u, { 1, 4, 2, 8, 4, 9 }, 4u, 10, 8, 14, 14, 8, 0 },
        { "k-one", 8u, { 3, 3, 5, 0, 0, 3, 1, 4 }, 1u, 0, 4, 8, 4, 6, 8 },
        { "k-zero", 4u, { 1, 5, 3, 8 }, 0u, 0, 7, 9, 0, 7, 9 },
        { "flat", 4u, { 2, 2, 2, 2 }, 2u, 0, 0, 0, 0, 0, 0 },
        { "zeros", 3u, { 0, 0, 0 }, 2u, 0, 0, 0, 0, 0, 0 },
        { "empty", 0u, {  }, 2u, 0, 0, 0, 0, 0, 0 },
        { "k-large", 3u, { 1, 2, 3 }, 9u, 0, 2, 2, 2, 2, 2 },
        { "wave", 5u, { 2, -1, 2, -1, 2 }, 2u, 0, 3, 6, 6, 3, 6 },
        { "negative", 3u, { -3, -1, -5 }, 1u, 0, 2, 2, 2, 2, 2 },
        { "fee-tiny", 4u, { 1, 3, 2, 8 }, 3u, 1, 7, 8, 8, 7, 6 },
    };

    inline constexpr Round192MajorityCase Round192MajorityCases[] = {
        { "classic", 4u, { 1, 2, 1, 1 }, 1, 1, 1u, { 1, 0 } },
        { "no-majority", 5u, { 1, 1, 2, 2, 3 }, 0, 0, 2u, { 1, 2 } },
        { "three", 3u, { 3, 2, 3 }, 1, 3, 1u, { 3, 0 } },
        { "single", 1u, { 1 }, 1, 1, 1u, { 1, 0 } },
        { "empty", 0u, {  }, 0, 0, 0u, { 0, 0 } },
        { "split-seven", 7u, { 1, 1, 1, 2, 2, 3, 3 }, 0, 0, 1u, { 1, 0 } },
        { "heavy", 7u, { 4, 4, 4, 4, 1, 2, 3 }, 1, 4, 1u, { 4, 0 } },
        { "negative", 4u, { -1, -1, -1, 2 }, 1, -1, 1u, { -1, 0 } },
        { "distinct", 3u, { 1, 2, 3 }, 0, 0, 0u, { 0, 0 } },
        { "two-thirds", 4u, { 1, 1, 2, 2 }, 0, 0, 2u, { 1, 2 } },
        { "no-third", 6u, { 5, 5, 6, 6, 7, 7 }, 0, 0, 0u, { 0, 0 } },
        { "six", 6u, { 1, 2, 1, 3, 1, 4 }, 0, 0, 1u, { 1, 0 } },
        { "both-third", 8u, { 9, 9, 9, 1, 1, 1, 5, 5 }, 0, 0, 2u, { 1, 9 } },
        { "all-same", 4u, { 8, 8, 8, 8 }, 1, 8, 1u, { 8, 0 } },
    };

    inline constexpr Round192GasCase Round192GasCases[] = {
        { "classic", 5u, { 1, 2, 3, 4, 5 }, { 3, 4, 5, 1, 2 }, 3ull, 6 },
        { "unreachable", 3u, { 2, 3, 4 }, { 3, 4, 3 }, 18446744073709551615ull, 2 },
        { "wrap", 5u, { 5, 1, 2, 3, 4 }, { 4, 4, 1, 5, 1 }, 4ull, 3 },
        { "zeros", 3u, { 0, 0, 0 }, { 0, 0, 0 }, 0ull, 0 },
        { "single", 1u, { 3 }, { 3 }, 0ull, 0 },
        { "single-short", 1u, { 2 }, { 3 }, 18446744073709551615ull, 1 },
        { "prefix", 6u, { 4, 5, 2, 6, 5, 3 }, { 3, 3, 5, 4, 3, 4 }, 0ull, 0 },
        { "middle", 4u, { 5, 8, 2, 8 }, { 6, 5, 6, 6 }, 3ull, 2 },
        { "empty", 0u, {  }, {  }, 18446744073709551615ull, 0 },
        { "start-zero-cost", 3u, { 0, 1, 2 }, { 0, 1, 2 }, 0ull, 0 },
        { "last", 4u, { 1, 1, 1, 10 }, { 1, 1, 1, 1 }, 0ull, 0 },
        { "negative", 3u, { -1, 5, 2 }, { 1, 1, 1 }, 1ull, 2 },
    };
}
