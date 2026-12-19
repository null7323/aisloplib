// ============================================================================
//  ASL/Data/CsvEscapeFast.h
//  RFC 4180 CSV 字段转义快速路径：单遍判定 + 引号翻倍批量写 + 行写出
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  导出表格时每个字段都要判断是否含分隔符、引号或换行，含则用双引号包裹
//  并把内部引号翻倍。通用格式化逐字段拼接易产生大量小追加；本文件扫描
//  一次即可确定字段是否需要加引号，不加引号时直接追加整段视图，需要时
//  单次预留后按双引号边界写，并支持自定义分隔符/引号字符与整行写出。
// ============================================================================
#ifndef ASL_DATA_CSVESCAPEFAST_H
#define ASL_DATA_CSVESCAPEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>CSV 字段与行转义写出工具。</summary>
    class CsvEscapeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CsvEscapeFast() = delete;

        /// <summary>判断字段是否必须加引号。</summary>
        /// <param name="field">原始字段文本。</param>
        /// <param name="delimiter">字段分隔符，默认逗号。</param>
        /// <param name="quote">引号字符，默认双引号。</param>
        /// <returns>含分隔符、引号、CR 或 LF 时返回 true。</returns>
        [[nodiscard]] static bool NeedsQuotes(StringView field,
                                               char delimiter = ',',
                                               char quote = '"') noexcept
        {
            for (SizeType i = 0; i < field.Length(); ++i)
            {
                const char ch = field[i];
                if (ch == delimiter || ch == quote || ch == '\r' || ch == '\n')
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>按 RFC 4180 写出单个字段到目标字符串。</summary>
        /// <param name="field">原始字段文本。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="delimiter">字段分隔符。</param>
        /// <param name="quote">引号字符。</param>
        static void AppendField(StringView field, String& output,
                                 char delimiter = ',', char quote = '"')
        {
            if (!NeedsQuotes(field, delimiter, quote))
            {
                output.Append(field);
                return;
            }
            SizeType quotes = 0;
            for (SizeType i = 0; i < field.Length(); ++i)
            {
                if (field[i] == quote) { ++quotes; }
            }
            output.Reserve(output.Length() + field.Length() + quotes + 2);
            output.PushBack(quote);
            SizeType safeStart = 0;
            for (SizeType i = 0; i < field.Length(); ++i)
            {
                if (field[i] != quote) { continue; }
                if (i > safeStart)
                {
                    output.Append(StringView(field.Data() + safeStart, i - safeStart));
                }
                output.PushBack(quote);
                output.PushBack(quote);
                safeStart = i + 1;
            }
            if (field.Length() > safeStart)
            {
                output.Append(StringView(field.Data() + safeStart,
                                         field.Length() - safeStart));
            }
            output.PushBack(quote);
        }

        /// <summary>写出完整一行 CSV 记录（字段间以分隔符连接，末尾追加 CRLF）。</summary>
        /// <param name="fields">字段视图数组。</param>
        /// <param name="count">字段个数。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="delimiter">字段分隔符。</param>
        /// <param name="quote">引号字符。</param>
        /// <param name="lineEnding">行尾字节，默认 "\r\n"。</param>
        static void AppendRow(const StringView* fields, SizeType count,
                               String& output, char delimiter = ',',
                               char quote = '"',
                               StringView lineEnding = StringView("\r\n"))
        {
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0) { output.PushBack(delimiter); }
                AppendField(i < count ? fields[i] : StringView(), output,
                            delimiter, quote);
            }
            output.Append(lineEnding);
        }

        /// <summary>转义单字段为独立字符串。</summary>
        /// <param name="field">原始字段。</param>
        /// <param name="delimiter">分隔符。</param>
        /// <param name="quote">引号字符。</param>
        /// <returns>转义结果。</returns>
        [[nodiscard]] static String Escape(StringView field, char delimiter = ',',
                                            char quote = '"')
        {
            String output;
            AppendField(field, output, delimiter, quote);
            return output;
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_CSVESCAPEFAST_H
