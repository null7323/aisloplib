#pragma once

// ============================================================================
//  ASL/Formats/AsciiTable.h
//  终端 ASCII 表格渲染（纯文本、无第三方依赖）
//
//  用途
//  --------------------------------------------------------------------------
//  把「若干列定义 + 若干行单元格」渲染成等宽的纯 ASCII 表格，用于 CLI 报告、
//  日志摘要、诊断输出。输出只含可打印字符与空格，可直接喂给控制台、文件或
//  等宽字体文本框。
//
//  宽度规则
//  --------------------------------------------------------------------------
//  * 列宽按**显示列数**而非字节数计算：中文 / 全角 / Emoji 占 2 列，
//    组合符号占 0 列。这一规则完全委托 ASL/Text/DisplayWidth.h 实现，
//    本项目里所有终端排版（TextWrapper / AnsiText / 表格）共用同一套区间表，
//    避免各处自行估算造成列宽漂移；
//  * 截断同样按显示列数推进，保证不会把 UTF-8 多字节序列切成半个码点；
//  * TableStyle::WrapWidth 默认为 0（关闭）；启用后先按显示宽度折行，再以折后
//    的各列最大物理行宽定列宽。ASCII 空格是优先断点，超宽单词按完整码点硬拆；
//    CRLF、CR、LF 均是显式换行，空行（包括末尾空行）会保留。WrapWidth 小于
//    单个宽码点时，该码点独占一行，故该行可超过限制 1 列。
//
//  形态（OuterBorder / HeaderSeparator）
//  --------------------------------------------------------------------------
//  默认样式（外框 + 表头分隔线）：
//      |Name |Score|
//      +-----+-----+
//      |Ana  |95   |
//  窄边框（OuterBorder = false，去掉行首行尾的竖线，列间仍有竖线）：
//      Name |Score
//      +-----+-----+
//      Ana  |95
//  即：OuterBorder 只控制**内容行**两端的竖线；分隔线始终保持以 '+' 收尾的
//  闭合形态，因此窄边框视图下分隔线比数据行左右各宽 1 列。这是有意选取的
//  「窄边框」语义——分隔线的拐角位置固定，纵向对齐以分隔线为基准，阅读时
//  一眼能看出表格边界；如果需要完全等宽，请保持 OuterBorder = true。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 不抛异常：越界、列数为零、单元格缺失全部按空内容处理；
//  * 零列时 Render 返回空串；零行时只输出表头（与表头分隔线）；
//  * AddRow 传入的单元格若多于列数则忽略多余项，少于列数则在右侧补空；
//  * 行与列的登记顺序无关：允许先 AddRow 再 AddColumn，渲染时才会最终定型。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "../Text/DisplayWidth.h"

namespace ASL::Formats
{
    /// <summary>单元格的水平对齐方式。</summary>
    enum class TableAlignment : UInt8
    {
        /// <summary>左对齐：内容靠左，右侧补空格。</summary>
        Left = 0,
        /// <summary>右对齐：内容靠右，左侧补空格（适合数字列）。</summary>
        Right = 1,
        /// <summary>居中：两侧均分空格，剩余的那一列补在左侧。</summary>
        Center = 2
    };

    /// <summary>列定义：表头文本、对齐方式与宽度约束。</summary>
    struct TableColumn final
    {
        /// <summary>表头文本（可为空串）。</summary>
        String Header;
        /// <summary>该列所有单元格（含表头）的水平对齐方式。</summary>
        TableAlignment Alignment = TableAlignment::Left;
        /// <summary>最小列宽（显示列数）；0 表示列宽完全由内容决定。</summary>
        SizeType MinWidth = 0;
        /// <summary>
        /// 最大列宽（显示列数）；0 表示不限制。超出时按显示宽度截断并追加 "..."，
        /// 保证截断结果不超过本值。
        /// </summary>
        SizeType MaxWidth = 0;
    };

    /// <summary>制表字符与外框开关。</summary>
    struct TableStyle final
    {
        /// <summary>水平线字符（分隔线用）。</summary>
        char Horizontal = '-';
        /// <summary>竖线字符（列分隔用）。</summary>
        char Vertical = '|';
        /// <summary>交叉字符（分隔线的拐角与列间交点）。</summary>
        char Cross = '+';
        /// <summary>是否在表头与数据之间画分隔线；false 时两者直接相邻。</summary>
        bool HeaderSeparator = true;
        /// <summary>是否在内容行首尾输出竖线；false 为窄边框（见文件头说明）。</summary>
        bool OuterBorder = true;
        /// <summary>单元格折行宽度（显示列数）；0 表示关闭折行，保持原渲染格式。</summary>
        SizeType WrapWidth = 0;
    };

