// 由 tools/round159_oracle.py 生成，请勿手改。
// 真值来源：Python Fraction 精确有理数 / urllib.parse / 手写帧解析。
#pragma once

namespace ASL::Test
{
    // Lagrange 插值
    struct PiPoint { int x; int y; };
    struct PiCase { int count; PiPoint points[5]; int queryCount; int xs[6]; long long nums[6]; long long dens[6]; };
    inline constexpr PiCase PiCases[] = {
        {
            4, { { -2, -6 }, { -4, -1 }, { -3, -2 }, { -1, 3 } }, 5,
            { -2, 0, 2, 4, 4 }, { -6, 41, 268, 803, 803 }, { 1, 1, 1, 1, 1 }
        },
        {
            5, { { 0, -6 }, { -5, 4 }, { 1, -3 }, { -2, -2 }, { 4, -7 } }, 5,
            { 2, 2, -3, 4, 5 }, { 79, 79, 98, -7, -2696 }, { 81, 81, 27, 1, 81 }
        },
        {
            3, { { 1, 5 }, { -3, 5 }, { 3, -1 } }, 5,
            { -1, 5, -6, -3, 6 }, { 7, -11, -11, 5, -35 }, { 1, 1, 2, 1, 2 }
        },
        {
            5, { { -5, 0 }, { -1, 6 }, { -3, -7 }, { 1, 4 }, { 0, 5 } }, 5,
            { 0, 2, 3, 1, -6 }, { 5, 119, 56, 4, 403 }, { 1, 8, 1, 1, 8 }
        },
    };

    // 切比雪夫多项式 T_n 的系数
    struct ChebCase { int degree; int termCount; int degrees[12]; long long nums[12]; long long dens[12]; };
    inline constexpr ChebCase ChebCases[] = {
        {
            0, 1, { 0 },
            { 1 }, { 1 }
        },
        {
            1, 2, { 0, 1 },
            { 0, 1 }, { 1, 1 }
        },
        {
            2, 3, { 0, 1, 2 },
            { -1, 0, 2 }, { 1, 1, 1 }
        },
        {
            3, 4, { 0, 1, 2, 3 },
            { 0, -3, 0, 4 }, { 1, 1, 1, 1 }
        },
    };

    // URI 解析
    struct UriCase { const char* text; int valid; const char* scheme; const char* host; int port; const char* path; const char* query; const char* fragment; };
    inline constexpr UriCase UriCases[] = {
        {
            "https://example.com:8080/a/b?q=1#frag", 1, "https", "example.com", 8080, "/a/b", "q=1", "frag"
        },
        {
            "http://user:pass@host.test/path", 1, "http", "host.test", 0, "/path", "", ""
        },
        {
            "mailto:someone@example.com", 1, "mailto", "", 0, "someone@example.com", "", ""
        },
        {
            "/relative/path?x=2", 1, "", "", 0, "/relative/path", "x=2", ""
        },
        {
            "ftp://files.example.org/dir/file.txt", 1, "ftp", "files.example.org", 0, "/dir/file.txt", "", ""
        },
        {
            "https://[::1]:443/index.html", 1, "https", "::1", 443, "/index.html", "", ""
        },
    };

    // WebSocket 帧掩码编解码
    struct WsCase { int fin; int opcode; int length; unsigned char payload[16]; unsigned char masked[22]; };
    inline constexpr WsCase WsCases[] = {
        {
            0, 1, 5, { 124, 22, 113, 78, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 133, 18, 52, 86, 120, 110, 34, 39, 54, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
        },
        {
            1, 8, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 136, 128, 18, 52, 86, 120, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
        },
        {
            1, 2, 10, { 88, 160, 232, 205, 166, 207, 14, 6, 108, 237, 0, 0, 0, 0, 0, 0 }, { 130, 138, 18, 52, 86, 120, 74, 148, 190, 181, 180, 251, 88, 126, 126, 217, 0, 0, 0, 0, 0, 0 }
        },
        {
            0, 8, 10, { 59, 97, 116, 129, 107, 81, 163, 66, 123, 119, 0, 0, 0, 0, 0, 0 }, { 8, 138, 18, 52, 86, 120, 41, 85, 34, 249, 121, 101, 245, 58, 105, 67, 0, 0, 0, 0, 0, 0 }
        },
    };

}  // namespace ASL::Test
