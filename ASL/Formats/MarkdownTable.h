// ASL/Formats/MarkdownTable.h
// Markdown 表格
#ifndef ASL_FORMATS_MARKDOWNTABLE_H
#define ASL_FORMATS_MARKDOWNTABLE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Markdown 表格。</summary>
    struct MarkdownTable
    {
        /// <summary>表头单元格。</summary>
        Collections::List<String> Header;
        /// <summary>数据行（每行单元格列表）。</summary>
        Collections::List<Collections::List<String>> Rows;
        /// <summary>列对齐（'l' / 'c' / 'r'）。</summary>
        String Alignments;

        /// <summary>列数。</summary>
        [[nodiscard]] SizeType ColumnCount() const
        {
            return Header.Count();
        }
    };

    /// <summary>Markdown 表格解析器。</summary>
    class MarkdownTableParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MarkdownTableParser() = delete;
        /// <summary>解析第一张表格。</summary>
        /// <param name="text">Markdown 文本。</param>
        /// <param name="table">输出表格。</param>
        /// <returns>找到表格返回 true。</returns>
        static bool Parse(StringView text, MarkdownTable& table)
        {
            table = MarkdownTable();
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(begin, index - begin);
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                const StringView header = line.Trim();
                if (!IsRow(header)) { continue; }
                // 下一行必须是分隔行
                const SizeType separatorBegin = index;
                SizeType separatorEnd = index;
                while (separatorEnd < text.Length() && text.Data()[separatorEnd] != '\n'
                       && text.Data()[separatorEnd] != '\r')
                {
                    ++separatorEnd;
                }
                const StringView separator = text.SubString(separatorBegin,
                                                            separatorEnd - separatorBegin).Trim();
                if (!IsSeparator(separator)) { continue; }
                SplitRow(header, table.Header);
                table.Alignments.Clear();
                Collections::List<String> separatorCells;
                SplitRow(separator, separatorCells);
                for (SizeType cell = 0; cell < separatorCells.Count(); ++cell)
                {
                    const String& value = separatorCells[cell];
                    char alignment = 'l';
                    if (value.Length() > 1 && value[0] == ':'
                        && value[value.Length() - 1] == ':')
                    {
                        alignment = 'c';
                    }
                    else if (value.Length() > 0 && value[value.Length() - 1] == ':')
                    {
                        alignment = 'r';
                    }
                    table.Alignments.PushBack(alignment);
                }
                SizeType rowIndex = separatorEnd;
                while (rowIndex < text.Length()
                       && (text.Data()[rowIndex] == '\n' || text.Data()[rowIndex] == '\r'))
                {
                    ++rowIndex;
                }
                while (rowIndex < text.Length())
                {
                    const SizeType rowBegin = rowIndex;
                    while (rowIndex < text.Length() && text.Data()[rowIndex] != '\n'
                           && text.Data()[rowIndex] != '\r')
                    {
                        ++rowIndex;
                    }
                    const StringView row = text.SubString(rowBegin, rowIndex - rowBegin).Trim();
                    while (rowIndex < text.Length()
                           && (text.Data()[rowIndex] == '\n' || text.Data()[rowIndex] == '\r'))
                    {
                        ++rowIndex;
                    }
                    if (!IsRow(row)) { break; }
                    Collections::List<String> cells;
                    SplitRow(row, cells);
                    table.Rows.PushBack(std::move(cells));
                }
                return true;
            }
            return false;
        }
    private:
        /// <summary>是否为表格数据行。</summary>
        /// <param name="line">行文本。</param>
        /// <returns>是表格行返回 true。</returns>
        [[nodiscard]] static bool IsRow(StringView line) noexcept
        {
            return line.Length() > 1 && line.Data()[0] == '|'
                && line.Data()[line.Length() - 1] == '|';
        }
        /// <summary>是否为分隔行（|---|:--:|）。</summary>
        /// <param name="line">行文本。</param>
        /// <returns>是分隔行返回 true。</returns>
        [[nodiscard]] static bool IsSeparator(StringView line) noexcept
        {
            if (!IsRow(line)) { return false; }
            bool hasDash = false;
            const SizeType lineLength = line.Length();
            for (SizeType index = 0; index < lineLength; ++index)
            {
                const char ch = line.Data()[index];
                if (ch == '-') { hasDash = true; continue; }
                if (ch == '|' || ch == ':' || ch == ' ') { continue; }
                return false;
            }
            return hasDash;
        }
        /// <summary>拆分单元格。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="cells">输出单元格。</param>
        static void SplitRow(StringView line, Collections::List<String>& cells)
        {
            SizeType index = 1;
            const SizeType end = line.Length() > 1 ? line.Length() - 1 : line.Length();
            while (index <= end)
            {
                SizeType cellEnd = index;
                bool escaped = false;
                while (cellEnd < end)
                {
                    const char ch = line.Data()[cellEnd];
                    if (escaped)
                    {
                        escaped = false;
                        ++cellEnd;
                        continue;
                    }
                    if (ch == '\\') { escaped = true; ++cellEnd; continue; }
                    if (ch == '|') { break; }
                    ++cellEnd;
                }
                cells.PushBack(line.SubString(index, cellEnd - index).Trim().ToString());
                index = cellEnd + 1;
            }
        }
    };
}
#endif  // ASL_FORMATS_MARKDOWNTABLE_H
