// ASL/Text/CaesarRot13.h
// ROT13 字母移位（对称加解密）
#ifndef ASL_TEXT_CAESARROT13_H
#define ASL_TEXT_CAESARROT13_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ROT13 编解码工具。</summary>
    class CaesarRot13 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CaesarRot13() = delete;
        /// <summary>对 ASCII 字母执行 ROT13 变换。</summary>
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
                if (ch >= 'a' && ch <= 'z')
                {
                    ch = static_cast<char>((ch - 'a' + 13) % 26 + 'a');
                }
                else if (ch >= 'A' && ch <= 'Z')
                {
                    ch = static_cast<char>((ch - 'A' + 13) % 26 + 'A');
                }
                output.PushBack(ch);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_CAESARROT13_H
