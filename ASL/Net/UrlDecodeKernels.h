// ASL/Net/UrlDecodeKernels.h
// URL 组件百分号编解码内核
#ifndef ASL_NET_URLDECODEKERNELS_H
#define ASL_NET_URLDECODEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>URL 组件百分号编解码内核内核。</summary>
    class UrlDecodeKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlDecodeKernels() = delete;
        /// <summary>判断 URL 非保留字符。</summary>
        /// <param name="ch">待判断字符。</param>
        /// <returns>无需编码返回 true。</returns>
        [[nodiscard]] static bool IsUnreserved(char ch) noexcept
        {
            return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'z') ||
                   (ch >= 'A' && ch <= 'Z') || ch == '-' || ch == '_' || ch == '.' || ch == '~';
        }
        /// <summary>按百分号编码非保留字符以外字节。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>始终成功，返回 true。</returns>
        static bool EncodeComponent(StringView text, String& output)
        {
            static const char hex[] = "0123456789ABCDEF";
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const UInt8 byte = static_cast<UInt8>(text[i]);
                if (IsUnreserved(text[i])) { output.PushBack(text[i]); }
                else
                {
                    output.PushBack('%');
                    output.PushBack(hex[(byte >> 4) & 0xFu]);
                    output.PushBack(hex[byte & 0xFu]);
                }
            }
            return true;
        }
        /// <summary>解码 URL 百分号序列，加号保留原样。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>序列合法返回 true。</returns>
        static bool DecodeComponent(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] != '%')
                {
                    output.PushBack(text[i]);
                    continue;
                }
                if (i + 2 >= text.Length()) { output.Clear(); return false; }
                int hi = -1, lo = -1;
                const char a = text[i + 1], b = text[i + 2];
                if (a >= '0' && a <= '9') { hi = a - '0'; }
                else if (a >= 'a' && a <= 'f') { hi = a - 'a' + 10; }
                else if (a >= 'A' && a <= 'F') { hi = a - 'A' + 10; }
                if (b >= '0' && b <= '9') { lo = b - '0'; }
                else if (b >= 'a' && b <= 'f') { lo = b - 'a' + 10; }
                else if (b >= 'A' && b <= 'F') { lo = b - 'A' + 10; }
                if (hi < 0 || lo < 0) { output.Clear(); return false; }
                output.PushBack(static_cast<char>((hi << 4) | lo));
                i += 2;
            }
            return true;
        }
    };
}
#endif  // ASL_NET_URLDECODEKERNELS_H
