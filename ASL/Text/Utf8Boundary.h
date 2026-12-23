// ASL/Text/Utf8Boundary.h
// UTF-8 码点边界工具
#ifndef ASL_TEXT_UTF8BOUNDARY_H
#define ASL_TEXT_UTF8BOUNDARY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>UTF-8 码点边界工具工具。</summary>
    class Utf8Boundary final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8Boundary() = delete;
        /// <summary>计算前指定码点数占用的字节数。</summary>
        /// <param name="text">UTF-8 字节文本。</param>
        /// <param name="codePoints">码点数量。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static SizeType BytesForCodePoints(StringView text, SizeType codePoints) noexcept
        {
            SizeType index = 0, seen = 0;
            while (index < text.Length() && seen < codePoints)
            {
                ++index;
                while (index < text.Length() &&
                       (static_cast<UInt8>(text[index]) & 0xC0u) == 0x80u) { ++index; }
                ++seen;
            }
            return index;
        }
        /// <summary>截取前指定码点数的视图。</summary>
        /// <param name="text">UTF-8 字节文本。</param>
        /// <param name="codePoints">码点数量。</param>
        /// <returns>截取后的视图。</returns>
        [[nodiscard]] static StringView TruncateToCodePoints(StringView text, SizeType codePoints) noexcept
        {
            return text.SubView(0, BytesForCodePoints(text, codePoints));
        }
        /// <summary>按最大字节数截断，不切断 UTF-8 码点。</summary>
        /// <param name="text">UTF-8 字节文本。</param>
        /// <param name="maxBytes">最大字节数。</param>
        /// <returns>截取后的视图。</returns>
        [[nodiscard]] static StringView TruncateBytes(StringView text, SizeType maxBytes) noexcept
        {
            if (maxBytes >= text.Length()) { return text; }
            SizeType position = maxBytes;
            while (position > 0 && (static_cast<UInt8>(text[position]) & 0xC0u) == 0x80u)
            {
                --position;
            }
            return text.SubView(0, position);
        }
        /// <summary>求偏移所在码点的下一个码点边界。</summary>
        /// <param name="text">UTF-8 字节文本。</param>
        /// <param name="offset">当前偏移。</param>
        /// <returns>下一个边界偏移（不超过文本长度）。</returns>
        [[nodiscard]] static SizeType NextBoundary(StringView text, SizeType offset) noexcept
        {
            if (offset >= text.Length()) { return text.Length(); }
            SizeType index = offset + 1;
            while (index < text.Length() &&
                   (static_cast<UInt8>(text[index]) & 0xC0u) == 0x80u) { ++index; }
            return index;
        }
        /// <summary>判断偏移是否位于码点边界。</summary>
        /// <param name="text">UTF-8 字节文本。</param>
        /// <param name="offset">字节偏移。</param>
        /// <returns>位于边界返回 true。</returns>
        [[nodiscard]] static bool IsBoundary(StringView text, SizeType offset) noexcept
        {
            if (offset == 0 || offset >= text.Length()) { return true; }
            return (static_cast<UInt8>(text[offset]) & 0xC0u) != 0x80u;
        }
    };
}
#endif  // ASL_TEXT_UTF8BOUNDARY_H
