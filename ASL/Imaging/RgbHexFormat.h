// ASL/Imaging/RgbHexFormat.h
// RGB 十六进制颜色格式化
#ifndef ASL_IMAGING_RGBHEXFORMAT_H
#define ASL_IMAGING_RGBHEXFORMAT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Imaging
{
    /// <summary>RGB 十六进制颜色格式化。</summary>
    class RgbHexFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RgbHexFormat() = delete;
        /// <summary>格式化为带前导 # 的小写 6 位十六进制颜色。</summary>
        /// <param name="r">红通道。</param>
        /// <param name="g">绿通道。</param>
        /// <param name="b">蓝通道。</param>
        /// <returns>颜色文本。</returns>
        [[nodiscard]] static String Format(UInt8 r, UInt8 g, UInt8 b) noexcept
        {
                static const char kDigits[] = "0123456789abcdef";
                const UInt32 packed = (static_cast<UInt32>(r) << 16) | (static_cast<UInt32>(g) << 8) | b;
                char buffer[8] = { '#', kDigits[(packed >> 20) & 0xFu], kDigits[(packed >> 16) & 0xFu],
                                   kDigits[(packed >> 12) & 0xFu], kDigits[(packed >> 8) & 0xFu],
                                   kDigits[(packed >> 4) & 0xFu], kDigits[packed & 0xFu], '\0' };
                return String(buffer, 7);
        }
        /// <summary>格式化 0xRRGGBB 打包颜色。</summary>
        /// <param name="rgb">打包颜色值。</param>
        /// <returns>颜色文本。</returns>
        [[nodiscard]] static String FormatPacked(UInt32 rgb) noexcept
        {
            return Format(static_cast<UInt8>((rgb >> 16) & 0xFFu), static_cast<UInt8>((rgb >> 8) & 0xFFu), static_cast<UInt8>(rgb & 0xFFu));
        }
        /// <summary>判定打包颜色与文本颜色是否一致。</summary>
        /// <param name="rgb">打包颜色。</param>
        /// <param name="text">颜色文本。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool EqualsPacked(UInt32 rgb, StringView text) noexcept
        {
                if (text.Length() >= 7 && text[0] == '#') { text = text.SubView(1); }
                if (text.Length() != 6) { return false; }
                UInt32 parsed = 0;
                for (SizeType i = 0; i < 6; ++i)
                {
                    const char c = text[i];
                    UInt32 d = 0;
                    if (c >= '0' && c <= '9') { d = static_cast<UInt32>(c - '0'); }
                    else if (c >= 'a' && c <= 'f') { d = static_cast<UInt32>(c - 'a' + 10); }
                    else if (c >= 'A' && c <= 'F') { d = static_cast<UInt32>(c - 'A' + 10); }
                    else { return false; }
                    parsed = parsed * 16u + d;
                }
                return (rgb & 0xFFFFFFu) == parsed;
        }
        /// <summary>生成灰度颜色文本。</summary>
        /// <param name="level">灰度级别。</param>
        /// <returns>颜色文本。</returns>
        [[nodiscard]] static String Monochrome(UInt8 level) noexcept
        {
            return Format(level, level, level);
        }
    };
}
#endif  // ASL_IMAGING_RGBHEXFORMAT_H
