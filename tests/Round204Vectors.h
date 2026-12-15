// 由 tools/round204_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 每日温度
    struct DtNCase { int count; int temps[10]; int expected[10]; };
    inline constexpr DtNCase DtNCases[] = {
        {
            8, { 73, 74, 75, 71, 69, 72, 76, 73, 0, 0 }, { 1, 1, 4, 2, 1, 1, 0, 0, 0, 0 }
        },
        {
            4, { 30, 40, 50, 60, 0, 0, 0, 0, 0, 0 }, { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 }
        },
        {
            3, { 30, 60, 90, 0, 0, 0, 0, 0, 0, 0 }, { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 }
        },
        {
            3, { 90, 80, 70, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
        },
    };

    // 下一个更大元素
    struct NgNCase { int count; int values[10]; int expected[10]; };
    inline constexpr NgNCase NgNCases[] = {
        {
            3, { 1, 2, 1, 0, 0, 0, 0, 0, 0, 0 }, { 2, -1, 2, 0, 0, 0, 0, 0, 0, 0 }
        },
        {
            5, { 1, 2, 3, 4, 3, 0, 0, 0, 0, 0 }, { 2, 3, 4, -1, 4, 0, 0, 0, 0, 0 }
        },
        {
            5, { 5, 4, 3, 2, 1, 0, 0, 0, 0, 0 }, { -1, 5, 5, 5, 5, 0, 0, 0, 0, 0 }
        },
        {
            3, { 2, 2, 2, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, 0, 0, 0, 0, 0, 0, 0 }
        },
    };

    // 最小栈
    struct MsNOp { int kind; int value; int expected; };
    struct MsNCase { int opCount; MsNOp ops[16]; };
    inline constexpr MsNCase MsNCases[] = {
        {
            12, { { 0, -6, 0 }, { 3, 0, -6 }, { 0, -5, 0 }, { 0, 3, 0 }, { 0, -1, 0 }, { 0, -11, 0 }, { 0, 0, 0 }, { 1, 0, 0 }, { 3, 0, -11 }, { 0, -18, 0 }, { 0, -2, 0 }, { 2, 0, -2 } }
        },
        {
            12, { { 0, -17, 0 }, { 1, 0, 0 }, { 0, 2, 0 }, { 0, 6, 0 }, { 1, 0, 0 }, { 2, 0, 2 }, { 3, 0, 2 }, { 2, 0, 2 }, { 0, 17, 0 }, { 2, 0, 17 }, { 0, 15, 0 }, { 0, -18, 0 } }
        },
    };

    // 字符串解码
    struct DsNCase { const char* text; int outLength; int checksum; };
    inline constexpr DsNCase DsNCases[] = {
        {
            "3[a]", 3, 291
        },
        {
            "3[a2[c]]", 9, 885
        },
        {
            "2[abc]3[cd]ef", 14, 1388
        },
        {
            "abc", 3, 294
        },
    };

    // 括号分数
    struct SpNCase { const char* text; int expected; };
    inline constexpr SpNCase SpNCases[] = {
        {
            "()", 1
        },
        {
            "(())", 2
        },
        {
            "()()", 2
        },
        {
            "(()(()))", 6
        },
    };

}  // namespace ASL::Test
