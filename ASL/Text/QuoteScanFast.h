// ASL/Text/QuoteScanFast.h
// 引号与转义感知扫描
#ifndef ASL_TEXT_QUOTESCANFAST_H
#define ASL_TEXT_QUOTESCANFAST_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>带反斜杠转义的引号扫描。</summary>
    /// <remarks>
    /// 只维护"是否处于转义中"一个状态位，遇到反斜杠直接跳过下一个字符，
    /// 因此对 JSON/配置类文本可以一次扫描找到闭合引号。
    /// </remarks>
    class QuoteScanFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QuoteScanFast() = delete;
        /// <summary>从 from 起找未转义的引号。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <param name="quote">引号字符。</param>
        /// <param name="from">起始偏移。</param>
        /// <returns>引号位置；未找到返回 length。</returns>
        [[nodiscard]] static SizeType FindUnescaped(const char* text, SizeType length, char quote,
                                                    SizeType from = 0) noexcept
        {
            if (text == nullptr || from >= length) { return length; }
            SizeType index = from;
            while (index < length)
            {
                const char ch = text[index];
                if (ch == '\\')
                {
                    index += 2;
                    continue;
                }
                if (ch == quote) { return index; }
                ++index;
            }
            return length;
        }
        /// <summary>统计未转义引号个数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <param name="quote">引号字符。</param>
        /// <returns>引号个数。</returns>
        [[nodiscard]] static SizeType CountUnescaped(const char* text, SizeType length,
                                                     char quote) noexcept
        {
            SizeType total = 0;
            SizeType index = 0;
            while (index < length)
            {
                const SizeType found = FindUnescaped(text, length, quote, index);
                if (found >= length) { break; }
                ++total;
                index = found + 1;
            }
            return total;
        }
        /// <summary>判断整段是否被同一对引号完整包裹。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <param name="quote">引号字符。</param>
        /// <returns>完整包裹返回 true。</returns>
        [[nodiscard]] static bool IsQuoted(const char* text, SizeType length, char quote) noexcept
        {
            if (text == nullptr || length < 2) { return false; }
            if (text[0] != quote) { return false; }
            return FindUnescaped(text, length, quote, 1) == length - 1;
        }
        /// <summary>取引号内文本长度（不含引号）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <param name="quote">引号字符。</param>
        /// <returns>内部长度；未闭合返回 0。</returns>
        [[nodiscard]] static SizeType InnerLength(const char* text, SizeType length,
                                                  char quote) noexcept
        {
            if (!IsQuoted(text, length, quote)) { return 0; }
            return length - 2;
        }
    };
}
#endif  // ASL_TEXT_QUOTESCANFAST_H
