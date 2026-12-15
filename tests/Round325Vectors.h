// 由 tools/round325_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct Ab325Case { int vertices; int edgeCount; unsigned int edges[24];
                       unsigned int articulation[8]; int artCount;
                       unsigned int bridges[16]; int bridgeCount; };
    inline constexpr Ab325Case Ab325Cases[] = {
        {
            5, 5,
            { 0, 1, 1, 2, 2, 0, 2, 3, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 2u, 3u, 0u, 0u, 0u, 0u, 0u, 0u }, 2,
            { 2u, 3u, 3u, 4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 2
        },
        {
            6, 6,
            { 0, 1, 1, 2, 2, 3, 3, 1, 3, 4, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 1u, 3u, 4u, 0u, 0u, 0u, 0u, 0u }, 3,
            { 0u, 1u, 3u, 4u, 4u, 5u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 3
        },
        {
            4, 3,
            { 0, 1, 1, 2, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 1u, 2u, 0u, 0u, 0u, 0u, 0u, 0u }, 2,
            { 0u, 1u, 1u, 2u, 2u, 3u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 3
        },
        {
            4, 0,
            { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 0,
            { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, 0
        },
    };

}  // namespace ASL::Test
