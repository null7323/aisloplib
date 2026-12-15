// 由 tools/round257_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct Sb257Case { int language; int layout; const char* name; int count; int types[6];
                       const char* names[6]; int length; int checksum; long long hash; };
    inline constexpr Sb257Case Sb257Cases[] = {
        {
            0, 0, "Frame", 2, { 0, 5, 0, 0, 0, 0 }, { "exposure", "origin", "", "", "", "" }, 92, 7582, 352267533
        },
        {
            1, 1, "Block", 3, { 1, 2, 4, 0, 0, 0 }, { "count", "seed", "uv", "", "", "" }, 71, 5740, 4160553277
        },
        {
            2, 2, "Params", 4, { 0, 5, 7, 6, 0, 0 }, { "exposure", "origin", "viewProj", "color", "", "" }, 150, 11218, 2539053301
        },
        {
            0, 0, "Empty", 0, { 0, 0, 0, 0, 0, 0 }, { "", "", "", "", "", "" }, 19, 1629, 2375788402
        },
        {
            1, 0, "Padded", 2, { 0, 6, 0, 0, 0, 0 }, { "x", "color", "", "", "", "" }, 78, 6261, 2203194694
        },
    };

}  // namespace ASL::Test
