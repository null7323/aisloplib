// 由 tools/round252_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=设状态(资源,状态) 1=要求(资源,状态)→是否需要屏障 2=提交 3=屏障数
    //       4=冗余数 5=当前状态 6=冒险数(要求写但当前是只读且未提交)
    struct Bp252Op { int kind; int a; int b; long long expected; };
    struct Bp252Case { int opCount; Bp252Op ops[20]; };
    inline constexpr Bp252Case Bp252Cases[] = {
        {
            9, {
                { 1, 0, 1, 1LL },
                { 2, 0, 1, 0LL },
                { 3, 0, 0, 1LL },
                { 0, 0, 2, 0LL },
                { 1, 0, 2, 0LL },
                { 2, 0, 2, 0LL },
                { 3, 0, 0, 1LL },
                { 4, 0, 0, 1LL },
                { 5, 0, 0, 2LL },
            }
        },
        {
            4, {
                { 2, 0, 1, 0LL },
                { 2, 0, 1, 0LL },
                { 4, 0, 0, 1LL },
                { 3, 0, 0, 1LL },
            }
        },
        {
            6, {
                { 0, 1, 1, 0LL },
                { 1, 1, 2, 1LL },
                { 6, 0, 0, 1LL },
                { 2, 1, 2, 0LL },
                { 3, 0, 0, 1LL },
                { 5, 1, 0, 2LL },
            }
        },
        {
            7, {
                { 0, 2, 0, 0LL },
                { 1, 2, 3, 1LL },
                { 2, 2, 3, 0LL },
                { 1, 2, 3, 0LL },
                { 2, 2, 3, 0LL },
                { 3, 0, 0, 1LL },
                { 4, 0, 0, 1LL },
            }
        },
        {
            5, {
                { 0, 3, 5, 0LL },
                { 1, 3, 6, 1LL },
                { 2, 3, 6, 0LL },
                { 5, 3, 0, 6LL },
                { 6, 0, 0, 1LL },
            }
        },
    };

}  // namespace ASL::Test
