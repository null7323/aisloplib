// ASL/Imaging/RgbHexParse.h
// RGB 十六进制颜色解析
#ifndef ASL_IMAGING_RGBHEXPARSE_H
#define ASL_IMAGING_RGBHEXPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Imaging
{
    /// <summary>RGB 十六进制颜色解析。</summary>
    class RgbHexParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RgbHexParse() = delete;
        /// <summary>解析 6 位十六进制 RGB 文本（可带前导 #）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="r">输出红通道。</param>
        /// <param name="g">输出绿通道。</param>
        /// <param name="b">输出蓝通道。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt8& r, UInt8& g, UInt8& b) noexcept
        {
                if (!text.IsEmpty() && text[0] == '#') { text = text.SubView(1); }
                if (text.Length() != 6) { return false; }
                UInt32 value = 0;
                for (SizeType i = 0; i < 6; ++i)
                {
                    const char c = text[i];
                    UInt32 d = 0;
                    if (c >= '0' && c <= '9') { d = static_cast<UInt32>(c - '0'); }
                    else if (c >= 'a' && c <= 'f') { d = static_cast<UInt32>(c - 'a' + 10); }
                    else if (c >= 'A' && c <= 'F') { d = static_cast<UInt32>(c - 'A' + 10); }
                    else { return false; }
                    value = value * 16u + d;
                }
                r = static_cast<UInt8>((value >> 16) & 0xFFu);
                g = static_cast<UInt8>((value >> 8) & 0xFFu);
                b = static_cast<UInt8>(value & 0xFFu);
                return true;
        }
        /// <summary>解析并打包为 0xRRGGBB；失败返回 0。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>打包颜色值。</returns>
        [[nodiscard]] static UInt32 ToPacked(StringView text) noexcept
        {
                UInt8 r = 0, g = 0, b = 0;
                return Parse(text, r, g, b) ? ((static_cast<UInt32>(r) << 16) | (static_cast<UInt32>(g) << 8) | b) : 0u;
        }
        /// <summary>判定文本是否为合法 6 位 RGB 十六进制颜色。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            UInt8 r = 0, g = 0, b = 0; return Parse(text, r, g, b);
        }
        /// <summary>规范化为带 # 的小写 6 位颜色文本；非法返回空串。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>规范化文本。</returns>
        [[nodiscard]] static String Normalize(StringView text) noexcept
        {
                UInt8 r = 0, g = 0, b = 0;
                if (!Parse(text, r, g, b)) { return String(); }
                static const char kHex[] = "0123456789abcdef";
                const UInt32 packed = (static_cast<UInt32>(r) << 16) | (static_cast<UInt32>(g) << 8) | b;
                char buffer[8] = { '#', kHex[(packed >> 20) & 0xFu], kHex[(packed >> 16) & 0xFu],
                                   kHex[(packed >> 12) & 0xFu], kHex[(packed >> 8) & 0xFu],
                                   kHex[(packed >> 4) & 0xFu], kHex[packed & 0xFu], '\0' };
                return String(buffer, 7);
        }
    };
}
#endif  // ASL_IMAGING_RGBHEXPARSE_H
