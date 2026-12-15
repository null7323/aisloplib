#pragma once

// ============================================================================
//  Extension/TextTable.h
//  纯文本表格渲染（ASCII 边框、列宽自适应、左/右/居中对齐）
//
//  特点
//  --------------------------------------------------------------------------
//  * 列宽按"显示宽度"计算：ASCII 记 1 列，非 ASCII 的 UTF-8 码点记 2 列，
//    因此中英文混排的表格也能大致对齐（不依赖 wcwidth / 终端能力）；
//  * 单元格里的换行按一个普通字符处理，建议调用方先拆成多行；
//  * 输出是纯 String，可直接写到控制台、日志或文件。
//
//  用法
//  --------------------------------------------------------------------------
//      ASL::Utility::TextTable table;
//      table.AddColumn("Name").AddColumn("Count", TextAlign::Right);
//      table.AddRow({"apple", "12"});
//      ASL::String text = table.Render();
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

namespace ASL::Utility
{
    /// <summary>单元格对齐方式。</summary>
    enum class TextAlign : UInt8
    {
        /// <summary>左对齐。</summary>
        Left = 0,
        /// <summary>右对齐。</summary>
        Right = 1,
        /// <summary>居中对齐。</summary>
        Center = 2
    };

    /// <summary>表格列定义。</summary>
    struct TextTableColumn
    {
        /// <summary>表头文字。</summary>
        String Header;
        /// <summary>对齐方式。</summary>
        TextAlign Alignment = TextAlign::Left;
    };

    namespace TextTableDetail
    {
        /// <summary>判断 UTF-8 续字节。</summary>
        /// <param name="value">输入字节。</param>
        /// <returns>是续字节时返回 true。</returns>
        [[nodiscard]] inline bool IsContinuation(char value) noexcept
        {
            return (static_cast<unsigned char>(value) & 0xC0U) == 0x80U;
        }

        /// <summary>估算 UTF-8 文本的显示宽度（非 ASCII 码点按 2 列）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>显示宽度。</returns>
        [[nodiscard]] inline SizeType DisplayWidth(const String& text) noexcept
        {
            const char* data = text.CStr();
            const SizeType length = text.Length();
            SizeType width = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (IsContinuation(data[i])) { continue; }
                const unsigned char lead = static_cast<unsigned char>(data[i]);
                width += (lead < 0x80U) ? 1 : 2;
            }
            return width;
        }

        /// <summary>按对齐方式把文本填充到指定显示宽度。</summary>
        /// <param name="target">输出缓冲。</param>
        /// <param name="text">单元格文本。</param>
        /// <param name="width">目标显示宽度。</param>
        /// <param name="alignment">对齐方式。</param>
        inline void AppendPadded(String& target, const String& text, SizeType width,
                                 TextAlign alignment)
        {
            const SizeType actual = DisplayWidth(text);
            const SizeType padding = width > actual ? width - actual : 0;
            SizeType before = 0;
            if (alignment == TextAlign::Right) { before = padding; }
            else if (alignment == TextAlign::Center) { before = padding / 2; }
            for (SizeType i = 0; i < before; ++i) { target.PushBack(' '); }
            const char* data = text.CStr();
            for (SizeType i = 0; i < text.Length(); ++i) { target.PushBack(data[i]); }
            for (SizeType i = before; i < padding; ++i) { target.PushBack(' '); }
        }
    }  // namespace TextTableDetail

    /// <summary>文本表格构建器。</summary>
    class TextTable final
    {
    private:
        /// <summary>保存 <c>columns_</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<TextTableColumn> columns_;
        /// <summary>保存 <c>rows_</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Collections::List<String>> rows_;

        /// <summary>输出一条横向分隔线。</summary>
        /// <param name="target">输出缓冲。</param>
        /// <param name="widths">各列显示宽度。</param>
        static void AppendBorder(String& target, const Collections::List<SizeType>& widths)
        {
            target.PushBack('+');
            for (SizeType i = 0; i < widths.Count(); ++i)
            {
                for (SizeType k = 0; k < widths[i] + 2; ++k) { target.PushBack('-'); }
                target.PushBack('+');
            }
            target.PushBack('\n');
        }

        /// <summary>输出一行内容。</summary>
        /// <param name="target">输出缓冲。</param>
        /// <param name="cells">该行各单元格。</param>
        /// <param name="widths">各列显示宽度。</param>
        void AppendRow(String& target, const Collections::List<String>& cells,
                       const Collections::List<SizeType>& widths) const
        {
            target.PushBack('|');
            for (SizeType i = 0; i < columns_.Count(); ++i)
            {
                target.PushBack(' ');
                const String& cell = i < cells.Count() ? cells[i] : String();
                TextTableDetail::AppendPadded(target, cell, widths[i], columns_[i].Alignment);
                target.PushBack(' ');
                target.PushBack('|');
            }
            target.PushBack('\n');
        }

    public:
        /// <summary>构造空表格。</summary>
        TextTable() = default;

        /// <summary>追加一列。</summary>
        /// <param name="header">表头文字。</param>
        /// <param name="alignment">列对齐方式。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        TextTable& AddColumn(const String& header, TextAlign alignment = TextAlign::Left)
        {
            TextTableColumn column;
            column.Header = header;
            column.Alignment = alignment;
            columns_.Add(column);
            return *this;
        }

        /// <summary>追加一行；单元格不足时补空，多余时忽略。</summary>
        /// <param name="cells">单元格列表。</param>
        void AddRow(const Collections::List<String>& cells)
        {
            rows_.Add(cells);
        }

        /// <summary>渲染整个表格（含表头与分隔线）。</summary>
        /// <returns>多行文本。</returns>
        [[nodiscard]] String Render() const
        {
            if (columns_.IsEmpty()) { return String(); }
            Collections::List<SizeType> widths;
            for (SizeType i = 0; i < columns_.Count(); ++i)
            {
                widths.Add(TextTableDetail::DisplayWidth(columns_[i].Header));
            }
            for (SizeType r = 0; r < rows_.Count(); ++r)
            {
                for (SizeType i = 0; i < columns_.Count(); ++i)
                {
                    const String& cell = i < rows_[r].Count() ? rows_[r][i] : String();
                    const SizeType width = TextTableDetail::DisplayWidth(cell);
                    if (width > widths[i]) { widths[i] = width; }
                }
            }
            for (SizeType i = 0; i < widths.Count(); ++i)
            {
                if (widths[i] == 0) { widths[i] = 1; }
            }

            String output;
            AppendBorder(output, widths);
            Collections::List<String> headers;
            for (SizeType i = 0; i < columns_.Count(); ++i)
            {
                headers.Add(columns_[i].Header);
            }
            AppendRow(output, headers, widths);
            AppendBorder(output, widths);
            for (SizeType r = 0; r < rows_.Count(); ++r)
            {
                AppendRow(output, rows_[r], widths);
            }
            AppendBorder(output, widths);
            return output;
        }

        /// <summary>列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] SizeType ColumnCount() const noexcept { return columns_.Count(); }

        /// <summary>数据行数（不含表头）。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] SizeType RowCount() const noexcept { return rows_.Count(); }

        /// <summary>清空所有行与列。</summary>
        void Clear() noexcept
        {
            columns_.Clear();
            rows_.Clear();
        }
    };
}  // namespace ASL::Utility
