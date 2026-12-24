// ASL/Text/AlternatingCase.h
// 交替大小写转换
#ifndef ASL_TEXT_ALTERNATINGCASE_H
#define ASL_TEXT_ALTERNATINGCASE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>交替大小写转换工具。</summary>
    class AlternatingCase final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AlternatingCase() = delete;
        /// <summary>对 ASCII 字母交替应用大小写，首个字母大写，非字母不改变交替状态。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            bool upper = true;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char ch = text[i];
                if (ch >= 'a' && ch <= 'z')
                {
                    if (upper) { ch = static_cast<char>(ch - 'a' + 'A'); }
                    upper = !upper;
                }
                else if (ch >= 'A' && ch <= 'Z')
                {
                    if (!upper) { ch = static_cast<char>(ch - 'A' + 'a'); }
                    upper = !upper;
                }
                output.PushBack(ch);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_ALTERNATINGCASE_H
