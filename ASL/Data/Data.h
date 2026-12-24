#pragma once

// ============================================================================
//  ASL/Data/Data.h
//  Data 门类汇总头（对应 System.Data）
//
//    * DataValue.h          —— DataValue / DataType / DataRowState / 数据异常
//    * DataTable.h          —— DataTable / DataColumn / DataRow / DataView /
//                              DataSet / DataRelation / DataTableReader
//    * SqlTypes.h           —— SqlInt32 / SqlString / SqlBoolean …（三值逻辑、默认 NULL）
//    * Common/DbCommon.h    —— DbConnection / DbCommand / DbDataReader /
//                              DbParameter / DbTransaction / DbProviderFactory
//
//  说明
//  --------------------------------------------------------------------------
//  这里实现的是"内存关系数据"这一层：schema、行状态、约束、表达式筛选、
//  以及提供程序契约。真正的数据库驱动（SQLite / Postgres / MySQL）只需继承
//  Common 里的抽象基类，不必修改本模块。
// ============================================================================

#include "DataValue.h"
#include "Common/DbCommon.h"
#include "DataTable.h"
#include "SqlTypes.h"
#include "PropertyGraph.h"
#include "ContentDefinedChunking.h"

// ---- 合并自 Data/BoolParseFast.h ----
// ============================================================================
//  ASL/Data/BoolParseFast.h
//  布尔文本解析与格式化：零分配 ASCII 忽略大小写匹配常见真假词
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置文件、命令行参数与表单提交中的布尔值可能写作 true/false、1/0、
//  yes/no、on/off 或 y/n。为每个词构造小写副本再比较会产生临时对象；
//  本文件直接按字面量长度逐字节忽略大小写比较，失败不改输出，并提供
//  "true"/"false" 与 "yes"/"no" 两种输出形式。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>布尔文本解析与格式化工具。</summary>
    class BoolParseFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BoolParseFast() = delete;

        /// <summary>解析常见真假词（ASCII 忽略大小写）。</summary>
        /// <param name="text">输入文本，不含首尾空白。</param>
        /// <param name="value">成功时写入解析结果；失败保持不变。</param>
        /// <returns>识别成功返回 true；未知文本返回 false。</returns>
        [[nodiscard]] static bool TryParse(StringView text, bool& value) noexcept
        {
            if (Matches(text, "true") || Matches(text, "1") || Matches(text, "yes") ||
                Matches(text, "on") || Matches(text, "y") || Matches(text, "t"))
            {
                value = true;
                return true;
            }
            if (Matches(text, "false") || Matches(text, "0") || Matches(text, "no") ||
                Matches(text, "off") || Matches(text, "n") || Matches(text, "f"))
            {
                value = false;
                return true;
            }
            return false;
        }

        /// <summary>解析布尔文本，无法识别时返回默认值。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="defaultValue">无法识别时返回的值。</param>
        /// <returns>识别出的布尔值或默认值。</returns>
        [[nodiscard]] static bool ParseOrDefault(StringView text,
                                                   bool defaultValue) noexcept
        {
            bool value = defaultValue;
            if (!TryParse(text, value)) { return defaultValue; }
            return value;
        }

        /// <summary>把布尔值格式化为 "true" 或 "false"。</summary>
        /// <param name="value">布尔值。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Format(bool value, String& output)
        {
            static const char trueText[] = "true";
            static const char falseText[] = "false";
            const char* text = value ? trueText : falseText;
            output.Clear();
            if (value)
            {
                output.Reserve(4);
                for (SizeType i = 0; i < 4; ++i) { output.PushBack(text[i]); }
                return 4;
            }
            output.Reserve(5);
            for (SizeType i = 0; i < 5; ++i) { output.PushBack(text[i]); }
            return 5;
        }

        /// <summary>把布尔值格式化为 "yes" 或 "no"。</summary>
        /// <param name="value">布尔值。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType FormatYesNo(bool value, String& output)
        {
            output.Clear();
            if (value)
            {
                output.PushBack('y');
                output.PushBack('e');
                output.PushBack('s');
                return 3;
            }
            output.PushBack('n');
            output.PushBack('o');
            return 2;
        }

    private:
        [[nodiscard]] static char Lower(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch + 32) : ch;
        }

        [[nodiscard]] static bool Matches(StringView text,
                                            const char* literal) noexcept
        {
            SizeType i = 0;
            while (literal[i] != '\0')
            {
                if (i >= text.Length() || Lower(text[i]) != Lower(literal[i]))
                {
                    return false;
                }
                ++i;
            }
            return i == text.Length();
        }
    };
}  // namespace ASL::Data

