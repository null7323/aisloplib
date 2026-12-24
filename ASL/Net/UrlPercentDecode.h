// ASL/Net/UrlPercentDecode.h
// URL 百分号解码
#ifndef ASL_NET_URLPERCENTDECODE_H
#define ASL_NET_URLPERCENTDECODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>URL 百分号解码工具。</summary>
    class UrlPercentDecode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlPercentDecode() = delete;
        /// <summary>解码 URL 百分号编码，同时把加号转换为空格。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>编码合法返回 true；失败时清空输出并返回 false。</returns>
        [[nodiscard]] static bool Decode(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '+')
                {
                    output.PushBack(' ');
                    continue;
                }
                if (ch == '%')
                {
                    if (i + 2 >= text.Length())
                    {
                        output.Clear();
                        return false;
                    }
                    const int high = HexValue(text[i + 1]);
                    const int low = HexValue(text[i + 2]);
                    if (high < 0 || low < 0)
                    {
                        output.Clear();
                        return false;
                    }
                    output.PushBack(static_cast<char>((high << 4) | low));
                    i += 2;
                    continue;
                }
                output.PushBack(ch);
            }
            return true;
        }
    private:
        /// <summary>十六进制字符转数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15 或 -1。</returns>
        [[nodiscard]] static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };
}
#endif  // ASL_NET_URLPERCENTDECODE_H
