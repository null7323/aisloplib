// ============================================================================
//  ASL/Gui/GuiWinUICommandPalette.h
//  CommandPalette —— 命令面板：搜索框 + 实时过滤的命令列表 + 键盘操作。
//
//    * 输入即时过滤（标题/副标题子串、大小写不敏感）；
//    * 上下键/Home/End/滚轮移动选中，Enter 触发，Escape 关闭；
//    * 字符键追加查询、Backspace 删除；点击行可直接触发；
//    * 面板自行绘制圆角背景与搜索行，可作为覆盖层放在界面上方。
// ============================================================================
#ifndef ASL_GUI_WINUICOMMANDPALETTE_H
#define ASL_GUI_WINUICOMMANDPALETTE_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>命令面板中的一条命令。</summary>
    struct CommandPaletteItem
    {
        /// <summary>标题（主文本）。</summary>
        String Title;
        /// <summary>副标题（可选）。</summary>
        String Subtitle;
        /// <summary>快捷键提示（右侧）。</summary>
        String Shortcut;
    };

    /// <summary>命令面板控件。</summary>
    class CommandPalette final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "CommandPalette"; }

        /// <summary>全部命令。</summary>
        Collections::List<CommandPaletteItem> Items;
        /// <summary>当前查询文本。</summary>
        String Query;
        /// <summary>空查询时的占位文本。</summary>
        String Placeholder = String("输入命令…");
        /// <summary>是否展开。</summary>
        bool IsOpen = false;
        /// <summary>选中项（过滤后列表中的位置，-1 = 无）。</summary>
        Int32 SelectedIndex = 0;
        /// <summary>搜索行高度。</summary>
        Int32 SearchHeight = 40;
        /// <summary>单行高度。</summary>
        Int32 ItemHeight = 44;
        /// <summary>最多显示的行数。</summary>
        Int32 MaxVisible = 8;
        /// <summary>面板宽度。</summary>
        Int32 PanelWidth = 420;
        /// <summary>面板底色。</summary>
        Drawing::Color PanelBackground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        /// <summary>边框颜色。</summary>
        Drawing::Color BorderColor = Drawing::Color::FromArgb(0xFFD0D0D0u);
        /// <summary>标题颜色。</summary>
        Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFF202020u);
        /// <summary>副标题/占位文本颜色。</summary>
        Drawing::Color SubtitleColor = Drawing::Color::FromArgb(0xFF808080u);
        /// <summary>快捷键颜色。</summary>
        Drawing::Color ShortcutColor = Drawing::Color::FromArgb(0xFF606060u);
        /// <summary>选中行底色。</summary>
        Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFFE5F1FBu);
        /// <summary>查询变化通知。</summary>
        DelegateList<void(CommandPalette&, StringView)> QueryChanged;
        /// <summary>命令触发通知（参数为原始 Items 下标）。</summary>
        DelegateList<void(CommandPalette&, Int32)> ItemInvoked;
        /// <summary>面板关闭通知。</summary>
        DelegateList<void(CommandPalette&)> Closed;
        /// <summary>展开状态变化通知。</summary>
        DelegateList<void(CommandPalette&, bool)> OpenChanged;

        /// <summary>构造：默认不裁剪，便于作为覆盖层。</summary>
        CommandPalette() { ClipToBounds = false; }

        /// <summary>展开面板（可带初始查询）。</summary>
        /// <param name="initialQuery">初始查询。</param>
        /// <returns>由关闭变为展开返回 true。</returns>
        bool Open(StringView initialQuery = StringView())
        {
            const bool wasOpen = IsOpen;
            Query = String(initialQuery);
            IsOpen = true;
            SelectedIndex = 0;
            NormalizeSelection();
            InvalidateMeasure();
            if (!wasOpen) { (void)OpenChanged.Invoke(*this, true); }
            return !wasOpen;
        }

        /// <summary>关闭面板并清空查询。</summary>
        /// <returns>由展开变为关闭返回 true。</returns>
        bool Close()
        {
            if (!IsOpen) { return false; }
            IsOpen = false;
            Query = String();
            InvalidateMeasure();
            (void)OpenChanged.Invoke(*this, false);
            (void)Closed.Invoke(*this);
            return true;
        }

        /// <summary>设置查询文本并重新过滤。</summary>
        /// <param name="query">查询。</param>
        /// <returns>文本变化返回 true。</returns>
        bool SetQuery(StringView query)
        {
            const String value(query);
            if (value == Query) { return false; }
            Query = value;
            NormalizeSelection();
            InvalidateMeasure();
            (void)QueryChanged.Invoke(*this, StringView(Query));
            return true;
        }

        /// <summary>判断命令是否匹配当前查询。</summary>
        /// <param name="item">命令。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] bool Matches(const CommandPaletteItem& item) const
        {
            if (Query.IsEmpty()) { return true; }
            return ContainsIgnoreCase(StringView(item.Title), StringView(Query)) ||
                   ContainsIgnoreCase(StringView(item.Subtitle), StringView(Query));
        }

        /// <summary>过滤后的命令数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] Int32 FilteredCount() const
        {
            Int32 count = 0;
            const SizeType ItemsCount = Items.Count();
            for (SizeType index = 0; index < ItemsCount; ++index)
            {
                if (Matches(Items[index])) { ++count; }
            }
            return count;
        }

        /// <summary>可见行数（过滤数量按 MaxVisible 钳制）。</summary>
        /// <returns>可见行数。</returns>
        [[nodiscard]] Int32 VisibleCount() const
        {
            const Int32 count = FilteredCount();
            if (count <= 0) { return 0; }
            return count < MaxVisible ? count : MaxVisible;
        }

        /// <summary>把选中位置钳制到有效范围。</summary>
        void NormalizeSelection() noexcept
        {
            const Int32 count = FilteredCount();
            if (count <= 0)
            {
                SelectedIndex = -1;
                return;
            }
            if (SelectedIndex < 0) { SelectedIndex = 0; }
            if (SelectedIndex >= count) { SelectedIndex = count - 1; }
        }

        /// <summary>设置选中位置。</summary>
        /// <param name="index">过滤后列表位置。</param>
        /// <returns>发生变化返回 true。</returns>
        bool SetSelectedIndex(Int32 index)
        {
            const Int32 count = FilteredCount();
            if (count <= 0) { return false; }
            if (index < 0) { index = 0; }
            if (index >= count) { index = count - 1; }
            if (index == SelectedIndex) { return false; }
            SelectedIndex = index;
            InvalidateVisual();
            return true;
        }

        /// <summary>取过滤后指定位置的命令。</summary>
        /// <param name="position">过滤后位置。</param>
        /// <returns>命令指针；越界返回 nullptr。</returns>
        [[nodiscard]] const CommandPaletteItem* FilteredItem(Int32 position) const
        {
            if (position < 0) { return nullptr; }
            Int32 current = 0;
            const SizeType ItemsCount = Items.Count();
            for (SizeType index = 0; index < ItemsCount; ++index)
            {
                if (!Matches(Items[index])) { continue; }
                if (current == position) { return &Items[index]; }
                ++current;
            }
            return nullptr;
        }

        /// <summary>搜索行矩形。</summary>
        /// <returns>矩形。</returns>
        [[nodiscard]] UiRect SearchRect() const noexcept
        {
            return UiRect(finalRect.X, finalRect.Y, finalRect.Width, SearchHeight);
        }

        /// <summary>过滤后第 position 行的矩形。</summary>
        /// <param name="position">过滤后位置。</param>
        /// <returns>矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect ItemRect(Int32 position) const noexcept
        {
            if (position < 0 || position >= VisibleCount()) { return UiRect(); }
            return UiRect(finalRect.X, finalRect.Y + SearchHeight + position * ItemHeight,
                          finalRect.Width, ItemHeight);
        }

        /// <summary>测量：展开时返回面板尺寸，关闭时为 0。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (!IsOpen) { return UiSize(0, 0); }
            const Int32 visible = VisibleCount();
            Int32 width = PanelWidth;
            return UiSize(width, SearchHeight + visible * ItemHeight + 8);
        }

        /// <summary>排列：记录矩形并钳制选中。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            NormalizeSelection();
        }

        /// <summary>渲染：面板、搜索行与命令列表。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (!IsOpen) { return; }
            context.FillRoundedRectangle(finalRect, PanelBackground, 8);
            context.DrawRectangleOutline(finalRect, BorderColor);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            const UiRect search = SearchRect();
            const bool showPlaceholder = Query.IsEmpty();
            context.DrawText(showPlaceholder ? Placeholder.View() : Query.View(),
                             search.X + 12, search.Y + (search.Height - textHeight) / 2,
                             showPlaceholder ? SubtitleColor : TitleColor, 1);
            // 光标
            const Int32 caretX = search.X + 12 +
                                 static_cast<Int32>((showPlaceholder ? 0 : Query.Length()) * 6);
            context.FillRectangle(UiRect(caretX + 1, search.Y + 10, 1, search.Height - 20),
                                  TitleColor);
            context.FillRectangle(UiRect(search.X, search.Y + search.Height - 1,
                                         search.Width, 1),
                                  BorderColor);
            const Int32 visible = VisibleCount();
            if (visible == 0)
            {
                context.DrawText("无匹配命令", finalRect.X + 12,
                                 finalRect.Y + SearchHeight + 12, SubtitleColor, 1);
                return;
            }
            for (Int32 position = 0; position < visible; ++position)
            {
                const UiRect row = ItemRect(position);
                if (position == SelectedIndex)
                {
                    context.FillRectangle(row, SelectedBackground);
                }
                const CommandPaletteItem* item = FilteredItem(position);
                if (item == nullptr) { continue; }
                context.DrawText(item->Title.View(), row.X + 12,
                                 row.Y + (item->Subtitle.IsEmpty()
                                              ? (row.Height - textHeight) / 2
                                              : 6),
                                 TitleColor, 1);
                if (!item->Subtitle.IsEmpty())
                {
                    context.DrawText(item->Subtitle.View(), row.X + 12,
                                     row.Y + 6 + textHeight + 2, SubtitleColor, 1);
                }
                if (!item->Shortcut.IsEmpty())
                {
                    const Int32 shortcutWidth =
                        static_cast<Int32>(item->Shortcut.Length()) * 6;
                    context.DrawText(item->Shortcut.View(),
                                     row.X + row.Width - 12 - shortcutWidth,
                                     row.Y + (row.Height - textHeight) / 2,
                                     ShortcutColor, 1);
                }
            }
        }

        /// <summary>命中测试：展开时覆盖面板范围。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中时返回自身。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            if (!IsOpen) { return nullptr; }
            return finalRect.Contains(point) ? this : nullptr;
        }

        /// <summary>鼠标点击：命令行触发，搜索行仅聚焦。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsOpen || !IsEnabled || args.Button != UiMouseButton::Left) { return false; }
            if (!finalRect.Contains(args.Position)) { return false; }
            const Int32 offset = args.Position.Y - finalRect.Y - SearchHeight;
            if (offset < 0) { return true; }
            const Int32 position = offset / ItemHeight;
            if (position < 0 || position >= VisibleCount()) { return true; }
            (void)SetSelectedIndex(position);
            InvokeSelected();
            return true;
        }

        /// <summary>滚轮：上下移动选中。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (!IsOpen || args.Delta == 0) { return false; }
            if (args.Delta > 0) { (void)SetSelectedIndex(SelectedIndex - 1); }
            else { (void)SetSelectedIndex(SelectedIndex + 1); }
            return true;
        }

        /// <summary>键盘：字符输入、Backspace、上下/Home/End、Enter、Escape。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsOpen || !IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Escape:
                    (void)Close();
                    return true;
                case UiKey::Enter:
                    if (SelectedIndex >= 0) { InvokeSelected(); }
                    return true;
                case UiKey::Up: (void)SetSelectedIndex(SelectedIndex - 1); return true;
                case UiKey::Down: (void)SetSelectedIndex(SelectedIndex + 1); return true;
                case UiKey::Home: (void)SetSelectedIndex(0); return true;
                case UiKey::End: (void)SetSelectedIndex(FilteredCount() - 1); return true;
                case UiKey::Backspace:
                {
                    if (Query.IsEmpty()) { return true; }
                    String shorter(Query.Data(), Query.Length() - 1);
                    (void)SetQuery(StringView(shorter));
                    return true;
                }
                case UiKey::PageUp:
                    (void)SetSelectedIndex(SelectedIndex - MaxVisible);
                    return true;
                case UiKey::PageDown:
                    (void)SetSelectedIndex(SelectedIndex + MaxVisible);
                    return true;
                default: break;
            }
            if (args.Character >= 32 && args.Character < 127)
            {
                String longer(Query);
                longer.PushBack(args.Character);
                (void)SetQuery(StringView(longer));
                return true;
            }
            return false;
        }

        /// <summary>主题前景色。</summary>
        /// <param name="color">标题颜色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            TitleColor = color;
        }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">面板底色。</param>
        /// <param name="border">边框颜色。</param>
        /// <param name="hover">选中行底色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            PanelBackground = surface;
            BorderColor = border;
            SelectedBackground = hover;
        }

    private:
        /// <summary>触发当前选中项并关闭面板。</summary>
        void InvokeSelected()
        {
            const CommandPaletteItem* item = FilteredItem(SelectedIndex);
            if (item == nullptr) { return; }
            // 计算原始下标
            Int32 source = -1;
            Int32 current = 0;
            for (SizeType index = 0; index < Items.Count(); ++index)
            {
                if (!Matches(Items[index])) { continue; }
                if (current == SelectedIndex) { source = static_cast<Int32>(index); break; }
                ++current;
            }
            if (source < 0) { return; }
            (void)ItemInvoked.Invoke(*this, source);
            (void)Close();
        }

        /// <summary>ASCII 大小写不敏感子串判断。</summary>
        /// <param name="text">文本。</param>
        /// <param name="needle">子串。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool ContainsIgnoreCase(StringView text, StringView needle)
        {
            if (needle.Length() == 0) { return true; }
            if (needle.Length() > text.Length()) { return false; }
            for (SizeType start = 0; start + needle.Length() <= text.Length(); ++start)
            {
                bool match = true;
                const SizeType needleLength = needle.Length();
                for (SizeType index = 0; index < needleLength; ++index)
                {
                    if (LowerChar(text.Data()[start + index]) !=
                        LowerChar(needle.Data()[index]))
                    {
                        match = false;
                        break;
                    }
                }
                if (match) { return true; }
            }
            return false;
        }

        /// <summary>ASCII 转小写。</summary>
        /// <param name="c">字符。</param>
        /// <returns>小写字符。</returns>
        [[nodiscard]] static char LowerChar(char c) noexcept
        {
            return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WINUICOMMANDPALETTE_H
