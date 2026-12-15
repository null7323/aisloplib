// 由 tools/round225_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=struct 声明 1=枚举转字符串 2=相等比较 3=前向声明；items 为 "type name" 或名字
    struct GenCase { int kind; const char* name; int itemCount; const char* items[6]; int length; int checksum; int lineCount; };
    inline constexpr GenCase GenCases[] = {
        {
            0, "Point", 2, { "int x", "int y", "", "", "", "" }, 44, 3425, 5
        },
        {
            0, "Empty", 0, { "", "", "", "", "", "" }, 18, 1573, 3
        },
        {
            0, "Record", 3, { "String name", "int age", "bool active", "", "", "" }, 72, 5828, 6
        },
        {
            1, "Color", 3, { "Red", "Green", "Blue", "", "", "" }, 227, 17053, 9
        },
        {
            1, "Flag", 1, { "None", "", "", "", "", "" }, 143, 10727, 7
        },
        {
            2, "Point", 2, { "int x", "int y", "", "", "", "" }, 108, 8995, 3
        },
        {
            3, "Forward", 3, { "Alpha", "Beta", "Gamma", "", "", "" }, 41, 3683, 3
        },
    };

}  // namespace ASL::Test
