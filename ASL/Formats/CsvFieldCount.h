// ASL/Formats/CsvFieldCount.h
// CSV 行字段计数
#ifndef ASL_FORMATS_CSVFIELDCOUNT_H
#define ASL_FORMATS_CSVFIELDCOUNT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CSV 行字段计数。</summary>
    class CsvFieldCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CsvFieldCount() = delete;
        /// <summary>统计 CSV 行字段个数（支持引号内分隔符与双写引号）。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="separator">分隔字符。</param>
        /// <returns>字段个数。</returns>
        [[nodiscard]] static SizeType Count(StringView line, char separator) noexcept
        {
                if (line.IsEmpty()) { return 1; }
                SizeType fields = 1;
                bool inQuotes = false;
                for (SizeType i = 0; i < line.Length(); ++i)
                {
                    if (line[i] == '"')
                    {
                        if (inQuotes && i + 1 < line.Length() && line[i + 1] == '"') { ++i; }
                        else { inQuotes = !inQuotes; }
                    }
                    else if (line[i] == separator && !inQuotes) { ++fields; }
                }
                return fields;
        }
        /// <summary>取第 index 个字段的原始视图（含包裹引号）。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="separator">分隔字符。</param>
        /// <param name="index">零基字段序号。</param>
        /// <returns>字段视图；越界返回空视图。</returns>
        [[nodiscard]] static StringView FieldAt(StringView line, SizeType index, char separator) noexcept
        {
                SizeType current = 0, start = 0;
                bool inQuotes = false;
                for (SizeType i = 0; i <= line.Length(); ++i)
                {
                    if (i < line.Length() && line[i] == '"')
                    {
                        if (inQuotes && i + 1 < line.Length() && line[i + 1] == '"') { ++i; }
                        else { inQuotes = !inQuotes; }
                        continue;
                    }
                    if (i == line.Length() || (line[i] == separator && !inQuotes))
                    {
                        if (current == index) { return line.SubView(start, i - start); }
                        ++current;
                        start = i + 1;
                    }
                }
                return StringView();
        }
        /// <summary>剥离字段外侧双引号并把双写引号还原为单引号。</summary>
        /// <param name="field">原始字段视图。</param>
        /// <returns>解码后的字段文本。</returns>
        [[nodiscard]] static String Unquote(StringView field) noexcept
        {
                if (field.Length() < 2 || field[0] != '"' || field[field.Length() - 1] != '"')
                {
                    return String(field);
                }
                String result;
                const StringView inner = field.SubView(1, field.Length() - 2);
                for (SizeType i = 0; i < inner.Length(); ++i)
                {
                    if (inner[i] == '"' && i + 1 < inner.Length() && inner[i + 1] == '"') { ++i; }
                    result.PushBack(inner[i]);
                }
                return result;
        }
        /// <summary>取字段并剥离引号。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="index">字段序号。</param>
        /// <param name="separator">分隔字符。</param>
        /// <returns>解码字段文本。</returns>
        [[nodiscard]] static String DecodeField(StringView line, SizeType index, char separator) noexcept
        {
            return Unquote(FieldAt(line, index, separator));
        }
    };
}
#endif  // ASL_FORMATS_CSVFIELDCOUNT_H