// ---- 合并自 Data/CellAddressFast.h ----
// ============================================================================
//  ASL/Data/CellAddressFast.h
//  电子表格单元格地址：A1 / $AB$12 解析与格式化（双射 26 进制列名）
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>电子表格单元格地址解析与格式化（行列均从 1 开始）。</summary>
    class CellAddressFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CellAddressFast() = delete;

        /// <summary>解析 A1 风格地址（允许 $ 绝对引用标记）。</summary>
        /// <param name="text">地址文本，如 "A1"、"$AB$12"。</param>
        /// <param name="row">输出行号（1 起）。</param>
        /// <param name="column">输出列号（1 起，A=1）。</param>
        /// <returns>格式合法返回 true；失败时输出为 0。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt32& row,
                                        UInt32& column) noexcept
        {
            row = 0;
            column = 0;
            SizeType position = 0;
            if (position < text.Length() && text[position] == '$') { ++position; }
            const SizeType lettersStart = position;
            UInt32 parsedColumn = 0;
            while (position < text.Length() && IsAsciiLetter(text[position]))
            {
                const UInt32 digit = static_cast<UInt32>(Upper(text[position]) - 'A') + 1u;
                if (parsedColumn > (0xFFFFFFFFu - digit) / 26u) { return false; }
                parsedColumn = parsedColumn * 26u + digit;
                ++position;
            }
            if (position == lettersStart) { return false; }
            if (position < text.Length() && text[position] == '$') { ++position; }
            const SizeType digitsStart = position;
            UInt32 parsedRow = 0;
            while (position < text.Length() && text[position] >= '0' && text[position] <= '9')
            {
                const UInt32 digit = static_cast<UInt32>(text[position] - '0');
                if (parsedRow > (0xFFFFFFFFu - digit) / 10u) { return false; }
                parsedRow = parsedRow * 10u + digit;
                ++position;
            }
            if (position == digitsStart || position != text.Length()) { return false; }
            if (parsedRow == 0 || parsedColumn == 0) { return false; }
            row = parsedRow;
            column = parsedColumn;
            return true;
        }

        /// <summary>格式化行列号为 A1 风格地址。</summary>
        /// <param name="row">行号（1 起）。</param>
        /// <param name="column">列号（1 起）。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="absolute">是否给行列都加 $ 绝对引用标记。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] static bool Format(UInt32 row, UInt32 column, String& output,
                                          bool absolute = false)
        {
            output.Clear();
            if (row == 0 || column == 0) { return false; }
            if (absolute) { output.PushBack('$'); }
            AppendColumnName(column, output);
            if (absolute) { output.PushBack('$'); }
            AppendRowNumber(row, output);
            return true;
        }

        /// <summary>把列号转换为列名（1 -> A，26 -> Z，27 -> AA）。</summary>
        /// <param name="column">列号（1 起）。</param>
        /// <returns>列名；0 返回空串。</returns>
        [[nodiscard]] static String ColumnName(UInt32 column)
        {
            String output;
            if (column == 0) { return output; }
            AppendColumnName(column, output);
            return output;
        }

    private:
        /// <summary>是否 ASCII 字母。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>字母返回 true。</returns>
        [[nodiscard]] static bool IsAsciiLetter(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
        }

        /// <summary>转为大写。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>大写字符。</returns>
        [[nodiscard]] static char Upper(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') ? static_cast<char>(ch - 'a' + 'A') : ch;
        }

        /// <summary>追加双射 26 进制列名。</summary>
        /// <param name="column">列号（1 起）。</param>
        /// <param name="output">目标字符串。</param>
        static void AppendColumnName(UInt32 column, String& output)
        {
            char buffer[16];
            SizeType count = 0;
            UInt32 value = column;
            while (value > 0 && count < 16)
            {
                --value;
                buffer[count++] = static_cast<char>('A' + value % 26u);
                value /= 26u;
            }
            while (count > 0)
            {
                output.PushBack(buffer[--count]);
            }
        }

        /// <summary>追加十进制行号。</summary>
        /// <param name="row">行号。</param>
        /// <param name="output">目标字符串。</param>
        static void AppendRowNumber(UInt32 row, String& output)
        {
            char buffer[16];
            SizeType count = 0;
            UInt32 value = row;
            do
            {
                buffer[count++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            } while (value != 0 && count < 16);
            while (count > 0)
            {
                output.PushBack(buffer[--count]);
            }
        }
    };
}  // namespace ASL::Data

// ---- 合并自 Data/CsvEscapeFast.h ----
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
            const SizeType fieldLength = field.Length();
            for (SizeType i = 0; i < fieldLength; ++i)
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
            const SizeType fieldLength = field.Length();
            for (SizeType i = 0; i < fieldLength; ++i)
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

