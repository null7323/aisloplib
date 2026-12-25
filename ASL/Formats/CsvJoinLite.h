// ASL/Formats/CsvJoinLite.h
// CSV 行拼接
#ifndef ASL_FORMATS_CSVJOINLITE_H
#define ASL_FORMATS_CSVJOINLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CSV 行拼接。</summary>
    class CsvJoinLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CsvJoinLite() = delete;
        /// <summary>把字段视图列表拼成一行 CSV（必要时加引号并双写引号）。</summary>
        /// <param name="fields">字段列表。</param>
        /// <param name="separator">分隔字符。</param>
        /// <returns>CSV 行文本。</returns>
        [[nodiscard]] static String Join(const Collections::List<StringView>& fields, char separator) noexcept
        {
                String result;
                for (SizeType i = 0; i < fields.Count(); ++i)
                {
                    if (i != 0) { result.PushBack(separator); }
                    const StringView f = fields[i];
                    bool quote = false;
                    for (SizeType k = 0; k < f.Length(); ++k)
                    {
                        if (f[k] == separator || f[k] == '"' || f[k] == '\n' || f[k] == '\r') { quote = true; break; }
                    }
                    if (!quote) { result.Append(f); continue; }
                    result.PushBack('"');
                    for (SizeType k = 0; k < f.Length(); ++k)
                    {
                        if (f[k] == '"') { result.PushBack('"'); }
                        result.PushBack(f[k]);
                    }
                    result.PushBack('"');
                }
                return result;
        }
        /// <summary>拼接两个字段为 CSV 行。</summary>
        /// <param name="first">第一字段。</param>
        /// <param name="second">第二字段。</param>
        /// <param name="separator">分隔字符。</param>
        /// <returns>CSV 行文本。</returns>
        [[nodiscard]] static String JoinTwo(StringView first, StringView second, char separator) noexcept
        {
                Collections::List<StringView> fields;
                fields.PushBack(first);
                fields.PushBack(second);
                return Join(fields, separator);
        }
        /// <summary>计算单个字段写入 CSV 的长度。</summary>
        /// <param name="field">输入字段。</param>
        /// <param name="separator">分隔字符。</param>
        /// <returns>转义后长度。</returns>
        [[nodiscard]] static SizeType EscapedLength(StringView field, char separator) noexcept
        {
                bool quote = false;
                SizeType quotes = 0;
                for (SizeType i = 0; i < field.Length(); ++i)
                {
                    if (field[i] == '"') { ++quotes; }
                    if (field[i] == separator || field[i] == '"' || field[i] == '\n' || field[i] == '\r') { quote = true; }
                }
                return field.Length() + quotes + (quote ? 2 : 0);
        }
        /// <summary>判定字段是否需要引号包裹。</summary>
        /// <param name="field">输入字段。</param>
        /// <param name="separator">分隔字符。</param>
        /// <returns>需要引号返回 true。</returns>
        [[nodiscard]] static bool NeedsQuote(StringView field, char separator) noexcept
        {
                for (SizeType i = 0; i < field.Length(); ++i)
                {
                    const char c = field[i];
                    if (c == separator || c == '"' || c == '\n' || c == '\r') { return true; }
                }
                return false;
        }
    };
}
#endif  // ASL_FORMATS_CSVJOINLITE_H
