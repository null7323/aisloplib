// ASL/Text/CollapseWhitespace.h
// 连续空白折叠
#ifndef ASL_TEXT_COLLAPSEWHITESPACE_H
#define ASL_TEXT_COLLAPSEWHITESPACE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>连续空白折叠工具。</summary>
    class CollapseWhitespace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CollapseWhitespace() = delete;
        /// <summary>把连续 ASCII 空白折叠为单个替换字符并去除首尾空白。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="replacement">折叠后的替换字符，默认空格。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, String& output, char replacement = ' ')
        {
            output.Clear();
            output.Reserve(text.Length());
            bool pendingSpace = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r')
                {
                    if (!output.IsEmpty()) { pendingSpace = true; }
                    continue;
                }
                if (pendingSpace)
                {
                    output.PushBack(replacement);
                    pendingSpace = false;
                }
                output.PushBack(ch);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_COLLAPSEWHITESPACE_H