// ---- 合并自 Data/CsvScanFast.h ----
// ============================================================================
//  ASL/Data/CsvScanFast.h
//  RFC 4180 CSV 零拷贝流式扫描：视图字段、无字符串复制、单次顺序扫描
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  CsvReader 为每行字段分配独立 String，处理大批量表格时会重复拷贝字节。
//  本文件保持与 CsvReader 默认方言一致的语义（跳过空行、支持引号内换行、
//  双写引号转义、UTF-8 BOM 跳过），但所有字段都是指向原缓冲的 StringView；含双写引号的字段
//  返回原始内部视图，调用 UnescapeQuoted 可还原为拥有内存的字符串。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Data
{
    /// <summary>CSV 零拷贝流式扫描器。</summary>
    class CsvScanFast final
    {
    public:
        /// <summary>扫描游标：记录源视图与当前字节偏移。</summary>
        struct Cursor
        {
            /// <summary>完整 CSV 文本。</summary>
            StringView Source;
            /// <summary>下一个待读取字节偏移。</summary>
            SizeType Offset = 0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        CsvScanFast() = delete;

        /// <summary>创建指向文本起点的游标（跳过 UTF-8 BOM）。</summary>
        /// <param name="text">CSV 文本。</param>
        /// <returns>初始游标。</returns>
        [[nodiscard]] static Cursor Begin(StringView text) noexcept
        {
            SizeType start = 0;
            if (text.Length() >= 3 &&
                static_cast<UInt8>(text[0]) == 0xEFu &&
                static_cast<UInt8>(text[1]) == 0xBBu &&
                static_cast<UInt8>(text[2]) == 0xBFu)
            {
                start = 3;
            }
            return Cursor{text, start};
        }

        /// <summary>读取下一非空行的字段视图。</summary>
        /// <param name="cursor">读写游标，失败或结束时保持在行首。</param>
        /// <param name="fields">输出的字段视图列表（调用前清空）。</param>
        /// <param name="error">可选错误输出；成功时清空。</param>
        /// <param name="delimiter">字段分隔符，默认逗号。</param>
        /// <param name="quote">引号字符，默认双引号。</param>
        /// <returns>读到非空行返回 true；到达末尾返回 false；格式错误亦返回 false 并写入 error。</returns>
        static bool NextRow(Cursor& cursor, Collections::List<StringView>& fields,
                            String* error = nullptr, char delimiter = ',',
                            char quote = '"')
        {
            if (error != nullptr) { error->Clear(); }
            fields.Clear();
            StringView source = cursor.Source;
            SizeType pos = cursor.Offset;
            const SizeType length = source.Length();
            while (pos < length)
            {
                if (source[pos] == '\r' || source[pos] == '\n')
                {
                    SkipLineBreak(source, pos);
                    continue;
                }
                if (IsBlankLine(source, pos)) { break; }
                break;
            }
            if (pos >= length)
            {
                cursor.Offset = length;
                return false;
            }
            for (;;)
            {
                if (pos < length && source[pos] == quote)
                {
                    ++pos;
                    const SizeType contentStart = pos;
                    bool closed = false;
                    while (pos < length)
                    {
                        if (source[pos] == quote)
                        {
                            if (pos + 1 < length && source[pos + 1] == quote)
                            {
                                pos += 2;
                                continue;
                            }
                            closed = true;
                            break;
                        }
                        ++pos;
                    }
                    if (!closed)
                    {
                        SetError(error, String("unclosed quoted field"));
                        return false;
                    }
                    fields.PushBack(source.SubView(contentStart, pos - contentStart));
                    ++pos;
                    if (pos < length && source[pos] != delimiter &&
                        source[pos] != '\r' && source[pos] != '\n')
                    {
                        SetError(error, String("unexpected character after quote"));
                        return false;
                    }
                }
                else
                {
                    const SizeType start = pos;
                    while (pos < length && source[pos] != delimiter &&
                           source[pos] != '\r' && source[pos] != '\n')
                    {
                        ++pos;
                    }
                    fields.PushBack(source.SubView(start, pos - start));
                }
                if (pos >= length)
                {
                    cursor.Offset = length;
                    return true;
                }
                if (source[pos] == delimiter)
                {
                    ++pos;
                    if (pos >= length)
                    {
                        fields.PushBack(StringView());
                        cursor.Offset = length;
                        return true;
                    }
                    continue;
                }
                SkipLineBreak(source, pos);
                cursor.Offset = pos;
                return true;
            }
        }

        /// <summary>把引号字段的内部原始视图还原为单个引号字符（双写引号 → 引号）。</summary>
        /// <param name="inner">去掉首尾引号后的字段视图。</param>
        /// <param name="output">还原结果（调用前清空）。</param>
        /// <param name="quote">引号字符，默认双引号。</param>
        static void UnescapeQuoted(StringView inner, String& output,
                                   char quote = '"')
        {
            output.Clear();
            output.Reserve(inner.Length());
            const SizeType innerLength = inner.Length();
            for (SizeType i = 0; i < innerLength; ++i)
            {
                if (inner[i] == quote && i + 1 < inner.Length() && inner[i + 1] == quote)
                {
                    output.PushBack(quote);
                    ++i;
                }
                else
                {
                    output.PushBack(inner[i]);
                }
            }
        }

        /// <summary>一次性扫描全部非空行。</summary>
        /// <param name="text">CSV 文本。</param>
        /// <param name="rows">输出行列表；失败时保持原状。</param>
        /// <param name="error">可选错误输出。</param>
        /// <returns>全部解析成功返回 true。</returns>
        static bool ReadAll(StringView text,
                            Collections::List<Collections::List<StringView>>& rows,
                            String* error = nullptr)
        {
            Collections::List<Collections::List<StringView>> collected;
            Cursor cursor = Begin(text);
            Collections::List<StringView> fields;
            while (cursor.Offset < text.Length())
            {
                if (!NextRow(cursor, fields, error))
                {
                    if (error != nullptr && !error->IsEmpty()) { return false; }
                    break;
                }
                collected.PushBack(fields);
            }
            rows = std::move(collected);
            return true;
        }

    private:
        static void SetError(String* error, const String& message)
        {
            if (error != nullptr) { *error = message; }
        }

        static void SkipLineBreak(StringView text, SizeType& pos) noexcept
        {
            if (pos < text.Length() && text[pos] == '\r')
            {
                ++pos;
                if (pos < text.Length() && text[pos] == '\n') { ++pos; }
            }
            else if (pos < text.Length() && text[pos] == '\n')
            {
                ++pos;
            }
        }

        static bool IsBlankLine(StringView text, SizeType pos) noexcept
        {
            while (pos < text.Length() && (text[pos] == ' ' || text[pos] == '\t'))
            {
                ++pos;
            }
            return pos >= text.Length() || text[pos] == '\r' || text[pos] == '\n';
        }
    };
}  // namespace ASL::Data

// ---- 合并自 Data/DecimalFormatFast.h ----
// ============================================================================
//  ASL/Data/DecimalFormatFast.h
//  整数千分位分组快速路径：栈上逆序取位 + 前导组长度直接写缓冲
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  报表、日志与界面展示需要把整数按千分位分隔输出，先 to_string 再插入
//  分隔符会多次分配并逐字符搬移。本文件在栈上逆序收集十进制数字（最多
//  20 位），计算首组长度后一次预留并顺序写出"数字组+分隔符"，对
//  INT64_MIN 使用无符号绝对值避免取负溢出，支持自定义分隔符（0 则不分隔）。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>整数千分位分组格式化工具。</summary>
    class DecimalFormatFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DecimalFormatFast() = delete;

        /// <summary>把无符号整数分组追加到目标字符串。</summary>
        /// <param name="value">非负整数。</param>
        /// <param name="separator">千分位分隔符；0 表示不插入分隔符。</param>
        /// <param name="output">追加目标。</param>
        static void AppendUnsigned(UInt64 value, char separator, String& output)
        {
            char reversed[20];
            SizeType digits = 0;
            if (value == 0)
            {
                reversed[digits++] = '0';
            }
            else
            {
                while (value != 0)
                {
                    reversed[digits++] = static_cast<char>('0' + (value % 10));
                    value /= 10;
                }
            }
            const SizeType separators = (separator != 0 && digits > 3)
                                            ? (digits - 1) / 3 : 0;
            output.Reserve(output.Length() + digits + separators);
            SizeType remaining = digits;
            SizeType groupLength = digits % 3;
            if (groupLength == 0) { groupLength = 3; }
            while (remaining > 0)
            {
                for (SizeType k = 0; k < groupLength; ++k)
                {
                    output.PushBack(reversed[--remaining]);
                }
                if (remaining > 0)
                {
                    if (separator != 0) { output.PushBack(separator); }
                    groupLength = 3;
                }
            }
        }

        /// <summary>把有符号整数分组追加到目标字符串。</summary>
        /// <param name="value">有符号整数。</param>
        /// <param name="separator">千分位分隔符；0 表示不插入分隔符。</param>
        /// <param name="output">追加目标。</param>
        static void AppendSigned(Int64 value, char separator, String& output)
        {
            UInt64 magnitude = 0;
            if (value < 0)
            {
                output.PushBack('-');
                magnitude = static_cast<UInt64>(-(value + 1)) + 1ull;
            }
            else
            {
                magnitude = static_cast<UInt64>(value);
            }
            AppendUnsigned(magnitude, separator, output);
        }

        /// <summary>格式化无符号整数为分组字符串。</summary>
        /// <param name="value">非负整数。</param>
        /// <param name="separator">千分位分隔符。</param>
        /// <returns>分组后的十进制文本。</returns>
        [[nodiscard]] static String FormatUnsigned(UInt64 value,
                                                    char separator = ',')
        {
            String output;
            AppendUnsigned(value, separator, output);
            return output;
        }

        /// <summary>格式化有符号整数为分组字符串。</summary>
        /// <param name="value">有符号整数。</param>
        /// <param name="separator">千分位分隔符。</param>
        /// <returns>分组后的十进制文本。</returns>
        [[nodiscard]] static String Format(Int64 value, char separator = ',')
        {
            String output;
            AppendSigned(value, separator, output);
            return output;
        }
    };
}  // namespace ASL::Data

