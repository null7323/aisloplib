// ASL/Net/UrlPercentFast.h
// URL 百分号编解码工具
#ifndef ASL_NET_URLPERCENTFAST_H
#define ASL_NET_URLPERCENTFAST_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>URL 百分号编解码工具。</summary>
    class UrlPercentFast final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlPercentFast() = delete;

        /// <summary>对 URL 组件做百分号编码。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="plusForSpace">是否将空格编码为加号。</param>
        /// <returns>编码后的 ASCII 文本。</returns>
        [[nodiscard]] static String Encode(StringView text, bool plusForSpace) noexcept
        {
            static const char kHex[] = "0123456789ABCDEF";
            StringBuilder out;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const unsigned char c = static_cast<unsigned char>(text[i]);
                const bool unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                                        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~';
                if (unreserved) { out.Append(static_cast<char>(c)); }
                else if (plusForSpace && c == ' ') { out.Append('+'); }
                else
                {
                    out.Append('%'); out.Append(kHex[c >> 4]); out.Append(kHex[c & 0xFu]);
                }
            }
            return out.ToStringMove();
        }

        /// <summary>解码百分号转义序列。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="plusToSpace">是否将加号还原为空格。</param>
        /// <returns>解码后的文本；非法转义保持原样。</returns>
        [[nodiscard]] static String Decode(StringView text, bool plusToSpace) noexcept
        {
            auto hex = [](char ch) -> Int32
            {
                if (ch >= '0' && ch <= '9') { return ch - '0'; }
                if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
                if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
                return -1;
            };
            StringBuilder out;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (plusToSpace && text[i] == '+') { out.Append(' '); continue; }
                if (text[i] == '%' && i + 2 < text.Length())
                {
                    const Int32 hi = hex(text[i + 1]), lo = hex(text[i + 2]);
                    if (hi >= 0 && lo >= 0)
                    {
                        out.Append(static_cast<char>((hi << 4) | lo));
                        i += 2;
                        continue;
                    }
                }
                out.Append(text[i]);
            }
            return out.ToStringMove();
        }

        /// <summary>判断文本是否包含需要百分号编码的字节。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>需要编码返回 true。</returns>
        [[nodiscard]] static bool NeedsEncoding(StringView text) noexcept
        {
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const unsigned char c = static_cast<unsigned char>(text[i]);
                const bool unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                                        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~';
                if (!unreserved) { return true; }
            }
            return false;
        }

        /// <summary>将单个十六进制字符转换为 0-15 数值。</summary>
        /// <param name="ch">十六进制字符。</param>
        /// <returns>数值；非法字符返回 -1。</returns>
        [[nodiscard]] static Int32 HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }

        /// <summary>统计合法的百分号转义序列数量。</summary>
        /// <param name="text">编码文本。</param>
        /// <returns>合法转义数量。</returns>
        [[nodiscard]] static SizeType CountEscapes(StringView text) noexcept
        {
            SizeType count = 0;
            for (SizeType i = 0; i + 2 < text.Length(); ++i)
            {
                if (text[i] != '%') { continue; }
                if (HexValue(text[i + 1]) >= 0 && HexValue(text[i + 2]) >= 0) { ++count; i += 2; }
            }
            return count;
        }

    };
}
#endif  // ASL_NET_URLPERCENTFAST_H
