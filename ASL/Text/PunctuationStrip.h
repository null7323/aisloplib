// ASL/Text/PunctuationStrip.h
// ASCII 标点剔除
#ifndef ASL_TEXT_PUNCTUATIONSTRIP_H
#define ASL_TEXT_PUNCTUATIONSTRIP_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ASCII 标点剔除工具。</summary>
    class PunctuationStrip final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PunctuationStrip() = delete;
        /// <summary>剔除文本中的 ASCII 可打印标点字符，保留字母、数字、空白与其他字节。</summary>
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
                if (!IsPunct(ch)) { output.PushBack(ch); }
            }
            return output.Length();
        }
    private:
        /// <summary>判断是否为 ASCII 可打印标点。</summary>
        /// <param name="ch">待判定字符。</param>
        /// <returns>是标点返回 true。</returns>
        [[nodiscard]] static bool IsPunct(char ch) noexcept
        {
            return (ch >= '!' && ch <= '/') || (ch >= ':' && ch <= '@') ||
                   (ch >= '[' && ch <= '`') || (ch >= '{' && ch <= '~');
        }
    };
}
#endif  // ASL_TEXT_PUNCTUATIONSTRIP_H