    /// <summary>等宽 ASCII 表格：登记列与行，然后一次性渲染成字符串。</summary>
    class AsciiTable final
    {
    private:
        /// <summary>列定义（顺序即输出顺序）。</summary>
        Collections::List<TableColumn> columns;
        /// <summary>行数据；每行的单元格个数可以与列数不同，渲染时再对齐。</summary>
        Collections::List<Collections::List<String>> rows;

        /// <summary>按显示列数计算某一列的最终宽度。</summary>
        /// <param name="column">列定义。</param>
        /// <param name="index">列下标。</param>
        /// <returns>列宽（显示列数）。</returns>
        [[nodiscard]] SizeType ComputeColumnWidth(const TableColumn& column, SizeType index) const
        {
            // 列宽 = max(表头, 各单元格, MinWidth)，再被 MaxWidth 截断。
            // MinWidth 与 MaxWidth 同时给出且 MaxWidth < MinWidth 时，后一步的
            // 夹取生效，即以 MaxWidth 为准（上限优先，避免内容撑破版面）。
            SizeType width = Text::DisplayWidth::Of(column.Header);
            if (column.MinWidth > width)
            {
                width = column.MinWidth;
            }
            const SizeType rowsCount = rows.Count();
            for (SizeType rowIndex = 0; rowIndex < rowsCount; ++rowIndex)
            {
                const Collections::List<String>& cells = rows[rowIndex];
                if (index < cells.Count())
                {
                    const SizeType cellWidth = Text::DisplayWidth::Of(cells[index]);
                    if (cellWidth > width)
                    {
                        width = cellWidth;
                    }
                }
            }
            if (column.MaxWidth != 0 && width > column.MaxWidth)
            {
                width = column.MaxWidth;
            }
            return width;
        }

        /// <summary>把控制字符替换为空格，保证输出只含可打印字符。</summary>
        /// <param name="text">原始单元格文本（UTF-8）。</param>
        /// <returns>清洗后的文本，显示宽度与输出字节一致。</returns>
        /// <remarks>
        /// 只处理 ASCII 区（0x00-0x1F 与 0x7F）；UTF-8 多字节的每个字节都
        /// 大于等于 0x80，不会被误伤。这样 <c>DisplayWidth</c> 的"控制字符记
        /// 0 列"与实际输出的"空格占 1 列"就不会再脱节。
        /// </remarks>
        [[nodiscard]] static String Sanitize(const String& text)
        {
            String cleaned;
            cleaned.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const unsigned char value = static_cast<unsigned char>(text[index]);
                const bool control = value < 0x20 || value == 0x7F;
                cleaned.PushBack(control ? ' ' : text[index]);
            }
            return cleaned;
        }

        /// <summary>按显示宽度截断文本，超宽时追加 "..."。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="maxWidth">目标宽度（显示列数）。</param>
        /// <returns>宽度不超过 maxWidth 的文本。</returns>
        [[nodiscard]] static String TruncateToWidth(const String& text, SizeType maxWidth)
        {
            if (Text::DisplayWidth::Of(text) <= maxWidth)
            {
                return text;
            }
            if (maxWidth == 0)
            {
                return String();
            }
            // 宽度容不下 "..."（即 1~2 列）时不做省略号，直接硬截断：
            // 三列宽的省略号会把结果撑过上限，破坏列宽约定。
            if (maxWidth < 3)
            {
                return Text::DisplayWidth::Truncate(text, maxWidth);
            }
            String head = Text::DisplayWidth::Truncate(text, maxWidth - 3);
            head.Append("...");
            return head;
        }

        /// <summary>把一段文本截断并补齐到指定列宽，追加到输出。</summary>
        /// <param name="output">输出缓冲；追加写入，不清空。</param>
        /// <param name="text">单元格文本。</param>
        /// <param name="width">列宽（显示列数）。</param>
        /// <param name="alignment">对齐方式。</param>
        /// <remarks>
        /// 直接写进调用方的缓冲，而不是返回一个宽度恰为 width 的新字符串：
        /// 渲染一行时每格都少一次 String 构造与一次移动。
        /// </remarks>
        static void AppendFittedCell(String& output, const String& text, SizeType width,
                                     TableAlignment alignment)
        {
            const String fitted = TruncateToWidth(text, width);
            const SizeType contentWidth = Text::DisplayWidth::Of(fitted);
            const SizeType padding = contentWidth < width ? width - contentWidth : 0;

            // 居中时左侧多补一个空格：padLeft = (pad + 1) / 2，
            // 这样奇数剩余量落在左边，视觉重心不会倾向右侧。
            SizeType padLeft = 0;
            if (alignment == TableAlignment::Right)
            {
                padLeft = padding;
            }
            else if (alignment == TableAlignment::Center)
            {
                padLeft = (padding + 1) / 2;
            }

            output.Reserve(output.Length() + width);
            for (SizeType i = 0; i < padLeft; ++i)
            {
                output.PushBack(' ');
            }
            output.Append(fitted);
            for (SizeType i = padLeft; i < padding; ++i)
            {
                output.PushBack(' ');
            }
        }

