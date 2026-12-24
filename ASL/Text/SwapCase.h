// ASL/Text/SwapCase.h
// ASCII 大小写互换
#ifndef ASL_TEXT_SWAPCASE_H
#define ASL_TEXT_SWAPCASE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ASCII 大小写互换工具。</summary>
    class SwapCase final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SwapCase() = delete;
        /// <summary>交换 ASCII 字母的大小写，其他字节保持不变。</summary>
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
                char ch = text[i];
                if (ch >= 'a' && ch <= 'z') { ch = static_cast<char>(ch - 'a' + 'A'); }
                else if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                output.PushBack(ch);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_SWAPCASE_H
