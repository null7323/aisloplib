// 由 tools/round325b_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct Fm325Case { int vertices; int edgeCount; int source; int sink; int maxFlow;
                       unsigned int edges[24]; int caps[12]; int costs[12];
                       int flow; int cost; };
    inline constexpr Fm325Case Fm325Cases[] = {
        {
            4, 4, 0, 3, 3,
            { 0, 1, 0, 2, 1, 3, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 2, 3, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 1, 2, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0 },
            3, 10
        },
        {
            3, 3, 0, 2, 2,
            { 0, 1, 1, 2, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 5, 5, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            2, 30
        },
        {
            4, 3, 0, 3, 5,
            { 0, 1, 1, 2, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            1, 3
        },
    };

}  // namespace ASL::Test
