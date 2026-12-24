// ASL/Text/AsciiCaseFold.h
// ASCII 大小写折叠
#ifndef ASL_TEXT_ASCIICASEFOLD_H
#define ASL_TEXT_ASCIICASEFOLD_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ASCII 大小写折叠工具。</summary>
    class AsciiCaseFold final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AsciiCaseFold() = delete;
        /// <summary>将 ASCII 大写字母折叠为小写，其他字节原样保留。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Fold(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                output.PushBack(ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch - 'A' + 'a') : ch);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_ASCIICASEFOLD_H
