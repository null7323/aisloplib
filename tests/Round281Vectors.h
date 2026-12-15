// 由 tools/round281_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct Bp281Case { int bits; int count; unsigned int values[8]; unsigned char packed[8];
                       unsigned int unpacked[8]; int popcount; int rank[4]; int packedBytes; };
    inline constexpr Bp281Case Bp281Cases[] = {
        {
            3, 8,
            { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u },
            { 136u, 198u, 250u, 0u, 0u, 0u, 0u, 0u },
            { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u },
            12, { 0, 0, 2, 12 }, 3
        },
        {
            5, 8,
            { 31u, 0u, 17u, 1u, 30u, 2u, 29u, 3u },
            { 31u, 196u, 224u, 69u, 31u, 0u, 0u, 0u },
            { 31u, 0u, 17u, 1u, 30u, 2u, 29u, 3u },
            19, { 0, 3, 5, 19 }, 5
        },
        {
            1, 8,
            { 1u, 0u, 1u, 1u, 0u, 0u, 1u, 0u },
            { 77u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
            { 1u, 0u, 1u, 1u, 0u, 0u, 1u, 0u },
            4, { 0, 2, 4, 4 }, 1
        },
        {
            8, 8,
            { 255u, 0u, 128u, 1u, 64u, 2u, 32u, 3u },
            { 255u, 0u, 128u, 1u, 64u, 2u, 32u, 3u },
            { 255u, 0u, 128u, 1u, 64u, 2u, 32u, 3u },
            15, { 0, 3, 8, 15 }, 8
        },
    };

}  // namespace ASL::Test