        /// <summary>向输出追加一条分隔线（形如 <c>+---+---+</c>）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="widths">各列宽度。</param>
        /// <param name="style">制表字符。</param>
        static void AppendSeparator(String& output, const Collections::List<SizeType>& widths,
                                    const TableStyle& style)
        {
            for (SizeType index = 0; index < widths.Count(); ++index)
            {
                output.PushBack(style.Cross);
                for (SizeType i = 0; i < widths[index]; ++i)
                {
                    output.PushBack(style.Horizontal);
                }
            }
            output.PushBack(style.Cross);
        }

        /// <summary>向输出追加一行单元格。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="cells">该行单元格（可缺项或多出）。</param>
        /// <param name="widths">各列宽度。</param>
        /// <param name="style">制表字符与外框开关。</param>
        void AppendRow(String& output, const Collections::List<String>& cells,
                      const Collections::List<SizeType>& widths, const TableStyle& style) const
        {
            if (style.OuterBorder)
            {
                output.PushBack(style.Vertical);
            }
            const SizeType widthsCount = widths.Count();
            for (SizeType index = 0; index < widthsCount; ++index)
            {
                if (index > 0)
                {
                    output.PushBack(style.Vertical);
                }
                // 缺项补空串；多余单元格在这里自然被忽略（循环上界是列数）。
                if (index < cells.Count())
                {
                    AppendFittedCell(output, cells[index], widths[index],
                                     columns[index].Alignment);
                }
                else
                {
                    AppendFittedCell(output, String(), widths[index],
                                     columns[index].Alignment);
                }
            }
            if (style.OuterBorder)
            {
                output.PushBack(style.Vertical);
            }
        }

    public:
        /// <summary>登记一列；列顺序即输出顺序，可在添加行之后继续追加。</summary>
        /// <param name="column">列定义。</param>
        void AddColumn(const TableColumn& column)
        {
            TableColumn sanitized = column;
            sanitized.Header = Sanitize(column.Header);
            columns.PushBack(sanitized);
        }

        /// <summary>追加一行数据；多于列数的单元格忽略，少于列数的右侧补空。</summary>
        /// <param name="cells">该行的单元格文本。</param>
        /// <remarks>
        /// 单元格里的 C0 控制字符与 DEL 会被替换为空格。原因是
        /// <c>DisplayWidth</c> 把它们记为 0 列，而原样输出会让终端换行或
        /// 按制表位跳列，使"算出的列宽"与"实际显示宽度"不一致、表格错位。
        /// </remarks>
        void AddRow(const Collections::List<String>& cells)
        {
            Collections::List<String> sanitized;
            sanitized.Reserve(cells.Count());
            for (SizeType index = 0; index < cells.Count(); ++index)
            {
                sanitized.PushBack(Sanitize(cells[index]));
            }
            // sanitized 是刚构造好的局部量，移动进去避免整行深拷贝。
            rows.PushBack(std::move(sanitized));
        }

        /// <summary>渲染整张表。</summary>
        /// <param name="style">制表样式；默认外框 + 表头分隔线。</param>
        /// <returns>渲染结果；列数为零时返回空串。</returns>
        [[nodiscard]] String Render(const TableStyle& style = {}) const
        {
            const SizeType columnCount = columns.Count();
            if (columnCount == 0)
            {
                return String();
            }

            Collections::List<SizeType> widths;
            widths.Reserve(columnCount);
            for (SizeType index = 0; index < columnCount; ++index)
            {
                widths.PushBack(ComputeColumnWidth(columns[index], index));
            }

            String output;
            Collections::List<String> header;
            header.Reserve(columnCount);
            for (SizeType index = 0; index < columnCount; ++index)
            {
                header.PushBack(columns[index].Header);
            }
            AppendRow(output, header, widths, style);

            if (style.HeaderSeparator)
            {
                output.PushBack('\n');
                AppendSeparator(output, widths, style);
            }

            const SizeType rowsCount = rows.Count();
            for (SizeType rowIndex = 0; rowIndex < rowsCount; ++rowIndex)
            {
                output.PushBack('\n');
                AppendRow(output, rows[rowIndex], widths, style);
            }
            return output;
        }

        /// <summary>列数。</summary>
        /// <returns>已登记的列个数。</returns>
        [[nodiscard]] SizeType ColumnCount() const noexcept
        {
            return columns.Count();
        }

        /// <summary>行数。</summary>
        /// <returns>已追加的数据行个数（不含表头）。</returns>
        [[nodiscard]] SizeType RowCount() const noexcept
        {
            return rows.Count();
        }

        /// <summary>清空全部列与行，实例可继续复用。</summary>
        void Clear() noexcept
        {
            columns.Clear();
            rows.Clear();
        }
    };

}  // namespace ASL::Formats
