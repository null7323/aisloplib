// 由 tools/round176_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // Base32 编码
    struct B32VCase { int byteCount; unsigned char bytes[12]; const char* encoded; };
    inline constexpr B32VCase B32VCases[] = {
        {
            5, { 72, 101, 108, 108, 111, 0, 0, 0, 0, 0, 0, 0 }, "JBSWY3DP"
        },
        {
            3, { 97, 98, 99, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, "MFRGG==="
        },
        {
            3, { 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, "AAAQE==="
        },
        {
            6, { 102, 111, 111, 98, 97, 114, 0, 0, 0, 0, 0, 0 }, "MZXW6YTBOI======"
        },
    };

    // Base85 编码
    struct B85VCase { int byteCount; unsigned char bytes[12]; const char* encoded; };
    inline constexpr B85VCase B85VCases[] = {
        {
            4, { 97, 98, 99, 100, 0, 0, 0, 0, 0, 0, 0, 0 }, "vpA.S"
        },
        {
            6, { 72, 101, 108, 108, 111, 33, 0, 0, 0, 0, 0, 0 }, "nm=QNzY]8X"
        },
        {
            4, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, "00000"
        },
    };

    // 摩尔斯电码
    struct MorsVCase { const char* text; const char* encoded; };
    inline constexpr MorsVCase MorsVCases[] = {
        {
            "SOS", "... --- ..."
        },
        {
            "HELLO", ".... . .-.. .-.. ---"
        },
        {
            "AB", ".- -..."
        },
        {
            "123", ".---- ..--- ...--"
        },
    };

    // 盲文点阵
    struct BrlVCase { char letter; int dots; };
    inline constexpr BrlVCase BrlVCases[] = {
        {
            'a', 1
        },
        {
            'm', 13
        },
        {
            'z', 53
        },
        {
            'w', 58
        },
    };

    // ROT13 与凯撒
    struct RotVCase { const char* input; int shift; const char* expected; };
    inline constexpr RotVCase RotVCases[] = {
        {
            "hello", 13, "uryyb"
        },
        {
            "Attack at dawn", 13, "Nggnpx ng qnja"
        },
        {
            "abc", 3, "def"
        },
        {
            "xyz", 3, "abc"
        },
    };

    // 布谷鸟过滤器
    struct CfNOp { int kind; int value; int expected; };
    struct CfNCase { int bucketCount; int opCount; CfNOp ops[24]; };
    inline constexpr CfNCase CfNCases[] = {
        {
            4, 20, { { 1, 29, 0 }, { 0, 30, 1 }, { 0, 27, 1 }, { 1, 37, 0 }, { 0, 41, 1 }, { 1, 28, 0 }, { 0, 59, 1 }, { 1, 15, 0 }, { 0, 23, 1 }, { 1, 8, 0 }, { 0, 62, 1 }, { 0, 5, 1 }, { 0, 1, 1 }, { 0, 52, 1 }, { 0, 39, 1 }, { 0, 10, 1 }, { 0, 64, 1 }, { 0, 29, 1 }, { 0, 58, 1 }, { 0, 48, 1 } }
        },
        {
            4, 20, { { 0, 38, 1 }, { 1, 64, 0 }, { 1, 61, 0 }, { 1, 51, 0 }, { 1, 49, 0 }, { 0, 50, 1 }, { 1, 62, 0 }, { 0, 17, 1 }, { 0, 7, 1 }, { 0, 23, 1 }, { 1, 22, 0 }, { 0, 47, 1 }, { 1, 30, 0 }, { 0, 30, 1 }, { 0, 15, 1 }, { 0, 46, 1 }, { 0, 36, 1 }, { 0, 24, 1 }, { 1, 47, 1 }, { 0, 28, 1 } }
        },
    };

}  // namespace ASL::Test
