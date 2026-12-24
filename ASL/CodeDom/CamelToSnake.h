// ASL/CodeDom/CamelToSnake.h
// 驼峰转 snake_case
#ifndef ASL_CODEDOM_CAMELTOSNAKE_H
#define ASL_CODEDOM_CAMELTOSNAKE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>驼峰转 snake_case工具。</summary>
    class CamelToSnake final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CamelToSnake() = delete;
        /// <summary>把驼峰、空格或连字符命名转换为小写下划线命名。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '_' || ch == ' ' || ch == '-' || ch == '\t')
                {
                    if (!output.IsEmpty() && output[output.Length() - 1] != '_')
                    {
                        output.PushBack('_');
                    }
                    continue;
                }
                if (ch >= 'A' && ch <= 'Z')
                {
                    if (!output.IsEmpty() && output[output.Length() - 1] != '_')
                    {
                        const char prev = text[i - 1];
                        const char next = i + 1 < text.Length() ? text[i + 1] : '\0';
                        const bool prevLowerOrDigit =
                            (prev >= 'a' && prev <= 'z') || (prev >= '0' && prev <= '9');
                        const bool nextLower = next >= 'a' && next <= 'z';
                        if (prevLowerOrDigit || nextLower) { output.PushBack('_'); }
                    }
                    output.PushBack(static_cast<char>(ch - 'A' + 'a'));
                }
                else { output.PushBack(ch); }
            }
            while (!output.IsEmpty() && output[output.Length() - 1] == '_')
            {
                output.Resize(output.Length() - 1);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_CODEDOM_CAMELTOSNAKE_H
