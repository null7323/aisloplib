// ============================================================================
//  ASL/Text/HexColor.h
//  十六进制颜色解析与格式化：#RGB / #RGBA / #RRGGBB / #RRGGBBAA
// ============================================================================
#ifndef ASL_TEXT_HEXCOLOR_H
#define ASL_TEXT_HEXCOLOR_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>十六进制 RGBA 颜色文本工具。</summary>
    class HexColor final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexColor() = delete;

        /// <summary>解析颜色文本为 RGBA 四字节。</summary>
        /// <param name="text">颜色文本，可带前导 #。</param>
        /// <param name="rgba">输出 RGBA；失败时不修改。</param>
        /// <returns>长度与十六进制字符合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt8 rgba[4]) noexcept
        {
            if (rgba == nullptr) { return false; }
            if (!text.IsEmpty() && text[0] == '#') { text = text.SubString(1); }
            const SizeType length = text.Length();
            if (length != 3 && length != 4 && length != 6 && length != 8) { return false; }
            UInt8 values[8];
            for (SizeType index = 0; index < length; ++index)
            {
                const int nibble = Nibble(text[index]);
                if (nibble < 0) { return false; }
                values[index] = static_cast<UInt8>(nibble);
            }
            if (length == 3 || length == 4)
            {
                rgba[0] = static_cast<UInt8>(values[0] * 17u);
                rgba[1] = static_cast<UInt8>(values[1] * 17u);
                rgba[2] = static_cast<UInt8>(values[2] * 17u);
                rgba[3] = length == 4 ? static_cast<UInt8>(values[3] * 17u) : 255u;
                return true;
            }
            rgba[0] = static_cast<UInt8>((values[0] << 4) | values[1]);
            rgba[1] = static_cast<UInt8>((values[2] << 4) | values[3]);
            rgba[2] = static_cast<UInt8>((values[4] << 4) | values[5]);
            rgba[3] = length == 8 ? static_cast<UInt8>((values[6] << 4) | values[7]) : 255u;
            return true;
        }

        /// <summary>格式化 RGB 为 #RRGGBB 或 RRGGBB。</summary>
        /// <param name="rgb">三字节 RGB。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="upper">是否大写十六进制。</param>
        /// <param name="withHash">是否包含前导 #。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(const UInt8 rgb[3], String& output,
                               bool upper = false, bool withHash = true)
        {
            const UInt8 rgba[4] = { rgb[0], rgb[1], rgb[2], 255u };
            return FormatRgba(rgba, output, upper, withHash, false);
        }

        /// <summary>格式化 RGBA 为 #RRGGBB 或 #RRGGBBAA。</summary>
        /// <param name="rgba">四字节 RGBA。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="upper">是否大写十六进制。</param>
        /// <param name="withHash">是否包含前导 #。</param>
        /// <param name="withAlpha">是否写出 alpha 字节。</param>
        /// <returns>输出字节数。</returns>
        static SizeType FormatRgba(const UInt8 rgba[4], String& output,
                                   bool upper = false, bool withHash = true,
                                   bool withAlpha = true)
        {
            output.Clear();
            if (withHash) { output.PushBack('#'); }
            const char* digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
            const SizeType bytes = withAlpha ? 4 : 3;
            for (SizeType index = 0; index < bytes; ++index)
            {
                const UInt8 value = rgba[index];
                output.PushBack(digits[(value >> 4) & 0xFu]);
                output.PushBack(digits[value & 0xFu]);
            }
            return output.Length();
        }

    private:
        /// <summary>十六进制字符转数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15 或 -1。</returns>
        [[nodiscard]] static int Nibble(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_HEXCOLOR_H
