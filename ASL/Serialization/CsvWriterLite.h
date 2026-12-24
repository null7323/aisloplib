// ASL/Serialization/CsvWriterLite.h
// CSV 字段与行写入器
#ifndef ASL_SERIALIZATION_CSVWRITERLITE_H
#define ASL_SERIALIZATION_CSVWRITERLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>CSV 字段与行写入器工具。</summary>
    class CsvWriterLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CsvWriterLite() = delete;
        /// <summary>判断字段是否需要双引号包裹。</summary>
        /// <param name="field">字段文本。</param>
        /// <param name="delimiter">分隔符。</param>
        /// <returns>需要加引号返回 true。</returns>
        [[nodiscard]] static bool NeedsQuotes(StringView field, char delimiter = ',') noexcept
        {
            const SizeType fieldLength = field.Length();
            for (SizeType i = 0; i < fieldLength; ++i)
            {
                const char ch = field[i];
                if (ch == delimiter || ch == '"' || ch == '\r' || ch == '\n') { return true; }
            }
            return false;
        }
        /// <summary>把单个字段转义并追加到输出。</summary>
        /// <param name="field">字段文本。</param>
        /// <param name="output">输出字符串（追加）。</param>
        /// <param name="delimiter">分隔符。</param>
        /// <returns>追加字节数。</returns>
        static SizeType WriteField(StringView field, String& output, char delimiter = ',')
        {
            const SizeType start = output.Length();
            const bool quote = NeedsQuotes(field, delimiter);
            if (quote) { output.PushBack('"'); }
            const SizeType fieldLength = field.Length();
            for (SizeType i = 0; i < fieldLength; ++i)
            {
                if (quote && field[i] == '"') { output.PushBack('"'); }
                output.PushBack(field[i]);
            }
            if (quote) { output.PushBack('"'); }
            return output.Length() - start;
        }
        /// <summary>把一行字段写入输出（追加，末尾带 CRLF）。</summary>
        /// <param name="fields">字段数组。</param>
        /// <param name="count">字段数量。</param>
        /// <param name="output">输出字符串（追加）。</param>
        /// <param name="delimiter">分隔符。</param>
        /// <returns>追加字节数。</returns>
        static SizeType WriteRow(const StringView* fields, SizeType count, String& output,
                                 char delimiter = ',')
        {
            const SizeType start = output.Length();
            if (fields != nullptr)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    if (i > 0) { output.PushBack(delimiter); }
                    (void)WriteField(fields[i], output, delimiter);
                }
            }
            output.Append(StringView("\r\n"));
            return output.Length() - start;
        }
        /// <summary>把一行字段拼接为字符串（先清空，不带换行）。</summary>
        /// <param name="fields">字段数组。</param>
        /// <param name="count">字段数量。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="delimiter">分隔符。</param>
        /// <returns>输出字节数。</returns>
        static SizeType JoinRow(const StringView* fields, SizeType count, String& output,
                                char delimiter = ',')
        {
            output.Clear();
            output.Reserve(count);
            if (fields != nullptr)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    if (i > 0) { output.PushBack(delimiter); }
                    (void)WriteField(fields[i], output, delimiter);
                }
            }
            return output.Length();
        }
    };
}
#endif  // ASL_SERIALIZATION_CSVWRITERLITE_H
