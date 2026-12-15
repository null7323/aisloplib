// 由 tools/round195_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 课程表 II
    struct CsNCase { int n; int edgeCount; int from[16]; int to[16]; int expected; };
    inline constexpr CsNCase CsNCases[] = {
        {
            5, 6, { 0, 2, 2, 1, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 2, 0, 4, 2, 4, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, -1
        },
        {
            5, 6, { 3, 1, 3, 2, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 4, 1, 4, 4, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 5
        },
        {
            5, 4, { 1, 3, 1, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 1, 4, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 5
        },
        { 4, 3, { 0, 1, 2, 0,0,0,0,0,0,0,0,0,0,0,0,0 }, { 1, 2, 3, 0,0,0,0,0,0,0,0,0,0,0,0,0 }, 4 },
    };

    // 单词接龙
    struct WlNCase { const char* begin; const char* end; int dictCount; const char* words[8]; int expected; };
    inline constexpr WlNCase WlNCases[] = {
        {
            "hit", "cog", 6, { "hot", "dot", "dog", "lot", "log", "cog", "", "" }, 4
        },
        {
            "a", "c", 3, { "a", "b", "c", "", "", "", "", "" }, 1
        },
        {
            "hit", "cog", 5, { "hot", "dot", "dog", "lot", "log", "", "", "" }, -1
        },
    };

    // 岛屿数量
    struct IsNCase { int rows; int cols; int cells[36]; int expected; };
    inline constexpr IsNCase IsNCases[] = {
        {
            4, 5, { 1, 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 3
        },
        {
            3, 4, { 1, 0, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 6
        },
        {
            1, 4, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
    };

    // 被围绕的区域
    struct SrNCase { int rows; int cols; int cells[36]; int remainingO; };
    inline constexpr SrNCase SrNCases[] = {
        {
            4, 4, { 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 3
        },
        {
            3, 3, { 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
        {
            3, 3, { 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
    };

}  // namespace ASL::Test