// ---- 合并自 Data/FixedWidthFast.h ----
// ============================================================================
//  ASL/Data/FixedWidthFast.h
//  定宽字段解析与格式化：按列宽切分、可选裁剪与补齐
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>定宽文本记录的字段切分与格式化。</summary>
    class FixedWidthFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FixedWidthFast() = delete;

        /// <summary>按列宽切分一行定宽文本。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="widths">各字段列宽数组。</param>
        /// <param name="fieldCount">字段数量。</param>
        /// <param name="fields">输出视图列表（指向 line，先清空）。</param>
        /// <param name="trim">是否裁剪字段首尾空格与制表符。</param>
        /// <returns>参数合法返回 true；行短于列宽时缺失字段为空视图。</returns>
        static bool Parse(StringView line, const SizeType* widths,
                          SizeType fieldCount,
                          Collections::List<StringView>& fields,
                          bool trim = true)
        {
            fields.Clear();
            fields.Reserve(line.Length());
            if (widths == nullptr || fieldCount == 0) { return false; }
            SizeType position = 0;
            for (SizeType index = 0; index < fieldCount; ++index)
            {
                const SizeType width = widths[index];
                if (position >= line.Length() || width == 0)
                {
                    fields.PushBack(StringView());
                }
                else
                {
                    const SizeType available = line.Length() - position;
                    const SizeType take = width < available ? width : available;
                    StringView field = line.SubString(position, take);
                    if (trim)
                    {
                        SizeType start = 0;
                        SizeType end = field.Length();
                        while (start < end && (field[start] == ' ' || field[start] == '\t'))
                        {
                            ++start;
                        }
                        while (end > start &&
                               (field[end - 1] == ' ' || field[end - 1] == '\t'))
                        {
                            --end;
                        }
                        field = field.SubString(start, end - start);
                    }
                    fields.PushBack(field);
                }
                position += width;
            }
            return true;
        }

        /// <summary>按列宽格式化字段数组，不足补 pad，超出截断。</summary>
        /// <param name="fields">字段视图数组。</param>
        /// <param name="widths">各字段列宽。</param>
        /// <param name="count">字段数量。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="pad">填充字符，默认空格。</param>
        /// <returns>输出字节数；参数非法返回 0。</returns>
        static SizeType Format(const StringView* fields, const SizeType* widths,
                               SizeType count, String& output, char pad = ' ')
        {
            output.Clear();
            output.Reserve(count);
            if (fields == nullptr || widths == nullptr || count == 0) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType width = widths[index];
                const StringView field = fields[index];
                for (SizeType column = 0; column < width; ++column)
                {
                    output.PushBack(column < field.Length() ? field[column] : pad);
                }
            }
            return output.Length();
        }
    };
}  // namespace ASL::Data

