// 由 tools/round324b_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct Wp324Case { int pieceCount; const char* pieces[12];
                       const char* word; int ids[12]; int idCount; };
    inline constexpr Wp324Case Wp324Cases[] = {
        {
            7, { "[UNK]", "ab", "##c", "a", "##b", "d", "##e", "", "", "", "", "" },
            "abc", { 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2
        },
        {
            7, { "[UNK]", "ab", "##c", "a", "##b", "d", "##e", "", "", "", "", "" },
            "abd", { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
        {
            7, { "[UNK]", "ab", "##c", "a", "##b", "d", "##e", "", "", "", "", "" },
            "axyz", { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 1
        },
        {
            4, { "[UNK]", "a", "##b", "##c", "", "", "", "", "", "", "", "" },
            "abc", { 1, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 3
        },
        {
            4, { "[UNK]", "a", "##b", "##c", "", "", "", "", "", "", "", "" },
            "", { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0
        },
        {
            3, { "[UNK]", "hello", "##world", "", "", "", "", "", "", "", "", "" },
            "helloworld", { 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 2
        },
    };

}  // namespace ASL::Test
