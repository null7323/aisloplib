// ============================================================================
//  ASL/Gui/GuiKanbanBoard.h
//  KanbanBoard —— 看板：多列 + 卡片 + 选择/移动/拖放（API 级）。
//
//    * 列与卡片都是纯数据结构，控件负责测量、排列、绘制与命中；
//    * 支持按 Id 查找卡片、跨列/同列移动（同列下移自动补偿索引）；
//    * 方向键在列与卡片之间移动选中，Enter 触发 CardActivated；
//    * 鼠标点击选中卡片；卡片含标题、描述、标签条与强调色。
// ============================================================================
#ifndef ASL_GUI_KANBANBOARD_H
#define ASL_GUI_KANBANBOARD_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>看板上的一张卡片。</summary>
    struct KanbanCard
    {
        /// <summary>稳定标识（用于查找与跨列移动）。</summary>
        String Id;
        /// <summary>标题。</summary>
        String Title;
        /// <summary>描述（可为空）。</summary>
        String Description;
        /// <summary>标签文本（可为空）。</summary>
        String Tag;
        /// <summary>左侧强调色条。</summary>
        Drawing::Color Accent = Drawing::Color::FromArgb(0xFF3B82F6u);
    };

    /// <summary>看板中的一列。</summary>
    struct KanbanColumn
    {
        /// <summary>列标题。</summary>
        String Title;
        /// <summary>该列的卡片（顺序即显示顺序）。</summary>
        Collections::List<KanbanCard> Cards;
        /// <summary>列标题栏底色。</summary>
        Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFFF1F3F5u);
    };

    /// <summary>看板控件。</summary>
    class KanbanBoard final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "KanbanBoard"; }

        /// <summary>全部列。</summary>
        Collections::List<KanbanColumn> Columns;
        /// <summary>选中列（-1 = 无）。</summary>
        Int32 SelectedColumn = 0;
        /// <summary>选中卡片在该列中的位置（-1 = 无）。</summary>
        Int32 SelectedCard = 0;
        /// <summary>列宽。</summary>
        Int32 ColumnWidth = 240;
        /// <summary>卡片高度。</summary>
        Int32 CardHeight = 64;
        /// <summary>卡片垂直间距。</summary>
        Int32 CardSpacing = 8;
        /// <summary>列水平间距。</summary>
        Int32 ColumnSpacing = 12;
        /// <summary>列标题栏高度。</summary>
        Int32 HeaderHeight = 32;
        /// <summary>看板内边距。</summary>
        Int32 Padding = 10;
        /// <summary>卡片与列边的水平内边距。</summary>
        Int32 CardPadding = 8;
        /// <summary>是否在标题栏右侧显示卡片数量。</summary>
        bool ShowCardCount = true;
        /// <summary>看板底色。</summary>
        Drawing::Color BoardBackground = Drawing::Color::FromArgb(0xFFFAFAFAu);
        /// <summary>列底色。</summary>
        Drawing::Color ColumnBackground = Drawing::Color::FromArgb(0xFFECEEF0u);
        /// <summary>卡片底色。</summary>
        Drawing::Color CardBackground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        /// <summary>卡片边框颜色。</summary>
        Drawing::Color CardBorder = Drawing::Color::FromArgb(0xFFD8DCE0u);
        /// <summary>选中卡片边框颜色。</summary>
        Drawing::Color SelectionColor = Drawing::Color::FromArgb(0xFF1A73E8u);
        /// <summary>标题文字颜色。</summary>
        Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFF202124u);
        /// <summary>描述文字颜色。</summary>
        Drawing::Color DescriptionColor = Drawing::Color::FromArgb(0xFF5F6368u);
        /// <summary>标签底色。</summary>
        Drawing::Color TagBackground = Drawing::Color::FromArgb(0xFFE8F0FEu);
        /// <summary>标签文字颜色。</summary>
        Drawing::Color TagForeground = Drawing::Color::FromArgb(0xFF1A73E8u);
        /// <summary>选中变化通知。</summary>
        DelegateList<void(KanbanBoard&, Int32, Int32)> SelectionChanged;
        /// <summary>卡片移动通知（源列、源行、目标列、目标行）。</summary>
        DelegateList<void(KanbanBoard&, Int32, Int32, Int32, Int32)> CardMoved;
        /// <summary>卡片激活通知（Enter 或重复点击）。</summary>
        DelegateList<void(KanbanBoard&, Int32, Int32)> CardActivated;

        /// <summary>卡片总数。</summary>
        /// <returns>所有列的卡片数之和。</returns>
        [[nodiscard]] Int32 CardCount() const
        {
            Int32 total = 0;
            const SizeType ColumnsCount = Columns.Count();
            for (SizeType index = 0; index < ColumnsCount; ++index)
            {
                total += static_cast<Int32>(Columns[index].Cards.Count());
            }
            return total;
        }

        /// <summary>清空所有列与选中状态。</summary>
        void Clear()
        {
            Columns.Clear();
            SelectedColumn = -1;
            SelectedCard = -1;
            InvalidateMeasure();
        }

        /// <summary>追加一列。</summary>
        /// <param name="title">列标题。</param>
        /// <returns>新列的下标。</returns>
        Int32 AddColumn(StringView title)
        {
            KanbanColumn column;
            column.Title = String(title);
            Columns.PushBack(std::move(column));
            if (SelectedColumn < 0) { SelectedColumn = static_cast<Int32>(Columns.Count()) - 1; }
            InvalidateMeasure();
            return static_cast<Int32>(Columns.Count()) - 1;
        }

        /// <summary>向指定列追加卡片。</summary>
        /// <param name="column">列下标。</param>
        /// <param name="card">卡片。</param>
        /// <returns>列下标非法返回 false。</returns>
        bool AddCard(Int32 column, const KanbanCard& card)
        {
            if (column < 0 || column >= static_cast<Int32>(Columns.Count())) { return false; }
            Columns[column].Cards.PushBack(card);
            NormalizeSelection();
            InvalidateMeasure();
            return true;
        }

        /// <summary>删除指定卡片。</summary>
        /// <param name="column">列下标。</param>
        /// <param name="row">行下标。</param>
        /// <returns>删除成功返回 true。</returns>
        bool RemoveCard(Int32 column, Int32 row)
        {
            if (column < 0 || column >= static_cast<Int32>(Columns.Count())) { return false; }
            auto& cards = Columns[column].Cards;
            if (row < 0 || row >= static_cast<Int32>(cards.Count())) { return false; }
            cards.RemoveAt(row);
            NormalizeSelection();
            InvalidateMeasure();
            return true;
        }

        /// <summary>按 Id 查找卡片。</summary>
        /// <param name="id">卡片标识。</param>
        /// <param name="column">输出列下标。</param>
        /// <param name="row">输出行下标。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] bool FindCard(StringView id, Int32& column, Int32& row) const
        {
            const SizeType ColumnsCount = Columns.Count();
            for (SizeType columnIndex = 0; columnIndex < ColumnsCount; ++columnIndex)
            {
                const auto& cards = Columns[columnIndex].Cards;
                for (SizeType cardIndex = 0; cardIndex < cards.Count(); ++cardIndex)
                {
                    if (StringView(cards[cardIndex].Id) == id)
                    {
                        column = static_cast<Int32>(columnIndex);
                        row = static_cast<Int32>(cardIndex);
                        return true;
                    }
                }
            }
            column = -1;
            row = -1;
            return false;
        }

        /// <summary>取卡片。</summary>
        /// <param name="column">列下标。</param>
        /// <param name="row">行下标。</param>
        /// <returns>卡片指针；越界返回 nullptr。</returns>
        [[nodiscard]] const KanbanCard* CardAt(Int32 column, Int32 row) const
        {
            if (column < 0 || column >= static_cast<Int32>(Columns.Count())) { return nullptr; }
            const auto& cards = Columns[column].Cards;
            if (row < 0 || row >= static_cast<Int32>(cards.Count())) { return nullptr; }
            return &cards[row];
        }

        /// <summary>当前选中的卡片。</summary>
        /// <returns>卡片指针；未选中返回 nullptr。</returns>
        [[nodiscard]] const KanbanCard* SelectedCardPtr() const
        {
            return CardAt(SelectedColumn, SelectedCard);
        }

        /// <summary>设置选中位置（自动钳制，空列选中为 -1）。</summary>
        /// <param name="column">列下标。</param>
        /// <param name="card">行下标。</param>
        /// <returns>选中发生变化返回 true。</returns>
        bool Select(Int32 column, Int32 card)
        {
            const Int32 oldColumn = SelectedColumn;
            const Int32 oldCard = SelectedCard;
            SelectedColumn = column;
            SelectedCard = card;
            NormalizeSelection();
            if (SelectedColumn == oldColumn && SelectedCard == oldCard) { return false; }
            InvalidateVisual();
            (void)SelectionChanged.Invoke(*this, SelectedColumn, SelectedCard);
            return true;
        }

        /// <summary>在列/行方向移动选中。</summary>
        /// <param name="deltaColumn">列增量。</param>
        /// <param name="deltaRow">行增量。</param>
        /// <returns>选中发生变化返回 true。</returns>
        bool MoveSelection(Int32 deltaColumn, Int32 deltaRow)
        {
            if (Columns.Count() == 0) { return false; }
            Int32 column = SelectedColumn < 0 ? 0 : SelectedColumn + deltaColumn;
            if (column < 0) { column = 0; }
            if (column >= static_cast<Int32>(Columns.Count()))
            {
                column = static_cast<Int32>(Columns.Count()) - 1;
            }
            const Int32 count = static_cast<Int32>(Columns[column].Cards.Count());
            Int32 card = SelectedCard < 0 ? 0 : SelectedCard + deltaRow;
            if (count == 0)
            {
                card = -1;
            }
            else
            {
                if (card < 0) { card = 0; }
                if (card >= count) { card = count - 1; }
            }
            return Select(column, card);
        }

        /// <summary>把卡片移动到另一列（或同列另一位置）。</summary>
        /// <param name="fromColumn">源列。</param>
        /// <param name="fromRow">源行。</param>
        /// <param name="toColumn">目标列。</param>
        /// <param name="toRow">目标位置；负数表示追加到末尾。</param>
        /// <returns>移动成功返回 true。</returns>
        bool MoveCard(Int32 fromColumn, Int32 fromRow, Int32 toColumn, Int32 toRow = -1)
        {
            if (fromColumn < 0 || fromColumn >= static_cast<Int32>(Columns.Count())) { return false; }
            if (toColumn < 0 || toColumn >= static_cast<Int32>(Columns.Count())) { return false; }
            auto& sourceCards = Columns[fromColumn].Cards;
            if (fromRow < 0 || fromRow >= static_cast<Int32>(sourceCards.Count())) { return false; }
            auto& targetCards = Columns[toColumn].Cards;
            if (toRow < 0 || toRow > static_cast<Int32>(targetCards.Count()))
            {
                toRow = static_cast<Int32>(targetCards.Count());
            }
            const KanbanCard card = sourceCards[fromRow];
            sourceCards.RemoveAt(fromRow);
            // 同列移动：删除后目标位置左侧，需要补偿一位
            if (fromColumn == toColumn && toRow > fromRow) { --toRow; }
            targetCards.Insert(toRow, card);
            SelectedColumn = toColumn;
            SelectedCard = toRow;
            InvalidateMeasure();
            (void)SelectionChanged.Invoke(*this, SelectedColumn, SelectedCard);
            (void)CardMoved.Invoke(*this, fromColumn, fromRow, toColumn, toRow);
            return true;
        }

        /// <summary>触发当前选中卡片的激活通知。</summary>
        /// <returns>有选中卡片并已触发返回 true。</returns>
        bool ActivateSelected()
        {
            if (SelectedCardPtr() == nullptr) { return false; }
            (void)CardActivated.Invoke(*this, SelectedColumn, SelectedCard);
            return true;
        }

        /// <summary>看板可用区域。</summary>
        /// <returns>矩形。</returns>
        [[nodiscard]] UiRect BoardRect() const noexcept
        {
            return UiRect(finalRect.X + Padding, finalRect.Y + Padding,
                          finalRect.Width - Padding * 2, finalRect.Height - Padding * 2);
        }

        /// <summary>第 column 列的矩形。</summary>
        /// <param name="column">列下标。</param>
        /// <returns>矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect ColumnRect(Int32 column) const noexcept
        {
            if (column < 0 || column >= static_cast<Int32>(Columns.Count())) { return UiRect(); }
            const UiRect board = BoardRect();
            return UiRect(board.X + column * (ColumnWidth + ColumnSpacing), board.Y,
                          ColumnWidth, board.Height);
        }

        /// <summary>列标题栏矩形。</summary>
        /// <param name="column">列下标。</param>
        /// <returns>矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect HeaderRect(Int32 column) const noexcept
        {
            const UiRect columnRect = ColumnRect(column);
            return UiRect(columnRect.X, columnRect.Y, columnRect.Width, HeaderHeight);
        }

        /// <summary>卡片矩形。</summary>
        /// <param name="column">列下标。</param>
        /// <param name="row">行下标。</param>
        /// <returns>矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect CardRect(Int32 column, Int32 row) const noexcept
        {
            if (column < 0 || column >= static_cast<Int32>(Columns.Count())) { return UiRect(); }
            if (row < 0 || row >= static_cast<Int32>(Columns[column].Cards.Count()))
            {
                return UiRect();
            }
            const UiRect columnRect = ColumnRect(column);
            return UiRect(columnRect.X + CardPadding,
                          columnRect.Y + HeaderHeight + CardPadding +
                              row * (CardHeight + CardSpacing),
                          columnRect.Width - CardPadding * 2, CardHeight);
        }

        /// <summary>当前高度下每列可完整显示的行数。</summary>
        /// <returns>行数（至少 0）。</returns>
        [[nodiscard]] Int32 VisibleCardRows() const noexcept
        {
            const Int32 available = finalRect.Height - Padding * 2 - HeaderHeight - CardPadding;
            if (available <= 0) { return 0; }
            return available / (CardHeight + CardSpacing);
        }

        /// <summary>测量：按列数计算宽高。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 columns = static_cast<Int32>(Columns.Count());
            if (columns == 0) { return UiSize(Padding * 2, Padding * 2 + HeaderHeight); }
            Int32 rows = 0;
            for (SizeType index = 0; index < Columns.Count(); ++index)
            {
                const Int32 count = static_cast<Int32>(Columns[index].Cards.Count());
                if (count > rows) { rows = count; }
            }
            const Int32 width = Padding * 2 + columns * ColumnWidth +
                                (columns - 1) * ColumnSpacing;
            const Int32 height = Padding * 2 + HeaderHeight + CardPadding +
                                 rows * (CardHeight + CardSpacing);
            return UiSize(width, height);
        }

        /// <summary>排列：记录矩形并钳制选中。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            NormalizeSelection();
        }

        /// <summary>命中测试：看板范围内命中自身。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中时返回自身。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            return finalRect.Contains(point) ? this : nullptr;
        }

        /// <summary>渲染：列背景、标题栏、卡片与选中框。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (finalRect.Width <= 0 || finalRect.Height <= 0) { return; }
            const UiRect board = BoardRect();
            context.FillRoundedRectangle(board, BoardBackground, 8);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            const Int32 visibleRows = VisibleCardRows();
            for (SizeType index = 0; index < Columns.Count(); ++index)
            {
                const Int32 column = static_cast<Int32>(index);
                const KanbanColumn& data = Columns[index];
                const UiRect columnRect = ColumnRect(column);
                context.FillRoundedRectangle(columnRect, ColumnBackground, 6);
                const UiRect header = HeaderRect(column);
                context.FillRoundedRectangle(header, data.HeaderBackground, 6);
                context.DrawText(data.Title.View(), header.X + 10,
                                 header.Y + (header.Height - textHeight) / 2,
                                 TitleColor, 1);
                if (ShowCardCount)
                {
                    const String countText = CountText(static_cast<Int32>(data.Cards.Count()));
                    const Int32 countWidth = static_cast<Int32>(countText.Length()) * 6;
                    context.DrawText(countText.View(),
                                     header.X + header.Width - 10 - countWidth,
                                     header.Y + (header.Height - textHeight) / 2,
                                     DescriptionColor, 1);
                }
                const Int32 rows = static_cast<Int32>(data.Cards.Count()) < visibleRows
                                       ? static_cast<Int32>(data.Cards.Count())
                                       : visibleRows;
                for (Int32 row = 0; row < rows; ++row)
                {
                    const KanbanCard& card = data.Cards[row];
                    const UiRect rect = CardRect(column, row);
                    context.FillRoundedRectangle(rect, CardBackground, 4);
                    context.FillRectangle(UiRect(rect.X, rect.Y + 4, 3, rect.Height - 8),
                                          card.Accent);
                    context.DrawRectangleOutline(
                        rect, column == SelectedColumn && row == SelectedCard
                                  ? SelectionColor
                                  : CardBorder);
                    context.DrawText(card.Title.View(), rect.X + 12, rect.Y + 8,
                                     TitleColor, 1);
                    if (!card.Description.IsEmpty())
                    {
                        context.DrawText(card.Description.View(), rect.X + 12,
                                         rect.Y + 8 + textHeight + 2,
                                         DescriptionColor, 1);
                    }
                    if (!card.Tag.IsEmpty())
                    {
                        const Int32 tagWidth = static_cast<Int32>(card.Tag.Length()) * 6 + 12;
                        const UiRect tag(rect.X + rect.Width - tagWidth - 8,
                                         rect.Y + rect.Height - textHeight - 10,
                                         tagWidth, textHeight + 4);
                        context.FillRoundedRectangle(tag, TagBackground, 3);
                        context.DrawText(card.Tag.View(), tag.X + 6, tag.Y + 2,
                                         TagForeground, 1);
                    }
                }
            }
        }

        /// <summary>鼠标点击：选中命中的卡片。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left) { return false; }
            if (!finalRect.Contains(args.Position)) { return false; }
            const Int32 columns = static_cast<Int32>(Columns.Count());
            for (Int32 column = 0; column < columns; ++column)
            {
                const Int32 count = static_cast<Int32>(Columns[column].Cards.Count());
                for (Int32 row = 0; row < count; ++row)
                {
                    if (!CardRect(column, row).Contains(args.Position)) { continue; }
                    const bool wasSelected = column == SelectedColumn && row == SelectedCard;
                    (void)Select(column, row);
                    if (wasSelected) { (void)ActivateSelected(); }
                    return true;
                }
            }
            return true;   // 点在空白处：吞掉事件，避免穿透到下层
        }

        /// <summary>键盘：方向键移动选中、Enter 激活、Home/End 与翻页。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled || Columns.Count() == 0) { return false; }
            switch (args.Key)
            {
                case UiKey::Left: return MoveSelection(-1, 0);
                case UiKey::Right: return MoveSelection(1, 0);
                case UiKey::Up: return MoveSelection(0, -1);
                case UiKey::Down: return MoveSelection(0, 1);
                case UiKey::PageUp: return MoveSelection(0, -3);
                case UiKey::PageDown: return MoveSelection(0, 3);
                case UiKey::Home: return Select(SelectedColumn, 0);
                case UiKey::End:
                    return Select(SelectedColumn,
                                  static_cast<Int32>(Columns[SelectedColumn < 0 ? 0 : SelectedColumn]
                                                         .Cards.Count()) -
                                      1);
                case UiKey::Enter: return ActivateSelected();
                default: return false;
            }
        }

    private:
        /// <summary>把选中位置钳制到合法范围（空列选中为 -1，不触发通知）。</summary>
        void NormalizeSelection()
        {
            if (Columns.Count() == 0)
            {
                SelectedColumn = -1;
                SelectedCard = -1;
                return;
            }
            if (SelectedColumn < 0) { SelectedColumn = 0; }
            if (SelectedColumn >= static_cast<Int32>(Columns.Count()))
            {
                SelectedColumn = static_cast<Int32>(Columns.Count()) - 1;
            }
            const Int32 count = static_cast<Int32>(Columns[SelectedColumn].Cards.Count());
            if (count == 0)
            {
                SelectedCard = -1;
                return;
            }
            if (SelectedCard < 0) { SelectedCard = 0; }
            if (SelectedCard >= count) { SelectedCard = count - 1; }
        }

        /// <summary>把非负整数转成十进制文本（不依赖 String::Format）。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>十进制文本。</returns>
        [[nodiscard]] static String CountText(Int32 value)
        {
            if (value <= 0) { return String("0"); }
            char buffer[12];
            Int32 length = 0;
            while (value > 0 && length < 12)
            {
                buffer[length++] = static_cast<char>('0' + value % 10);
                value /= 10;
            }
            String text;
            for (Int32 index = length - 1; index >= 0; --index)
            {
                text.PushBack(buffer[index]);
            }
            return text;
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_KANBANBOARD_H
