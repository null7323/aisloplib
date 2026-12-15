// 由 tools/round242_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct MirrorCase { int layout; const char* name; int count; int types[6];
                    const char* names[6]; int length; int checksum; long long hash; };
    inline constexpr MirrorCase MirrorCases[] = {
        {
            0, "Params", 1, { 0, 0, 0, 0, 0, 0 }, { "exposure", "", "", "", "", "" }, 200, 17153, 3810800080
        },
        {
            0, "Params", 2, { 0, 5, 0, 0, 0, 0 }, { "exposure", "origin", "", "", "", "" }, 325, 27560, 3578828125
        },
        {
            0, "Params", 4, { 0, 5, 7, 6, 0, 0 }, { "exposure", "origin", "viewProj", "color", "", "" }, 521, 44061, 3142504060
        },
        {
            1, "Block", 3, { 1, 2, 4, 0, 0, 0 }, { "count", "seed", "uv", "", "", "" }, 328, 27252, 2127431633
        },
        {
            0, "Empty", 0, { 0, 0, 0, 0, 0, 0 }, { "", "", "", "", "", "" }, 67, 5768, 3090552321
        },
    };

}  // namespace ASL::Test
