#pragma once
#ifndef ASL_GUI_TABLES_H
#define ASL_GUI_TABLES_H

// ============================================================================
//  ASL/Gui/GuiTables.h
//  表格类控件：数据表格与属性表
//
//  背景
//  --------------------------------------------------------------------------
//    * DataGrid     —— 表头 + 行列表格，支持列宽、斑马纹、行选中、
//                      点击命中与 MoveSelection 键盘式移动；
//    * PropertyGrid —— 两列名称/值属性表，名称列固定宽度，斑马纹与分隔线。
//  两者都直接绘制文本与矩形，不持有子控件，只读展示数据。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * DataGrid 列宽为 0 或数量不足时按等分处理；行数据不足的单元格留空；
//  * 选中行下标钳制到 -1..行数-1，-1 表示无选中；
//  * 点击表头不改变选中；MoveSelection 在无行时无操作；
//  * 文本超出单元格时由元素矩形整体裁剪，组件不做省略号处理。
// ============================================================================

#include "Gui.h"

#include <algorithm>
#include <vector>

namespace ASL::Gui
{
    /// <summary>数据表格。</summary>
    class DataGrid final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "DataGrid"; }

        /// <summary>列标题。</summary>
        std::vector<String> Columns;
        /// <summary>行数据（每行按列顺序）。</summary>
        std::vector<std::vector<String>> Rows;
        /// <summary>列宽（0 或数量不足时等分）。</summary>
        std::vector<Int32> ColumnWidths;
        /// <summary>表头高度。</summary>
        Int32 HeaderHeight = 24;
        /// <summary>行高。</summary>
        Int32 RowHeight = 24;
        /// <summary>选中行（-1 = 无）。</summary>
        Int32 SelectedRow = -1;
        /// <summary>表头背景。</summary>
        Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFF2D2D30u);
        /// <summary>奇数行背景。</summary>
        Drawing::Color RowBackground = Drawing::Color::FromArgb(0xFF252526u);
        /// <summary>偶数行背景。</summary>
        Drawing::Color AlternateRowBackground = Drawing::Color::FromArgb(0xFF2A2A2Au);
        /// <summary>选中行背景。</summary>
        Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF3A5F8Au);
        /// <summary>网格线颜色。</summary>
        Drawing::Color GridLineColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>单元格文本色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>表头文本色。</summary>
        Drawing::Color HeaderForeground = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>文本缩放。</summary>
        Int32 FontScale = 1;
        /// <summary>排序列（-1 = 不排序）。</summary>
        Int32 SortColumn = -1;
        /// <summary>升序（true）或降序（false）。</summary>
        bool SortAscending = true;
        /// <summary>过滤文本（任一单元格包含即保留；ASCII 大小写无关）。</summary>
        String FilterText;

        /// <summary>别名 <c>SelectToken</c>：等价于声明中的目标类型。</summary>
        using SelectToken = DelegateList<void(DataGrid&, Int32)>::Token;

        /// <summary>订阅行选中变化。</summary>
        /// <param name="handler">回调（控件引用 + 新行号）。</param>
        /// <returns>移除令牌。</returns>
        SelectToken AddSelectHandler(
            const Delegate<void(DataGrid&, Int32)>& handler)
        {
            return selectHandlers.Add(handler);
        }

        /// <summary>取消行选中订阅。</summary>
        /// <param name="token">AddSelectHandler 返回的令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveSelectHandler(SelectToken token)
        {
            return selectHandlers.Remove(token);
        }

        /// <summary>设置选中行并通知（自动钳制）。</summary>
        /// <param name="row">行号；-1 表示清除选中。</param>
        void SetSelectedRow(Int32 row)
        {
            Int32 clamped = row;
            if (clamped < -1) { clamped = -1; }
            if (clamped >= static_cast<Int32>(Rows.size()))
            {
                clamped = static_cast<Int32>(Rows.size()) - 1;
            }
            if (clamped == SelectedRow)
            {
                return;
            }
            SelectedRow = clamped;
            (void)selectHandlers.Invoke(*this, SelectedRow);
        }

        /// <summary>按增量移动选中行（无行时无操作）。</summary>
        /// <param name="delta">增量，可正可负。</param>
        void MoveSelection(Int32 delta)
        {
            const std::vector<Int32> view = VisibleRows();
            if (view.empty()) { return; }
            Int32 current = -1;
            for (SizeType i = 0; i < view.size(); ++i)
            {
                if (view[i] == SelectedRow) { current = static_cast<Int32>(i); break; }
            }
            Int32 next = current < 0 ? (delta > 0 ? 0 : static_cast<Int32>(view.size()) - 1)
                                     : current + delta;
            if (next < 0) { next = 0; }
            if (next >= static_cast<Int32>(view.size()))
            {
                next = static_cast<Int32>(view.size()) - 1;
            }
            SetSelectedRow(view[static_cast<SizeType>(next)]);
        }

        /// <summary>清空行并复位选中。</summary>
        void ClearRows()
        {
            Rows.clear();
            SelectedRow = -1;
            InvalidateMeasure();
        }

        // ---- 排序与过滤（视图不改变调用方持有的 Rows） -----------------------

        /// <summary>ASCII 大小写无关的子串查找。</summary>
        [[nodiscard]] static bool ContainsNoCase(const String& text, const String& needle)
        {
            if (needle.IsEmpty()) { return true; }
            if (text.Length() < needle.Length()) { return false; }
            for (SizeType start = 0; start + needle.Length() <= text.Length(); ++start)
            {
                bool matched = true;
                const SizeType needleLength = needle.Length();
                for (SizeType i = 0; i < needleLength; ++i)
                {
                    char left = text[start + i];
                    char right = needle[i];
                    if (left >= 'A' && left <= 'Z') { left = static_cast<char>(left - 'A' + 'a'); }
                    if (right >= 'A' && right <= 'Z') { right = static_cast<char>(right - 'A' + 'a'); }
                    if (left != right) { matched = false; break; }
                }
                if (matched) { return true; }
            }
            return false;
        }

        /// <summary>当前可见行（Rows 的原始下标，已应用过滤与排序）。</summary>
        /// <returns>原始下标序列。</returns>
        [[nodiscard]] std::vector<Int32> VisibleRows() const
        {
            std::vector<Int32> result;
            result.reserve(Rows.size());
            const SizeType RowsSize = Rows.size();
            for (SizeType row = 0; row < RowsSize; ++row)
            {
                bool keep = FilterText.IsEmpty();
                if (!keep)
                {
                    for (const String& cell : Rows[row])
                    {
                        if (ContainsNoCase(cell, FilterText)) { keep = true; break; }
                    }
                }
                if (keep) { result.push_back(static_cast<Int32>(row)); }
            }
            if (SortColumn >= 0)
            {
                const SizeType column = static_cast<SizeType>(SortColumn);
                const bool ascending = SortAscending;
                std::stable_sort(result.begin(), result.end(),
                    [this, column, ascending](Int32 left, Int32 right)
                    {
                        const std::vector<String>& a = Rows[static_cast<SizeType>(left)];
                        const std::vector<String>& b = Rows[static_cast<SizeType>(right)];
                        const String empty;
                        const String& leftText = column < a.size() ? a[column] : empty;
                        const String& rightText = column < b.size() ? b[column] : empty;
                        if (leftText.Length() == 0 && rightText.Length() == 0) { return false; }
                        if (leftText.Length() == 0) { return !ascending; }
                        if (rightText.Length() == 0) { return ascending; }
                        for (SizeType i = 0; i < leftText.Length() && i < rightText.Length(); ++i)
                        {
                            char l = leftText[i];
                            char r = rightText[i];
                            if (l >= 'A' && l <= 'Z') { l = static_cast<char>(l - 'A' + 'a'); }
                            if (r >= 'A' && r <= 'Z') { r = static_cast<char>(r - 'A' + 'a'); }
                            if (l != r) { return ascending ? l < r : l > r; }
                        }
                        return ascending ? leftText.Length() < rightText.Length()
                                         : leftText.Length() > rightText.Length();
                    });
            }
            return result;
        }

        /// <summary>可见行数。</summary>
        [[nodiscard]] Int32 VisibleRowCount() const noexcept
        {
            return static_cast<Int32>(VisibleRows().size());
        }

        /// <summary>可见行下标对应的原始行号；越界返回 -1。</summary>
        /// <param name="visible">可见行下标。</param>
        /// <returns>原始行号。</returns>
        [[nodiscard]] Int32 SourceRow(Int32 visible) const
        {
            const std::vector<Int32> view = VisibleRows();
            if (visible < 0 || visible >= static_cast<Int32>(view.size())) { return -1; }
            return view[static_cast<SizeType>(visible)];
        }

        /// <summary>按列排序；同一列再次调用切换升降序。</summary>
        /// <param name="column">列号。</param>
        /// <returns></returns>
        bool SortBy(Int32 column)
        {
            if (column < 0 || column >= static_cast<Int32>(Columns.size())) { return false; }
            if (SortColumn == column) { SortAscending = !SortAscending; }
            else { SortColumn = column; SortAscending = true; }
            InvalidateMeasure();
            return true;
        }

        /// <summary>清除排序与过滤。</summary>
        void ResetView()
        {
            SortColumn = -1;
            SortAscending = true;
            FilterText = String();
            InvalidateMeasure();
        }

        /// <summary>设置过滤文本。</summary>
        /// <param name="text">过滤文本；空串表示不过滤。</param>
        /// <returns>过滤结果发生变化返回 true。</returns>
        bool SetFilter(const String& text)
        {
            const std::vector<Int32> before = VisibleRows();
            FilterText = text;
            InvalidateMeasure();
            return before != VisibleRows();
        }

        /// <summary>列标题的排序指示（升序 '^'，降序 'v'）。</summary>
        /// <param name="column">列号。</param>
        /// <returns>指示字符；未排序该列时为空串。</returns>
        [[nodiscard]] String SortIndicator(Int32 column) const
        {
            if (column != SortColumn) { return String(); }
            return String(SortAscending ? "^" : "v");
        }

        /// <summary>主题前景色（单元格与表头）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
            HeaderForeground = color;
        }

        /// <summary>主题强调色（选中行）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            SelectedBackground = color;
        }

        /// <summary>主题表面色（表头/网格线/斑马纹）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            HeaderBackground = surface;
            RowBackground = surface;
            GridLineColor = border;
            AlternateRowBackground = hover;
        }

        /// <summary>测量：宽度取列宽之和或默认 320；高度为表头加全部行。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            Int32 width = 0;
            const std::vector<Int32> widths = ResolveWidths(320);
            for (Int32 value : widths) { width += value; }
            if (width <= 0) { width = 320; }
            return UiSize(width,
                          HeaderHeight + RowHeight * VisibleRowCount());
        }

        /// <summary>渲染表头、行、斑马纹、选中与网格线。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Columns.empty() || finalRect.Width <= 0 ||
                finalRect.Height <= 0)
            {
                return;
            }
            const std::vector<Int32> widths =
                ResolveWidths(finalRect.Width);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            context.FillRectangle(
                UiRect(finalRect.X, finalRect.Y, finalRect.Width,
                       HeaderHeight),
                HeaderBackground);
            Int32 cursorX = finalRect.X;
            for (SizeType index = 0; index < Columns.size(); ++index)
            {
                const Int32 width = widths[index];
                if (width <= 0)
                {
                    continue;
                }
                context.DrawText(
                    Columns[index].View(), cursorX + 6,
                    finalRect.Y + (HeaderHeight - textHeight) / 2,
                    SortColumn == static_cast<Int32>(index) ? Foreground
                                                           : HeaderForeground,
                    FontScale);
                const String indicator = SortIndicator(static_cast<Int32>(index));
                if (!indicator.IsEmpty())
                {
                    context.DrawText(indicator.View(),
                                     cursorX + width - GuiFontMetrics::MeasureWidth(
                                                           indicator.View(), FontScale) - 6,
                                     finalRect.Y + (HeaderHeight - textHeight) / 2,
                                     Foreground, FontScale);
                }
                cursorX += width;
            }
            const std::vector<Int32> view = VisibleRows();
            const Int32 rowCount = static_cast<Int32>(view.size());
            for (Int32 row = 0; row < rowCount; ++row)
            {
                const Int32 sourceRow = view[static_cast<SizeType>(row)];
                const Int32 y = finalRect.Y + HeaderHeight + row * RowHeight;
                Drawing::Color background = (row % 2 == 0)
                                                ? RowBackground
                                                : AlternateRowBackground;
                if (sourceRow == SelectedRow) { background = SelectedBackground; }
                context.FillRectangle(
                    UiRect(finalRect.X, y, finalRect.Width, RowHeight),
                    background);
                cursorX = finalRect.X;
                const std::vector<String>& values =
                    Rows[static_cast<SizeType>(sourceRow)];
                for (SizeType column = 0; column < widths.size(); ++column)
                {
                    const Int32 width = widths[column];
                    if (width <= 0)
                    {
                        continue;
                    }
                    if (column < values.size())
                    {
                        context.DrawText(
                            values[column].View(), cursorX + 6,
                            y + (RowHeight - textHeight) / 2, Foreground,
                            FontScale);
                    }
                    cursorX += width;
                }
            }
            if (!GridLineColor.IsTransparent())
            {
                const Int32 bottom = finalRect.Y + HeaderHeight
                                     + rowCount * RowHeight;
                for (Int32 line = 0; line <= rowCount; ++line)
                {
                    const Int32 y = finalRect.Y + HeaderHeight + line * RowHeight;
                    if (y > bottom) { break; }
                    context.DrawLine(finalRect.X, y,
                                     finalRect.X + finalRect.Width - 1, y,
                                     GridLineColor);
                }
                cursorX = finalRect.X;
                for (SizeType index = 0; index + 1 < widths.size(); ++index)
                {
                    cursorX += widths[index];
                    context.DrawLine(cursorX, finalRect.Y, cursorX,
                                     finalRect.Y + HeaderHeight
                                         + rowCount * RowHeight - 1,
                                     GridLineColor);
                }
            }
        }

        /// <summary>按下：记录待选行。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            const Int32 column = ColumnAt(args.Position);
            if (column >= 0)   // 点表头：排序，不改变选中
            {
                return SortBy(column);
            }
            pressedRow = RowAt(args.Position);
            return pressedRow >= 0;
        }

        /// <summary>释放：同一行内完成选中。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const Int32 pending = pressedRow;
            pressedRow = -1;
            if (pending < 0 || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMouseReleased(args);
            }
            if (RowAt(args.Position) == pending)
            {
                SetSelectedRow(SourceRow(pending));
                return true;
            }
            return false;
        }

    private:
        /// <summary>按压行。</summary>
        Int32 pressedRow = -1;
        /// <summary>选中回调。</summary>
        DelegateList<void(DataGrid&, Int32)> selectHandlers;

        /// <summary>解析列宽；数量不足或非法时等分。</summary>
        [[nodiscard]] std::vector<Int32> ResolveWidths(Int32 total) const
        {
            std::vector<Int32> widths(Columns.size(), 0);
            if (Columns.empty())
            {
                return widths;
            }
            bool explicitWidths = ColumnWidths.size() == Columns.size();
            if (explicitWidths)
            {
                Int32 sum = 0;
                for (Int32 value : ColumnWidths)
                {
                    if (value <= 0) { explicitWidths = false; break; }
                    sum += value;
                }
                if (explicitWidths && sum <= 0) { explicitWidths = false; }
            }
            if (explicitWidths)
            {
                widths = ColumnWidths;
                return widths;
            }
            const Int32 count = static_cast<Int32>(Columns.size());
            const Int32 each = total / count;
            for (Int32 index = 0; index < count; ++index)
            {
                widths[static_cast<SizeType>(index)] = each;
            }
            if (count > 0)
            {
                widths[static_cast<SizeType>(count - 1)] +=
                    total - each * count;
            }
            return widths;
        }

        /// <summary>把坐标换算成可见行下标；表头或越界返回 -1。</summary>
        [[nodiscard]] Int32 RowAt(const UiPoint& point) const
        {
            const Int32 count = VisibleRowCount();
            if (count <= 0 || !finalRect.Contains(point))
            {
                return -1;
            }
            const Int32 localY = point.Y - finalRect.Y - HeaderHeight;
            if (localY < 0 || RowHeight <= 0)
            {
                return -1;
            }
            const Int32 row = localY / RowHeight;
            return row < count ? row : -1;
        }

        /// <summary>把坐标换算成列号；数据区返回 -1。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>列号。</returns>
        [[nodiscard]] Int32 ColumnAt(const UiPoint& point) const
        {
            if (Columns.empty() || !finalRect.Contains(point) ||
                point.Y >= finalRect.Y + HeaderHeight)
            {
                return -1;
            }
            const std::vector<Int32> widths = ResolveWidths(finalRect.Width);
            Int32 cursor = finalRect.X;
            for (SizeType index = 0; index < widths.size(); ++index)
            {
                if (point.X < cursor + widths[index])
                {
                    return static_cast<Int32>(index);
                }
                cursor += widths[index];
            }
            return -1;
        }
    };

    /// <summary>属性表条目。</summary>
    struct PropertyEntry final
    {
        /// <summary>属性名。</summary>
        String Name;
        /// <summary>属性值。</summary>
        String Value;
    };

    /// <summary>两列属性表。</summary>
    class PropertyGrid final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "PropertyGrid"; }

        /// <summary>条目。</summary>
        std::vector<PropertyEntry> Entries;
        /// <summary>名称列宽度。</summary>
        Int32 NameWidth = 120;
        /// <summary>行高。</summary>
        Int32 RowHeight = 24;
        /// <summary>奇数行背景。</summary>
        Drawing::Color RowBackground = Drawing::Color::FromArgb(0xFF252526u);
        /// <summary>偶数行背景。</summary>
        Drawing::Color AlternateRowBackground = Drawing::Color::FromArgb(0xFF2A2A2Au);
        /// <summary>分隔线颜色。</summary>
        Drawing::Color BorderColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>属性名颜色。</summary>
        Drawing::Color NameColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>属性值颜色。</summary>
        Drawing::Color ValueColor = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>文本缩放。</summary>
        Int32 FontScale = 1;

        /// <summary>追加条目。</summary>
        /// <param name="name">名称。</param>
        /// <param name="value">值。</param>
        void Add(const String& name, const String& value)
        {
            PropertyEntry entry;
            entry.Name = name;
            entry.Value = value;
            Entries.push_back(std::move(entry));
            InvalidateMeasure();
        }

        /// <summary>清空条目。</summary>
        void Clear()
        {
            Entries.clear();
            InvalidateMeasure();
        }

        /// <summary>主题前景色（名称与值）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            ValueColor = color;
        }

        /// <summary>主题表面色（斑马纹/分隔线）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            RowBackground = surface;
            BorderColor = border;
            AlternateRowBackground = hover;
        }

        /// <summary>测量：名称列 + 最宽值 + 留白。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            Int32 widest = 0;
            for (const PropertyEntry& entry : Entries)
            {
                const Int32 width =
                    GuiFontMetrics::MeasureWidth(entry.Value.View(), FontScale);
                if (width > widest) { widest = width; }
            }
            return UiSize(NameWidth + widest + 16,
                          RowHeight * static_cast<Int32>(Entries.size()));
        }

        /// <summary>渲染斑马纹行、名称列、值列与分隔线。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Entries.empty() || finalRect.Width <= 0)
            {
                return;
            }
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            const Int32 count = static_cast<Int32>(Entries.size());
            for (Int32 row = 0; row < count; ++row)
            {
                const Int32 y = finalRect.Y + row * RowHeight;
                const Drawing::Color background =
                    (row % 2 == 0) ? RowBackground : AlternateRowBackground;
                context.FillRectangle(
                    UiRect(finalRect.X, y, finalRect.Width, RowHeight),
                    background);
                const PropertyEntry& entry =
                    Entries[static_cast<SizeType>(row)];
                context.DrawText(entry.Name.View(), finalRect.X + 8,
                                 y + (RowHeight - textHeight) / 2, NameColor,
                                 FontScale);
                context.DrawText(entry.Value.View(),
                                 finalRect.X + NameWidth + 8,
                                 y + (RowHeight - textHeight) / 2, ValueColor,
                                 FontScale);
                context.DrawLine(finalRect.X, y, finalRect.X + finalRect.Width - 1,
                                 y, BorderColor);
            }
            context.DrawLine(finalRect.X, finalRect.Y + count * RowHeight,
                             finalRect.X + finalRect.Width - 1,
                             finalRect.Y + count * RowHeight, BorderColor);
            const Int32 separatorX = finalRect.X + NameWidth;
            context.DrawLine(separatorX, finalRect.Y, separatorX,
                             finalRect.Y + count * RowHeight - 1, BorderColor);
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_TABLES_H
