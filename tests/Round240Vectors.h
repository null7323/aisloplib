// 由 tools/round240_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct DpCase { int kind; long long width; long long height; int preferred;
                    int maxThreads; int maxGroups; int localX; int localY;
                    int groupsX; int groupsY; int bounds; int valid; long long covered; };
    inline constexpr DpCase DpCases[] = {
        {
            0, 1000LL, 1LL, 256, 1024, 65535, 256, 1, 4, 1, 1, 1, 1024LL
        },
        {
            0, 1024LL, 1LL, 256, 1024, 65535, 256, 1, 4, 1, 0, 1, 1024LL
        },
        {
            0, 100LL, 1LL, 0, 1024, 65535, 256, 1, 1, 1, 1, 1, 256LL
        },
        {
            0, 1000000000LL, 1LL, 256, 1024, 65535, 256, 1, 3906250, 1, 0, 0, 1000000000LL
        },
        {
            1, 1920LL, 1080LL, 16, 1024, 65535, 16, 64, 120, 17, 1, 1, 2088960LL
        },
        {
            1, 100LL, 10LL, 32, 1024, 65535, 32, 10, 4, 1, 1, 1, 1280LL
        },
        {
            1, 64LL, 64LL, 0, 1024, 65535, 256, 4, 1, 16, 1, 1, 16384LL
        },
    };

}  // namespace ASL::Test