// ---- 合并自 Data/ScaledDecimalFast.h ----
// ============================================================================
//  ASL/Data/ScaledDecimalFast.h
//  定点十进制解析/格式化/缩放：无浮点，精确到 10^-9 并带溢出检查
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  金额、税率、传感器读数与配置常量用二进制浮点表示会产生舍入误差。
//  本文件把 "12.34" 直接解析为按 10^scale 放大的 Int64 定点值，格式化
//  时仅用整数除法与补零，缩放时按 10 的幂精确乘除并检查溢出，全程不经过
//  浮点路径，适合账务与协议字段。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>Int64 定点十进制解析、格式化与比例缩放工具。</summary>
    class ScaledDecimalFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ScaledDecimalFast() = delete;

        /// <summary>把十进制文本解析为放大 10^scale 的定点整数。</summary>
        /// <param name="text">可带正负号与小数点的十进制文本，不接受空白。</param>
        /// <param name="scale">小数位数，范围 0..9。</param>
        /// <param name="output">成功时写入定点值；失败保持不变。</param>
        /// <returns>解析成功返回 true；格式非法、小数位过多或溢出返回 false。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt32 scale,
                                          Int64& output) noexcept
        {
            if (scale > 9 || text.IsEmpty()) { return false; }
            SizeType pos = 0;
            bool negative = false;
            if (text[pos] == '+' || text[pos] == '-')
            {
                negative = text[pos] == '-';
                ++pos;
            }
            if (pos >= text.Length()) { return false; }
            const UInt64 limit = 9223372036854775807ull;
            UInt64 magnitude = 0;
            UInt32 fractionDigits = 0;
            bool afterDot = false;
            bool sawDigit = false;
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                const char ch = text[pos];
                if (ch >= '0' && ch <= '9')
                {
                    sawDigit = true;
                    if (afterDot)
                    {
                        if (fractionDigits >= scale) { return false; }
                        ++fractionDigits;
                    }
                    const UInt32 digit = static_cast<UInt32>(ch - '0');
                    if (magnitude > (limit - digit) / 10ull) { return false; }
                    magnitude = magnitude * 10ull + digit;
                    ++pos;
                }
                else if (ch == '.' && !afterDot)
                {
                    afterDot = true;
                    ++pos;
                }
                else
                {
                    return false;
                }
            }
            if (!sawDigit) { return false; }
            while (fractionDigits < scale)
            {
                if (magnitude > limit / 10ull) { return false; }
                magnitude *= 10ull;
                ++fractionDigits;
            }
            const Int64 value = static_cast<Int64>(magnitude);
            output = negative ? -value : value;
            return true;
        }

        /// <summary>把定点整数格式化为带指定小数位的十进制文本。</summary>
        /// <param name="value">定点整数。</param>
        /// <param name="scale">小数位数，范围 0..9。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>成功返回 true；scale 超范围返回 false 且不修改输出。</returns>
        [[nodiscard]] static bool Format(Int64 value, UInt32 scale, String& output)
        {
            if (scale > 9) { return false; }
            output.Clear();
            const UInt64 magnitude = value < 0
                                   ? (0ull - static_cast<UInt64>(value))
                                   : static_cast<UInt64>(value);
            const UInt64 divisor = Pow10(scale);
            const UInt64 integerPart = magnitude / divisor;
            UInt64 fraction = magnitude % divisor;
            if (value < 0) { output.PushBack('-'); }
            char digits[24];
            SizeType digitCount = 0;
            UInt64 remaining = integerPart;
            do
            {
                digits[digitCount++] = static_cast<char>('0' + remaining % 10ull);
                remaining /= 10ull;
            } while (remaining != 0);
            output.Reserve(output.Length() + digitCount + scale + 1);
            for (SizeType i = digitCount; i > 0; --i)
            {
                output.PushBack(digits[i - 1]);
            }
            if (scale > 0)
            {
                output.PushBack('.');
                char fractionDigits[10] = {};
                for (UInt32 i = scale; i > 0; --i)
                {
                    fractionDigits[i - 1] = static_cast<char>('0' + fraction % 10ull);
                    fraction /= 10ull;
                }
                for (UInt32 i = 0; i < scale; ++i)
                {
                    output.PushBack(fractionDigits[i]);
                }
            }
            return true;
        }

        /// <summary>把定点值从一种小数位缩放到另一种小数位。</summary>
        /// <param name="value">原始定点值。</param>
        /// <param name="fromScale">原始小数位数，范围 0..9。</param>
        /// <param name="toScale">目标小数位数，范围 0..9。</param>
        /// <param name="output">成功时写入缩放结果；失败保持不变。</param>
        /// <returns>成功返回 true；小数位非法或放大溢出返回 false。</returns>
        [[nodiscard]] static bool Rescale(Int64 value, UInt32 fromScale,
                                            UInt32 toScale, Int64& output) noexcept
        {
            if (fromScale > 9 || toScale > 9) { return false; }
            if (fromScale == toScale)
            {
                output = value;
                return true;
            }
            if (toScale > fromScale)
            {
                const UInt64 factor = Pow10(toScale - fromScale);
                if (value > 0)
                {
                    if (static_cast<UInt64>(value) > 9223372036854775807ull / factor)
                    {
                        return false;
                    }
                }
                else if (value < 0)
                {
                    const UInt64 magnitude = 0ull - static_cast<UInt64>(value);
                    if (magnitude > 9223372036854775808ull / factor)
                    {
                        return false;
                    }
                }
                output = value * static_cast<Int64>(factor);
                return true;
            }
            const UInt64 factor = Pow10(fromScale - toScale);
            output = value / static_cast<Int64>(factor);
            return true;
        }

    private:
        [[nodiscard]] static UInt64 Pow10(UInt32 exponent) noexcept
        {
            UInt64 value = 1;
            for (UInt32 i = 0; i < exponent; ++i) { value *= 10ull; }
            return value;
        }
    };
}  // namespace ASL::Data

