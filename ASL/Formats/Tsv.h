// ============================================================================
//  ASL/Formats/Tsv.h
//  TSV（Tab-Separated Values）表格读写
//
//    * 首行作为表头，解析制表符分隔字段与双引号包裹字段；
//    * 支持 "" 转义与引号内换行/制表符；
//    * 写出规范形式；未闭合引号/列数不一致/空表报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_TSV_H
#define ASL_FORMATS_TSV_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>TSV 表格。</summary>
    struct TsvTable final
    {
        /// <summary>表头列名。</summary>
        Collections::List<String> Header;
        /// <summary>数据行列表；每行列数与 Header 相同。</summary>
        Collections::List<Collections::List<String>> Rows;
    };

    /// <summary>TSV 解析与写出。</summary>
    class Tsv final
    {
    public:
        /// <summary>解析 TSV 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, TsvTable& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            TsvTable table;
            Collections::List<Collections::List<String>> records;
            Collections::List<String> row;
            String field;
            bool inQuotes = false;
            bool fieldStarted = false;
            SizeType i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const char ch = text[i];
                if (inQuotes)
                {
                    if (ch == '"')
                    {
                        if (i + 1 < text.Length() && text[i + 1] == '"')
                        {
                            field.PushBack('"');
                            i += 2;
                            continue;
                        }
                        inQuotes = false;
                        ++i;
                        continue;
                    }
                    field.PushBack(ch);
                    ++i;
                    continue;
                }
                if (ch == '"' && !fieldStarted && field.IsEmpty())
                {
                    inQuotes = true;
                    fieldStarted = true;
                    ++i;
                    continue;
                }
                if (ch == '\t')
                {
                    row.PushBack(std::move(field));
                    field = String();
                    fieldStarted = false;
                    ++i;
                    continue;
                }
                if (ch == '\r' || ch == '\n')
                {
                    if (ch == '\r' && i + 1 < text.Length() && text[i + 1] == '\n') { i += 2; }
                    else { ++i; }
                    row.PushBack(std::move(field));
                    field = String();
                    fieldStarted = false;
                    if (!(row.Count() == 1 && row[0].IsEmpty() && records.Count() == 0 &&
                          i >= text.Length()))
                    {
                        records.PushBack(std::move(row));
                        row = Collections::List<String>();
                    }
                    continue;
                }
                field.PushBack(ch);
                fieldStarted = true;
                ++i;
            }
            if (inQuotes) { return Fail(error, "unclosed quoted field"); }
            if (fieldStarted || field.Length() > 0 || row.Count() > 0)
            {
                row.PushBack(std::move(field));
                records.PushBack(std::move(row));
            }
            if (records.Count() == 0) { return Fail(error, "empty TSV"); }
            table.Header = std::move(records[0]);
            if (table.Header.Count() == 0) { return Fail(error, "empty header"); }
            for (SizeType r = 1; r < records.Count(); ++r)
            {
                if (records[r].Count() != table.Header.Count())
                {
                    return Fail(error, "column count mismatch");
                }
                table.Rows.PushBack(std::move(records[r]));
            }
            output = std::move(table);
            return true;
        }

        /// <summary>写出 TSV 文本。</summary>
        /// <param name="table">TSV 表格。</param>
        /// <returns>TSV 文本；列数不一致时返回空串。</returns>
        [[nodiscard]] static String Write(const TsvTable& table)
        {
            if (table.Header.Count() == 0) { return String(); }
            String output;
            if (!WriteRow(table.Header, output)) { return String(); }
            for (const Collections::List<String>& row : table.Rows)
            {
                if (row.Count() != table.Header.Count()) { return String(); }
                if (!WriteRow(row, output)) { return String(); }
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool NeedsQuote(StringView field)
        {
            const SizeType fieldLength = field.Length();
            for (SizeType i = 0; i < fieldLength; ++i)
            {
                const char ch = field[i];
                if (ch == '\t' || ch == '\n' || ch == '\r' || ch == '"') { return true; }
            }
            return field.Length() > 0 && (field[0] == ' ' || field[field.Length() - 1] == ' ');
        }

        [[nodiscard]] static bool WriteRow(const Collections::List<String>& row, String& output)
        {
            for (SizeType i = 0; i < row.Count(); ++i)
            {
                if (i > 0) { output.PushBack('\t'); }
                const String& value = row[i];
                if (NeedsQuote(StringView(value)))
                {
                    output.PushBack('"');
                    for (SizeType k = 0; k < value.Length(); ++k)
                    {
                        if (value[k] == '"') { output.PushBack('"'); }
                        output.PushBack(value[k]);
                    }
                    output.PushBack('"');
                }
                else
                {
                    output.Append(value);
                }
            }
            output.PushBack('\n');
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
