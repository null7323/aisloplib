// ASL/Text/EscapeBackslash.h
// 反斜杠双写转义
#ifndef ASL_TEXT_ESCAPEBACKSLASH_H
#define ASL_TEXT_ESCAPEBACKSLASH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>反斜杠双写转义工具。</summary>
    class EscapeBackslash final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EscapeBackslash() = delete;
        /// <summary>把文本中的反斜杠替换为双反斜杠。</summary>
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
                if (text[i] == '\\') { output.PushBack('\\'); }
                output.PushBack(text[i]);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_ESCAPEBACKSLASH_H
