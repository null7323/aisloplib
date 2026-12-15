// 由 tools/round244_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct RaRes { long long size; int align; int first; int last; };
    struct AliasCase { int count; RaRes resources[8]; long long offsets[8]; long long peak; };
    inline constexpr AliasCase AliasCases[] = {
        {
            3, {
                { 100LL, 16, 0, 1 },
                { 100LL, 16, 2, 3 },
                { 100LL, 16, 4, 5 },
            }, {
                0LL, 0LL, 0LL
            }, 112LL
        },
        {
            2, {
                { 64LL, 64, 0, 2 },
                { 64LL, 64, 1, 3 },
            }, {
                0LL, 64LL
            }, 128LL
        },
        {
            2, {
                { 100LL, 16, 0, 2 },
                { 8LL, 8, 1, 3 },
            }, {
                0LL, 104LL
            }, 112LL
        },
        {
            2, {
                { 300LL, 16, 0, 1 },
                { 10LL, 256, 0, 1 },
            }, {
                0LL, 512LL
            }, 528LL
        },
        {
            3, {
                { 16LL, 16, 0, 0 },
                { 32LL, 16, 0, 0 },
                { 64LL, 16, 0, 0 },
            }, {
                0LL, 16LL, 48LL
            }, 112LL
        },
    };

}  // namespace ASL::Test