// ---- 合并自 Data/SliceSpecFast.h ----
// ============================================================================
//  ASL/Data/SliceSpecFast.h
//  Python 风格切片说明（start:stop:step）解析与正步长区间归一化
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>切片说明（step 仅支持正数）。</summary>
    struct SliceSpec
    {
        /// <summary>是否显式给出起点。</summary>
        bool HasStart = false;
        /// <summary>是否显式给出终点。</summary>
        bool HasStop = false;
        /// <summary>是否显式给出步长。</summary>
        bool HasStep = false;
        /// <summary>起点原始值（负数从末尾计）。</summary>
        Int64 Start = 0;
        /// <summary>终点原始值（负数从末尾计）。</summary>
        Int64 Stop = 0;
        /// <summary>步长（正数，默认 1）。</summary>
        Int64 Step = 1;
    };

    /// <summary>切片表达式解析与区间计算。</summary>
    class SliceSpecFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SliceSpecFast() = delete;

        /// <summary>解析 start:stop[:step] 形式的切片说明。</summary>
        /// <param name="text">切片文本，如 "1:5"、":3"、"::2"、"-3:"。</param>
        /// <param name="spec">输出切片说明（失败时重置为默认）。</param>
        /// <returns>格式合法且步长为正返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, SliceSpec& spec)
        {
            spec = SliceSpec();
            if (text.IsEmpty()) { return false; }
            SizeType colon1 = InvalidIndex;
            SizeType colon2 = InvalidIndex;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (text[index] != ':') { continue; }
                if (colon1 == InvalidIndex)
                {
                    colon1 = index;
                }
                else if (colon2 == InvalidIndex)
                {
                    colon2 = index;
                }
                else
                {
                    return false;
                }
            }
            if (colon1 == InvalidIndex) { return false; }
            const StringView part0 = text.SubString(0, colon1);
            const SizeType part1End = colon2 == InvalidIndex ? text.Length() : colon2;
            const StringView part1 =
                text.SubString(colon1 + 1, part1End - colon1 - 1);
            const StringView part2 = colon2 == InvalidIndex
                                         ? StringView()
                                         : text.SubString(colon2 + 1);
            if (!part0.IsEmpty())
            {
                if (!ParseInteger(part0, spec.Start)) { return false; }
                spec.HasStart = true;
            }
            if (!part1.IsEmpty())
            {
                if (!ParseInteger(part1, spec.Stop)) { return false; }
                spec.HasStop = true;
            }
            if (!part2.IsEmpty())
            {
                if (!ParseInteger(part2, spec.Step)) { return false; }
                if (spec.Step <= 0) { return false; }
                spec.HasStep = true;
            }
            return true;
        }

        /// <summary>把切片说明归一化为 [begin, end) 区间、步长与元素个数。</summary>
        /// <param name="spec">切片说明。</param>
        /// <param name="length">序列长度。</param>
        /// <param name="begin">输出起始下标（0..length）。</param>
        /// <param name="end">输出结束下标（0..length）。</param>
        /// <param name="step">输出步长。</param>
        /// <param name="count">输出选中元素个数。</param>
        static void Resolve(const SliceSpec& spec, SizeType length,
                            SizeType& begin, SizeType& end,
                            SizeType& step, SizeType& count) noexcept
        {
            const Int64 len = static_cast<Int64>(length);
            auto normalize = [len](Int64 value) -> Int64
            {
                if (value < 0) { value += len; }
                if (value < 0) { return 0; }
                if (value > len) { return len; }
                return value;
            };
            const Int64 start = spec.HasStart ? normalize(spec.Start) : 0;
            const Int64 stop = spec.HasStop ? normalize(spec.Stop) : len;
            step = spec.Step > 0 ? static_cast<SizeType>(spec.Step) : 1u;
            begin = static_cast<SizeType>(start);
            end = static_cast<SizeType>(stop);
            if (end <= begin)
            {
                count = 0;
            }
            else
            {
                count = (end - begin + step - 1) / step;
            }
        }

    private:
        /// <summary>解析十进制有符号整数（不允许空格与加号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>合法且不溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInteger(StringView text,
                                                 Int64& value) noexcept
        {
            if (text.IsEmpty()) { return false; }
            SizeType position = 0;
            bool negative = false;
            if (text[0] == '-')
            {
                negative = true;
                position = 1;
                if (position >= text.Length()) { return false; }
            }
            UInt64 magnitude = 0;
            for (; position < text.Length(); ++position)
            {
                const char ch = text[position];
                if (ch < '0' || ch > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (magnitude > (9223372036854775807ull - digit) / 10ull)
                {
                    return false;
                }
                magnitude = magnitude * 10ull + digit;
            }
            if (negative)
            {
                value = -static_cast<Int64>(magnitude);
            }
            else
            {
                value = static_cast<Int64>(magnitude);
            }
            return true;
        }
    };
}  // namespace ASL::Data

