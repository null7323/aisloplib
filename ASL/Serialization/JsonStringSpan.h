// ASL/Serialization/JsonStringSpan.h
// JSON 字符串片段解析
#ifndef ASL_SERIALIZATION_JSONSTRINGSPAN_H
#define ASL_SERIALIZATION_JSONSTRINGSPAN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>JSON 字符串片段解析。</summary>
    class JsonStringSpan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonStringSpan() = delete;
        /// <summary>从 start 处的双引号开始扫描 JSON 字符串，输出内容长度（不含引号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="start">起始引号位置。</param>
        /// <param name="length">输出内容长度。</param>
        /// <returns>消费的总字符数（含两侧引号）；失败返回 0。</returns>
        [[nodiscard]] static SizeType Scan(StringView text, SizeType start, SizeType& length) noexcept
        {
                length = 0;
                if (start >= text.Length() || text[start] != '"') { return 0; }
                SizeType i = start + 1;
                while (i < text.Length())
                {
                    if (text[i] == '\\') { i += 2; continue; }
                    if (text[i] == '"')
                    {
                        length = i - start - 1;
                        return i + 1 - start;
                    }
                    ++i;
                }
                return 0;
        }
        /// <summary>返回字符串字面量的内容视图（不含引号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="start">起始引号位置。</param>
        /// <returns>内容视图；失败返回空视图。</returns>
        [[nodiscard]] static StringView Content(StringView text, SizeType start) noexcept
        {
                SizeType length = 0;
                const SizeType used = Scan(text, start, length);
                return used == 0 ? StringView() : text.SubView(start + 1, length);
        }
        /// <summary>粗略统计完整双引号字面量个数（不校验上下文）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>字面量个数。</returns>
        [[nodiscard]] static SizeType CountLiterals(StringView text) noexcept
        {
                SizeType count = 0, pos = 0;
                while (pos < text.Length())
                {
                    if (text[pos] != '"') { ++pos; continue; }
                    SizeType length = 0;
                    const SizeType used = Scan(text, pos, length);
                    if (used == 0) { break; }
                    ++count;
                    pos += used;
                }
                return count;
        }
        /// <summary>判定整个视图是否为一个完整字符串字面量。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>完整字面量返回 true。</returns>
        [[nodiscard]] static bool IsQuoted(StringView text) noexcept
        {
                SizeType length = 0;
                return Scan(text, 0, length) == text.Length();
        }
    };
}
#endif  // ASL_SERIALIZATION_JSONSTRINGSPAN_H
