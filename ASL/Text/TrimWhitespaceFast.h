// ASL/Text/TrimWhitespaceFast.h
// 空白裁剪边界
#ifndef ASL_TEXT_TRIMWHITESPACEFAST_H
#define ASL_TEXT_TRIMWHITESPACEFAST_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>计算空白裁剪后的区间边界。</summary>
    /// <remarks>
    /// 裁剪本质上是"返回两个下标"而不是"改写字符串"：找到首个非空白与末个非空白，
    /// 调用方据此切片即可，不复制任何字节。两端的扫描彼此独立，
    /// 因此对"前导短、尾部长"或相反的输入都只做必要的工作。
    /// </remarks>
    class TrimWhitespaceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TrimWhitespaceFast() = delete;
        /// <summary>求首个非空白字符的下标。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>下标；全为空白时返回 length。</returns>
        [[nodiscard]] static SizeType TrimStart(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType index = 0;
            while (index < length && IsWhitespace(text[index])) { ++index; }
            return index;
        }
        /// <summary>求裁剪后的长度（保留前缀部分）。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>去掉首尾空白后的长度。</returns>
        [[nodiscard]] static SizeType TrimEnd(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType end = length;
            while (end > 0 && IsWhitespace(text[end - 1])) { --end; }
            const SizeType begin = TrimStart(text, end);
            return begin >= end ? 0 : end - begin;
        }
        /// <summary>同时给出裁剪区间的起点与终点。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <param name="begin">输出起点。</param>
        /// <param name="end">输出终点（不含）。</param>
        static void Bounds(const char* text, SizeType length, SizeType& begin,
                           SizeType& end) noexcept
        {
            begin = TrimStart(text, length);
            end = length;
            if (text == nullptr) { end = 0; return; }
            while (end > begin && IsWhitespace(text[end - 1])) { --end; }
        }
        /// <summary>判断字符是否为空白。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是空白返回 true。</returns>
        [[nodiscard]] static bool IsWhitespace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n' ||
                   value == '\f' || value == '\v';
        }
    };
}
#endif  // ASL_TEXT_TRIMWHITESPACEFAST_H
