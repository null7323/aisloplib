// 由 tools/round264_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=添加(优先级 a, 依赖索引 b, 成本 c) 1=调度→条数 2=序中第 a 位
    //       3=总成本 4=跳过次数 5=最高优先级任务的注册下标
    struct Qs264Op { int kind; unsigned int a,b,c; long long expected; };
    struct Qs264Case { int opCount; Qs264Op ops[16]; };
    inline constexpr Qs264Case Qs264Cases[] = {
        {
            10, {
                { 0u, 1u, 4294967295u, 10u, 1LL },
                { 0u, 3u, 4294967295u, 20u, 1LL },
                { 0u, 2u, 0u, 30u, 1LL },
                { 1u, 0u, 0u, 0u, 3LL },
                { 2u, 0u, 0u, 0u, 1LL },
                { 2u, 1u, 0u, 0u, 0LL },
                { 2u, 2u, 0u, 0u, 2LL },
                { 3u, 0u, 0u, 0u, 60LL },
                { 4u, 0u, 0u, 0u, 2LL },
                { 5u, 0u, 0u, 0u, 1LL },
            }
        },
        {
            8, {
                { 0u, 5u, 4294967295u, 1u, 1LL },
                { 0u, 1u, 4294967295u, 2u, 1LL },
                { 0u, 1u, 4294967295u, 3u, 1LL },
                { 1u, 0u, 0u, 0u, 3LL },
                { 2u, 0u, 0u, 0u, 0LL },
                { 2u, 1u, 0u, 0u, 1LL },
                { 2u, 2u, 0u, 0u, 2LL },
                { 5u, 0u, 0u, 0u, 0LL },
            }
        },
        {
            5, {
                { 0u, 1u, 1u, 5u, 1LL },
                { 0u, 1u, 0u, 5u, 1LL },
                { 1u, 0u, 0u, 0u, 0LL },
                { 2u, 0u, 0u, 0u, -1LL },
                { 5u, 0u, 0u, 0u, 0LL },
            }
        },
        {
            5, {
                { 1u, 0u, 0u, 0u, 0LL },
                { 2u, 0u, 0u, 0u, -1LL },
                { 3u, 0u, 0u, 0u, 0LL },
                { 4u, 0u, 0u, 0u, 0LL },
                { 5u, 0u, 0u, 0u, -1LL },
            }
        },
        {
            11, {
                { 0u, 2u, 4294967295u, 7u, 1LL },
                { 0u, 0u, 0u, 3u, 1LL },
                { 0u, 1u, 1u, 4u, 1LL },
                { 0u, 3u, 0u, 9u, 1LL },
                { 1u, 0u, 0u, 0u, 4LL },
                { 2u, 0u, 0u, 0u, 0LL },
                { 2u, 1u, 0u, 0u, 3LL },
                { 2u, 2u, 0u, 0u, 1LL },
                { 2u, 3u, 0u, 0u, 2LL },
                { 3u, 0u, 0u, 0u, 23LL },
                { 4u, 0u, 0u, 0u, 5LL },
            }
        },
    };

}  // namespace ASL::Test