// ---- 合并自 Data/TableColumnFast.h ----
// ============================================================================
//  ASL/Data/TableColumnFast.h
//  数值列统计快速路径：最小/最大/总和/均值/总体方差单遍或两遍计算
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  表格分析、监控指标与数据质量概览需要对 Int64 列做基础统计。逐列调用
//  多个通用算法会产生多趟遍历；本文件一次遍历得到最小/最大/总和，再以
//  第二遍计算总体方差（避免 E[x^2]-E[x]^2 在均值大、方差小时灾难性抵消），
//  全部写入调用方提供的 Stats 结构，空列给出确定零值。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Data
{
    /// <summary>数值列统计计算器。</summary>
    class TableColumnFast final
    {
    public:
        /// <summary>整列描述统计结果。</summary>
        struct Stats
        {
            /// <summary>样本元素个数。</summary>
            SizeType Count = 0;
            /// <summary>最小值（空列为 0）。</summary>
            Int64 Min = 0;
            /// <summary>最大值（空列为 0）。</summary>
            Int64 Max = 0;
            /// <summary>元素总和（模 2^64 环绕语义，Int64 精确累加可能溢出）。</summary>
            Int64 Sum = 0;
            /// <summary>算术均值（空列为 0）。</summary>
            double Mean = 0.0;
            /// <summary>总体方差（除以 Count；空列/单元素为 0）。</summary>
            double Variance = 0.0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        TableColumnFast() = delete;

        /// <summary>计算列的基础统计信息。</summary>
        /// <param name="data">Int64 数据数组（count 为 0 时可为空）。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">统计结果（覆盖写入）。</param>
        static void Analyze(const Int64* data, SizeType count, Stats& output)
        {
            Stats result;
            result.Count = count;
            if (data == nullptr || count == 0)
            {
                output = result;
                return;
            }
            Int64 minimum = data[0];
            Int64 maximum = data[0];
            Int64 sum = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                const Int64 value = data[i];
                if (value < minimum) { minimum = value; }
                if (value > maximum) { maximum = value; }
                sum = static_cast<Int64>(static_cast<UInt64>(sum) +
                                         static_cast<UInt64>(value));
            }
            result.Min = minimum;
            result.Max = maximum;
            result.Sum = sum;
            const double mean = static_cast<double>(sum) / static_cast<double>(count);
            result.Mean = mean;
            double squared = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double difference = static_cast<double>(data[i]) - mean;
                squared += difference * difference;
            }
            result.Variance = squared / static_cast<double>(count);
            output = result;
        }

        /// <summary>计算数组元素总和。</summary>
        /// <param name="data">数据数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>总和；空数组返回 0。</returns>
        [[nodiscard]] static Int64 Sum(const Int64* data, SizeType count) noexcept
        {
            Int64 sum = 0;
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                sum = static_cast<Int64>(static_cast<UInt64>(sum) +
                                         static_cast<UInt64>(data[i]));
            }
            return sum;
        }

        /// <summary>计算数组算术均值。</summary>
        /// <param name="data">数据数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>均值；空数组返回 0。</returns>
        [[nodiscard]] static double Mean(const Int64* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0.0; }
            return static_cast<double>(Sum(data, count)) / static_cast<double>(count);
        }
    };
}  // namespace ASL::Data

