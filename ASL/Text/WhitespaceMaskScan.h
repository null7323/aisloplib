// ASL/Text/WhitespaceMaskScan.h
// 空白掩码扫描（256 位掩码表）
#ifndef ASL_TEXT_WHITESPACEMASKSCAN_H
#define ASL_TEXT_WHITESPACEMASKSCAN_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>ASCII 空白判定与边界扫描。</summary>
    /// <remarks>
    /// 空白集合用 4 个 64 位掩码表示，判定是一次移位加按位与；
    /// 掩码常驻寄存器，比逐字符比较多个区间更省分支。
    /// </remarks>
    class WhitespaceMaskScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WhitespaceMaskScan() = delete;
        /// <summary>判断字节是否为 ASCII 空白。</summary>
        /// <param name="ch">输入字节。</param>
        /// <returns>是空白返回 true。</returns>
        [[nodiscard]] static bool IsWhitespace(char ch) noexcept
        {
            const UInt32 code = static_cast<Byte>(ch);
            return (Mask(code >> 6) & (static_cast<UInt64>(1) << (code & 63))) != 0;
        }
        /// <summary>从左向右跳过空白，返回第一个非空白位置。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">长度。</param>
        /// <returns>首个非空白下标（可能等于 length）。</returns>
        [[nodiscard]] static SizeType SkipLeading(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType index = 0;
            while (index < length && IsWhitespace(text[index])) { ++index; }
            return index;
        }
        /// <summary>从右向左跳过空白，返回尾部之后的长度。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">长度。</param>
        /// <returns>去掉尾部空白后的长度。</returns>
        [[nodiscard]] static SizeType TrimEnd(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType end = length;
            while (end > 0 && IsWhitespace(text[end - 1])) { --end; }
            return end;
        }
        /// <summary>统计空白字节个数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">长度。</param>
        /// <returns>空白个数。</returns>
        [[nodiscard]] static SizeType Count(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                total += IsWhitespace(text[i]) ? 1u : 0u;
            }
            return total;
        }
        /// <summary>判断文本是否全部由空白组成。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">长度。</param>
        /// <returns>全空白（含空串）返回 true。</returns>
        [[nodiscard]] static bool IsAllWhitespace(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return true; }
            for (SizeType i = 0; i < length; ++i)
            {
                if (!IsWhitespace(text[i])) { return false; }
            }
            return true;
        }
    private:
        /// <summary>取指定分段的位掩码。</summary>
        /// <param name="segment">0-3。</param>
        /// <returns>该 64 位分段内空白的位掩码。</returns>
        [[nodiscard]] static UInt64 Mask(UInt32 segment) noexcept
        {
            // 0x09 TAB、0x0A LF、0x0B VT、0x0C FF、0x0D CR、0x20 SP
            static const UInt64 kMasks[4] = {
                (static_cast<UInt64>(1) << 0x09) | (static_cast<UInt64>(1) << 0x0A)
                    | (static_cast<UInt64>(1) << 0x0B) | (static_cast<UInt64>(1) << 0x0C)
                    | (static_cast<UInt64>(1) << 0x0D) | (static_cast<UInt64>(1) << 0x20),
                0,
                0,
                0,
            };
            return kMasks[segment & 3u];
        }
    };
}
#endif  // ASL_TEXT_WHITESPACEMASKSCAN_H
