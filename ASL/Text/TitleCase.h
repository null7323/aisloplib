// ASL/Text/TitleCase.h
// 标题大小写：每个词首字母大写，其余字母小写
#ifndef ASL_TEXT_TITLECASE_H
#define ASL_TEXT_TITLECASE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>标题大小写转换工具。</summary>
    class TitleCase final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TitleCase() = delete;
        /// <summary>转换为标题大小写。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            bool newWord = true;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char ch = text[i];
                if (IsAlpha(ch))
                {
                    if (newWord)
                    {
                        if (ch >= 'a' && ch <= 'z') { ch = static_cast<char>(ch - 'a' + 'A'); }
                        newWord = false;
                    }
                    else if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                }
                else
                {
                    newWord = true;
                }
                output.PushBack(ch);
            }
            return output.Length();
        }
    private:
        /// <summary>是否 ASCII 字母。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>字母返回 true。</returns>
        [[nodiscard]] static bool IsAlpha(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
        }
    };
}
#endif  // ASL_TEXT_TITLECASE_H
