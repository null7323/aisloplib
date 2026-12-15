// 由 tools/round172_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // CIDR 网段
    struct CidrVCase { const char* text; unsigned int network; int prefix; unsigned int broadcast; long long hostCount; };
    inline constexpr CidrVCase CidrVCases[] = {
        {
            "192.168.1.0/24", 3232235776u, 24, 3232236031u, 254LL
        },
        {
            "10.0.0.0/8", 167772160u, 8, 184549375u, 16777214LL
        },
        {
            "172.16.5.0/22", 2886730752u, 22, 2886731775u, 1022LL
        },
        {
            "0.0.0.0/0", 0u, 0, 4294967295u, 4294967294LL
        },
        {
            "192.168.1.1/32", 3232235777u, 32, 3232235777u, 1LL
        },
    };

    // MAC 地址
    struct MacVCase { unsigned char bytes[6]; const char* colon; const char* dash; unsigned long long numeric; int isMulticast; int isLocal; };
    inline constexpr MacVCase MacVCases[] = {
        {
            { 0, 26, 43, 60, 77, 94 }, "00:1a:2b:3c:4d:5e", "00-1a-2b-3c-4d-5e", 112394521950ull, 0, 0
        },
        {
            { 255, 255, 255, 255, 255, 255 }, "ff:ff:ff:ff:ff:ff", "ff-ff-ff-ff-ff-ff", 281474976710655ull, 1, 1
        },
        {
            { 1, 0, 94, 0, 0, 1 }, "01:00:5e:00:00:01", "01-00-5e-00-00-01", 1101088686081ull, 1, 0
        },
        {
            { 2, 17, 34, 51, 68, 85 }, "02:11:22:33:44:55", "02-11-22-33-44-55", 2272611484757ull, 0, 1
        },
    };

    // RTT 估计
    struct RttvOp { int kind; int sample; int expectedSrtt; int expectedRttvar; };
    struct RttvCase { int opCount; RttvOp ops[12]; };
    inline constexpr RttvCase RttvCases[] = {
        {
            8, { { 0, 148, 148, 74 }, { 0, 65, 137, 76 }, { 0, 78, 129, 71 }, { 0, 237, 142, 80 }, { 0, 315, 163, 103 }, { 0, 193, 166, 84 }, { 0, 464, 203, 137 }, { 0, 190, 201, 106 } }
        },
        {
            8, { { 0, 369, 369, 184 }, { 0, 175, 344, 186 }, { 0, 25, 304, 219 }, { 0, 316, 305, 167 }, { 0, 263, 299, 135 }, { 0, 107, 275, 149 }, { 0, 430, 294, 150 }, { 0, 485, 317, 160 } }
        },
    };

    // AIMD 拥塞控制
    struct AimdSOp { int kind; int expectedCwnd; };
    struct AimdSCase { int initialCwnd; int ssthresh; int opCount; AimdSOp ops[20]; };
    inline constexpr AimdSCase AimdSCases[] = {
        {
            1, 16, 14, { { 2, 1 }, { 0, 2 }, { 0, 4 }, { 2, 4 }, { 0, 8 }, { 2, 8 }, { 0, 16 }, { 1, 1 }, { 1, 1 }, { 2, 1 }, { 2, 1 }, { 2, 1 }, { 2, 1 }, { 0, 2 } }
        },
        {
            1, 16, 14, { { 0, 2 }, { 1, 1 }, { 0, 2 }, { 1, 1 }, { 1, 1 }, { 2, 1 }, { 2, 1 }, { 1, 1 }, { 0, 2 }, { 0, 3 }, { 0, 4 }, { 1, 1 }, { 0, 2 }, { 0, 3 } }
        },
    };

}  // namespace ASL::Test
