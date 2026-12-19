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
#ifndef ASL_DATA_CSVSCANFAST_H
#define ASL_DATA_CSVSCANFAST_H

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
            for (SizeType i = 0; i < inner.Length(); ++i)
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

#endif  // ASL_DATA_CSVSCANFAST_H