// ---- 合并自 Data/TableSortFast.h ----
// ============================================================================
//  ASL/Data/TableSortFast.h
//  表格行索引排序与排名：稳定归并 + 排序索引回填稠密秩
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  表格视图按列排序时不应搬移整行数据，而只重排行索引；CSV 数值列与
//  文本列又常需要并列排名。本文件在调用方提供的 order/scratch 数组上
//  对行索引做稳定归并排序（等值保持原始行序），并可直接把排序结果转成
//  0 基稠密排名，所有比较只访问单列值数组。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>单列值的行索引排序与稠密排名工具。</summary>
    class TableSortFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TableSortFast() = delete;

        /// <summary>按 Int64 列值升序稳定排序行索引。</summary>
        /// <param name="values">列值数组。</param>
        /// <param name="rowCount">行数。</param>
        /// <param name="order">输出行索引数组，长度 rowCount。</param>
        /// <param name="scratch">归并工作区，长度 rowCount。</param>
        /// <returns>成功返回 true；行数大于 0 且空指针返回 false。</returns>
        [[nodiscard]] static bool SortByInt64(const Int64* values, SizeType rowCount,
                                                SizeType* order,
                                                SizeType* scratch) noexcept
        {
            if (rowCount == 0) { return true; }
            if (values == nullptr || order == nullptr || scratch == nullptr)
            {
                return false;
            }
            for (SizeType i = 0; i < rowCount; ++i) { order[i] = i; }
            for (SizeType width = 1; width < rowCount; width *= 2)
            {
                const SizeType block = width * 2;
                for (SizeType left = 0; left < rowCount; left += block)
                {
                    SizeType middle = left + width;
                    if (middle > rowCount) { middle = rowCount; }
                    SizeType right = left + block;
                    if (right > rowCount) { right = rowCount; }
                    SizeType i = left;
                    SizeType j = middle;
                    SizeType out = left;
                    while (i < middle && j < right)
                    {
                        if (values[order[j]] < values[order[i]])
                        {
                            scratch[out++] = order[j++];
                        }
                        else
                        {
                            scratch[out++] = order[i++];
                        }
                    }
                    while (i < middle) { scratch[out++] = order[i++]; }
                    while (j < right) { scratch[out++] = order[j++]; }
                }
                for (SizeType i = 0; i < rowCount; ++i) { order[i] = scratch[i]; }
            }
            return true;
        }

        /// <summary>按字符串视图列值字典序升序稳定排序行索引。</summary>
        /// <param name="values">列值视图数组。</param>
        /// <param name="rowCount">行数。</param>
        /// <param name="order">输出行索引数组，长度 rowCount。</param>
        /// <param name="scratch">归并工作区，长度 rowCount。</param>
        /// <returns>成功返回 true；行数大于 0 且空指针返回 false。</returns>
        [[nodiscard]] static bool SortByString(const StringView* values,
                                                 SizeType rowCount,
                                                 SizeType* order,
                                                 SizeType* scratch) noexcept
        {
            if (rowCount == 0) { return true; }
            if (values == nullptr || order == nullptr || scratch == nullptr)
            {
                return false;
            }
            for (SizeType i = 0; i < rowCount; ++i) { order[i] = i; }
            for (SizeType width = 1; width < rowCount; width *= 2)
            {
                const SizeType block = width * 2;
                for (SizeType left = 0; left < rowCount; left += block)
                {
                    SizeType middle = left + width;
                    if (middle > rowCount) { middle = rowCount; }
                    SizeType right = left + block;
                    if (right > rowCount) { right = rowCount; }
                    SizeType i = left;
                    SizeType j = middle;
                    SizeType out = left;
                    while (i < middle && j < right)
                    {
                        if (LessView(values[order[j]], values[order[i]]))
                        {
                            scratch[out++] = order[j++];
                        }
                        else
                        {
                            scratch[out++] = order[i++];
                        }
                    }
                    while (i < middle) { scratch[out++] = order[i++]; }
                    while (j < right) { scratch[out++] = order[j++]; }
                }
                for (SizeType i = 0; i < rowCount; ++i) { order[i] = scratch[i]; }
            }
            return true;
        }

        /// <summary>按 Int64 列值计算每行的 0 基稠密排名。</summary>
        /// <param name="values">列值数组。</param>
        /// <param name="rowCount">行数。</param>
        /// <param name="order">排序输出索引数组，长度 rowCount。</param>
        /// <param name="scratch">归并工作区，长度 rowCount。</param>
        /// <param name="ranks">输出排名数组，长度 rowCount。</param>
        /// <returns>不同值组数；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType RankInt64(const Int64* values,
                                                  SizeType rowCount,
                                                  SizeType* order,
                                                  SizeType* scratch,
                                                  UInt32* ranks) noexcept
        {
            if (rowCount == 0) { return 0; }
            if (values == nullptr || order == nullptr || scratch == nullptr ||
                ranks == nullptr)
            {
                return 0;
            }
            if (!SortByInt64(values, rowCount, order, scratch)) { return 0; }
            UInt32 group = 0;
            ranks[order[0]] = 0;
            for (SizeType i = 1; i < rowCount; ++i)
            {
                if (values[order[i]] != values[order[i - 1]]) { ++group; }
                ranks[order[i]] = group;
            }
            return static_cast<SizeType>(group + 1);
        }

    private:
        [[nodiscard]] static bool LessView(StringView left,
                                             StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length()
                                 ? left.Length() : right.Length();
            for (SizeType i = 0; i < limit; ++i)
            {
                const unsigned char a = static_cast<unsigned char>(left[i]);
                const unsigned char b = static_cast<unsigned char>(right[i]);
                if (a != b) { return a < b; }
            }
            return left.Length() < right.Length();
        }
    };
}  // namespace ASL::Data
