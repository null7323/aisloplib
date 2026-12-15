// 由 tools/round220_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 字符串转整数
    struct AtoiCase { const char* text; int ok; int expected; };
    inline constexpr AtoiCase AtoiCases[] = {
        {
            "42", 1, 42
        },
        {
            "   -42", 1, -42
        },
        {
            "4193 with words", 1, 4193
        },
        {
            "words and 987", 0, 0
        },
        {
            "-91283472332", 1, -2147483648
        },
        {
            "2147483648", 1, 2147483647
        },
        {
            "", 0, 0
        },
        {
            "   ", 0, 0
        },
        {
            "+1", 1, 1
        },
        {
            "-0", 1, 0
        },
    };

    // 外观数列
    struct SayCase { int n; int length; int checksum; };
    inline constexpr SayCase SayCases[] = {
        {
            1, 1, 49
        },
        {
            2, 2, 98
        },
        {
            3, 2, 99
        },
        {
            4, 4, 197
        },
        {
            5, 6, 296
        },
        {
            6, 6, 298
        },
    };

    // 字符串相乘
    struct MulCase { const char* a; const char* b; const char* product; };
    inline constexpr MulCase MulCases[] = {
        {
            "2", "3", "6"
        },
        {
            "123", "456", "56088"
        },
        {
            "0", "999", "0"
        },
        {
            "999", "999", "998001"
        },
        {
            "123456789", "987654321", "121932631112635269"
        },
    };

    // 最短回文长度
    struct ShpCase { const char* text; int expected; };
    inline constexpr ShpCase ShpCases[] = {
        {
            "aacecaaa", 9
        },
        {
            "abcd", 7
        },
        {
            "", 0
        },
        {
            "a", 1
        },
        {
            "abacaba", 7
        },
    };

    // 游程压缩长度
    struct CmpCase { const char* text; int expected; };
    inline constexpr CmpCase CmpCases[] = {
        {
            "aabbccc", 6
        },
        {
            "a", 1
        },
        {
            "abbbbbbbbbb", 4
        },
        {
            "abc", 3
        },
    };

}  // namespace ASL::Test
