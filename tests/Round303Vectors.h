// 由 tools/round303_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct Cc303Case { int width; int height; int eight; unsigned char mask[36];
                       unsigned int labels[36]; int components; unsigned int areas[6]; };
    inline constexpr Cc303Case Cc303Cases[] = {
        {
            6, 6, 0,
            { 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0 },
            { 1u, 1u, 0u, 0u, 2u, 2u, 1u, 1u, 0u, 0u, 2u, 0u, 0u, 0u, 3u, 0u, 0u, 0u, 0u, 0u, 3u, 3u, 0u, 0u, 4u, 0u, 0u, 0u, 0u, 5u, 4u, 0u, 0u, 0u, 0u, 0u },
            5, { 4u, 3u, 3u, 2u, 1u, 0u }
        },
        {
            6, 6, 1,
            { 1, 0, 0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1 },
            { 1u, 0u, 0u, 0u, 0u, 1u, 0u, 1u, 0u, 0u, 1u, 0u, 0u, 0u, 1u, 1u, 0u, 0u, 0u, 0u, 1u, 0u, 0u, 0u, 0u, 1u, 0u, 0u, 2u, 0u, 1u, 0u, 0u, 0u, 0u, 2u },
            2, { 9u, 2u, 0u, 0u, 0u, 0u }
        },
        {
            4, 4, 1,
            { 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 1u, 1u, 0u, 0u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
            1, { 12u, 0u, 0u, 0u, 0u, 0u }
        },
    };

}  // namespace ASL::Test
