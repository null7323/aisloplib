// ASL/Serialization/JsonNumberSpan.h
// JSON 数字片段解析
#ifndef ASL_SERIALIZATION_JSONNUMBERSPAN_H
#define ASL_SERIALIZATION_JSONNUMBERSPAN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>JSON 数字片段解析。</summary>
    class JsonNumberSpan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonNumberSpan() = delete;
        /// <summary>扫描 JSON 数字片段（含负号、小数与指数），返回字符数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>消费字符数；非法返回 0。</returns>
        [[nodiscard]] static SizeType Scan(StringView text, SizeType start) noexcept
        {
                if (start >= text.Length()) { return 0; }
                SizeType i = start;
                if (text[i] == '-') { ++i; }
                if (i >= text.Length()) { return 0; }
                if (text[i] == '0') { ++i; }
                else if (text[i] >= '1' && text[i] <= '9')
                {
                    while (i < text.Length() && text[i] >= '0' && text[i] <= '9') { ++i; }
                }
                else { return 0; }
                if (i < text.Length() && text[i] == '.')
                {
                    ++i;
                    const SizeType fracStart = i;
                    while (i < text.Length() && text[i] >= '0' && text[i] <= '9') { ++i; }
                    if (i == fracStart) { return 0; }
                }
                if (i < text.Length() && (text[i] == 'e' || text[i] == 'E'))
                {
                    ++i;
                    if (i < text.Length() && (text[i] == '+' || text[i] == '-')) { ++i; }
                    const SizeType expStart = i;
                    while (i < text.Length() && text[i] >= '0' && text[i] <= '9') { ++i; }
                    if (i == expStart) { return 0; }
                }
                return i - start;
        }
        /// <summary>返回数字片段视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>数字视图；非法返回空视图。</returns>
        [[nodiscard]] static StringView Content(StringView text, SizeType start) noexcept
        {
            const SizeType used = Scan(text, start); return used == 0 ? StringView() : text.SubView(start, used);
        }
        /// <summary>判定整个视图是否为合法 JSON 数字。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsNumber(StringView text) noexcept
        {
            return Scan(text, 0) == text.Length();
        }
        /// <summary>统计文本中数字片段个数（按空白或分隔符切分候选）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>数字个数。</returns>
        [[nodiscard]] static SizeType CountNumbers(StringView text) noexcept
        {
                SizeType count = 0, pos = 0;
                while (pos < text.Length())
                {
                    const SizeType used = Scan(text, pos);
                    if (used > 0) { ++count; pos += used; }
                    else { ++pos; }
                }
                return count;
        }
    };
}
#endif  // ASL_SERIALIZATION_JSONNUMBERSPAN_H
