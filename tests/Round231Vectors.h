// 由 tools/round231_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct CgCase { int language; const char* name; int gx; int gy; int gz;
                    int lx; int ly; int lz; int bindings; int bounds;
                    int length; int checksum; int lineCount; long long hash; };
    inline constexpr CgCase CgCases[] = {
        {
            0, "Clear", 1024, 1, 1, 64, 1, 1, 0, 1, 134, 10300, 5, 2071075201
        },
        {
            0, "Reduce", 256, 256, 1, 8, 8, 1, 2, 1, 191, 15307, 7, 4161981538
        },
        {
            0, "NoGuard", 10, 10, 10, 4, 4, 4, 1, 0, 100, 8409, 5, 2914857892
        },
        {
            1, "clear", 1024, 1, 1, 64, 1, 1, 0, 1, 212, 17665, 6, 2304369972
        },
        {
            1, "reduce", 64, 64, 1, 8, 8, 1, 2, 1, 330, 27531, 8, 2328742374
        },
        {
            2, "clear", 2048, 1, 1, 256, 1, 1, 0, 1, 162, 13108, 4, 1710854321
        },
        {
            2, "scan", 512, 8, 1, 64, 1, 1, 3, 0, 94, 8122, 3, 74712153
        },
    };

}  // namespace ASL::Test
