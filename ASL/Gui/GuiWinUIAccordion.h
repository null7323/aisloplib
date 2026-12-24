// ============================================================================
//  ASL/Gui/GuiWinUIAccordion.h
//  Accordion —— 多段折叠面板：每段一个标题栏 + 可展开内容。
//
//    * 段内容作为子元素由 Panel 托管，展开/收起通过 Visibility 控制；
//    * `IsSingleExpand` = true 时同一时刻只展开一段（手风琴语义）；
//    * 标题点击切换、上下键移动焦点、空格/回车展开收起、Home/End 跳转；
//    * 与 Expander 的分工：Expander 是单个可折叠容器，Accordion 管理多段互斥。
// ============================================================================
#ifndef ASL_GUI_WINUIACCORDION_H
#define ASL_GUI_WINUIACCORDION_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>折叠面板的一段。</summary>
    struct AccordionSection
    {
        /// <summary>标题文本。</summary>
        String Header;
        /// <summary>是否展开。</summary>
        bool IsExpanded = false;
    };

    /// <summary>多段折叠面板。</summary>
    class Accordion final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Accordion"; }

        /// <summary>段列表（下标与子元素一一对应）。</summary>
        Collections::List<AccordionSection> Sections;
        /// <summary>键盘焦点所在段下标。</summary>
        Int32 FocusedIndex = 0;
        /// <summary>标题栏高度。</summary>
        Int32 HeaderHeight = 36;
        /// <summary>段间距。</summary>
        Int32 Spacing = 4;
        /// <summary>内容左右内缩。</summary>
        Int32 ContentInset = 8;
        /// <summary>是否只允许同时展开一段。</summary>
        bool IsSingleExpand = true;
        /// <summary>收起状态标题底色。</summary>
        Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFFF3F3F3u);
        /// <summary>展开状态标题底色。</summary>
        Drawing::Color ExpandedHeaderBackground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        /// <summary>标题文字颜色。</summary>
        Drawing::Color HeaderForeground = Drawing::Color::FromArgb(0xFF202020u);
        /// <summary>内容底色。</summary>
        Drawing::Color ContentBackground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        /// <summary>边框颜色。</summary>
        Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFFD0D0D0u);
        /// <summary>键盘焦点框颜色。</summary>
        Drawing::Color FocusColor = Drawing::Color::FromArgb(0xFF0067C0u);
        /// <summary>展开状态变化通知（参数为段下标与新状态）。</summary>
        DelegateList<void(Accordion&, Int32, bool)> ExpandedChanged;

        /// <summary>追加一段（接管内容所有权）。</summary>
        /// <param name="header">标题。</param>
        /// <param name="content">内容元素；nullptr 表示占位。</param>
        /// <param name="expanded">初始是否展开。</param>
        void AddSection(StringView header, UiElement* content, bool expanded = false)
        {
            AccordionSection section;
            section.Header = String(header);
            section.IsExpanded = expanded;
            Sections.PushBack(section);
            AddChild(content);
            SyncChildVisibility();
            InvalidateMeasure();
        }

        /// <summary>补齐缺失的段（XAML 直接挂子元素时使用）。</summary>
        void SyncSections()
        {
            while (Sections.Count() < ChildCount())
            {
                AccordionSection section;
                section.Header = String("Section ");
                AppendNumber(section.Header, static_cast<Int32>(Sections.Count()) + 1);
                Sections.PushBack(section);
            }
        }

        /// <summary>按段状态同步子元素可见性（收起 = Collapsed）。</summary>
        void SyncChildVisibility()
        {
            const SizeType count = Sections.Count() < ChildCount() ? Sections.Count()
                                                                   : ChildCount();
            for (SizeType index = 0; index < count; ++index)
            {
                UiElement* child = GetChildAt(index);
                child->Visibility = Sections[index].IsExpanded ? UiVisibility::Visible
                                                               : UiVisibility::Collapsed;
            }
        }

        /// <summary>查询某段是否展开。</summary>
        /// <param name="index">段下标。</param>
        /// <returns>展开返回 true。</returns>
        [[nodiscard]] bool IsExpanded(Int32 index) const
        {
            if (index < 0 || static_cast<SizeType>(index) >= Sections.Count()) { return false; }
            return Sections[static_cast<SizeType>(index)].IsExpanded;
        }

        /// <summary>第一个展开段的下标。</summary>
        /// <returns>下标；全部收起返回 -1。</returns>
        [[nodiscard]] Int32 ExpandedIndex() const noexcept
        {
            const SizeType SectionsCount = Sections.Count();
            for (SizeType index = 0; index < SectionsCount; ++index)
            {
                if (Sections[index].IsExpanded) { return static_cast<Int32>(index); }
            }
            return -1;
        }

        /// <summary>设置展开状态（单展开模式会收起其它段）。</summary>
        /// <param name="index">段下标。</param>
        /// <param name="expanded">目标状态。</param>
        /// <returns>发生变化返回 true。</returns>
        bool SetExpanded(Int32 index, bool expanded)
        {
            if (index < 0 || static_cast<SizeType>(index) >= Sections.Count()) { return false; }
            bool changed = false;
            if (IsSingleExpand && expanded)
            {
                for (SizeType other = 0; other < Sections.Count(); ++other)
                {
                    if (static_cast<Int32>(other) == index) { continue; }
                    if (!Sections[other].IsExpanded) { continue; }
                    Sections[other].IsExpanded = false;
                    changed = true;
                    (void)ExpandedChanged.Invoke(*this, static_cast<Int32>(other), false);
                }
            }
            if (Sections[static_cast<SizeType>(index)].IsExpanded != expanded)
            {
                Sections[static_cast<SizeType>(index)].IsExpanded = expanded;
                changed = true;
                (void)ExpandedChanged.Invoke(*this, index, expanded);
            }
            if (changed)
            {
                SyncChildVisibility();
                InvalidateMeasure();
            }
            else
            {
                SyncChildVisibility();
            }
            return changed;
        }

        /// <summary>切换某段展开状态。</summary>
        /// <param name="index">段下标。</param>
        /// <returns>发生变化返回 true。</returns>
        bool Toggle(Int32 index)
        {
            return SetExpanded(index, !IsExpanded(index));
        }

        /// <summary>设置键盘焦点段（不改变展开状态）。</summary>
        /// <param name="index">段下标（钳制到有效范围）。</param>
        /// <returns>发生变化返回 true。</returns>
        bool SetFocusedIndex(Int32 index)
        {
            if (Sections.Count() == 0) { return false; }
            if (index < 0) { index = 0; }
            if (index >= static_cast<Int32>(Sections.Count()))
            {
                index = static_cast<Int32>(Sections.Count()) - 1;
            }
            if (index == FocusedIndex) { return false; }
            FocusedIndex = index;
            InvalidateVisual();
            return true;
        }

        /// <summary>标题栏矩形。</summary>
        /// <param name="index">段下标。</param>
        /// <returns>矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect HeaderRect(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= Sections.Count())
            {
                return UiRect();
            }
            Int32 y = finalRect.Y;
            for (Int32 current = 0; current < index; ++current)
            {
                y += HeaderHeight;
                y += ContentHeightOf(current);
                y += Spacing;
            }
            return UiRect(finalRect.X, y, finalRect.Width, HeaderHeight);
        }

        /// <summary>内容矩形（收起时高度为 0）。</summary>
        /// <param name="index">段下标。</param>
        /// <returns>矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect ContentRect(Int32 index) const noexcept
        {
            const UiRect header = HeaderRect(index);
            if (header.Width <= 0) { return UiRect(); }
            return UiRect(header.X + ContentInset, header.Y + HeaderHeight,
                          header.Width - ContentInset * 2, ContentHeightOf(index));
        }

        /// <summary>测量：标题栏 + 已展开内容的高度和。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            SyncSections();
            SyncChildVisibility();
            Int32 width = available.Width > 0 ? available.Width : 240;
            Int32 total = 0;
            for (SizeType index = 0; index < Sections.Count(); ++index)
            {
                total += HeaderHeight;
                if (Sections[index].IsExpanded && index < ChildCount())
                {
                    UiElement* child = GetChildAt(index);
                    child->Measure(UiSize(width - ContentInset * 2,
                                          available.Height > 0 ? available.Height : 0));
                    total += child->GetDesiredSize().Height;
                }
                total += Spacing;
            }
            if (Sections.Count() > 0) { total -= Spacing; }
            return UiSize(width, total);
        }

        /// <summary>排列：逐段放置标题与内容。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            SyncSections();
            SyncChildVisibility();
            Int32 y = rect.Y;
            for (SizeType index = 0; index < Sections.Count(); ++index)
            {
                y += HeaderHeight;
                if (Sections[index].IsExpanded && index < ChildCount())
                {
                    UiElement* child = GetChildAt(index);
                    const Int32 height = child->GetDesiredSize().Height;
                    child->Arrange(UiRect(rect.X + ContentInset, y,
                                          rect.Width - ContentInset * 2, height));
                    y += height;
                }
                y += Spacing;
            }
        }

        /// <summary>渲染：段标题、展开内容底色、焦点框与箭头。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            for (SizeType index = 0; index < Sections.Count(); ++index)
            {
                const UiRect header = HeaderRect(static_cast<Int32>(index));
                if (header.Width <= 0) { continue; }
                const bool expanded = Sections[index].IsExpanded;
                context.FillRectangle(header, expanded ? ExpandedHeaderBackground
                                                       : HeaderBackground);
                context.DrawRectangleOutline(header, BorderBrush);
                const String& title = Sections[index].Header;
                context.DrawText(title.View(), header.X + 10,
                                 header.Y + (header.Height - textHeight) / 2,
                                 HeaderForeground, 1);
                context.DrawText(expanded ? "v" : ">", header.X + header.Width - 18,
                                 header.Y + (header.Height - textHeight) / 2,
                                 HeaderForeground, 1);
                if (expanded)
                {
                    const UiRect content = ContentRect(static_cast<Int32>(index));
                    if (content.Height > 0)
                    {
                        context.FillRectangle(content, ContentBackground);
                        context.DrawRectangleOutline(content, BorderBrush);
                    }
                }
                if (static_cast<Int32>(index) == FocusedIndex)
                {
                    context.DrawRectangleOutline(header, FocusColor);
                }
            }
        }

        /// <summary>鼠标点击标题：聚焦并切换展开状态。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>命中标题返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            for (Int32 index = 0; index < static_cast<Int32>(Sections.Count()); ++index)
            {
                if (HeaderRect(index).Contains(args.Position))
                {
                    (void)SetFocusedIndex(index);
                    return Toggle(index);
                }
            }
            return false;
        }

        /// <summary>键盘：上下/Home/End 移动焦点，空格/回车切换。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled || Sections.Count() == 0) { return false; }
            const Int32 count = static_cast<Int32>(Sections.Count());
            switch (args.Key)
            {
                case UiKey::Up: return SetFocusedIndex(FocusedIndex - 1);
                case UiKey::Down: return SetFocusedIndex(FocusedIndex + 1);
                case UiKey::Home: return SetFocusedIndex(0);
                case UiKey::End: return SetFocusedIndex(count - 1);
                case UiKey::Space:
                case UiKey::Enter: return Toggle(FocusedIndex);
                default: return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>主题前景色。</summary>
        /// <param name="color">标题颜色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            HeaderForeground = color;
        }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">标题底色。</param>
        /// <param name="border">边框颜色。</param>
        /// <param name="hover">强调色（焦点框）。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            HeaderBackground = surface;
            BorderBrush = border;
            FocusColor = hover;
        }

    private:
        /// <summary>某段展开时的内容高度（子元素期望高度；收起或缺失为 0）。</summary>
        /// <param name="index">段下标。</param>
        /// <returns>高度。</returns>
        [[nodiscard]] Int32 ContentHeightOf(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= Sections.Count()) { return 0; }
            if (!Sections[static_cast<SizeType>(index)].IsExpanded) { return 0; }
            if (static_cast<SizeType>(index) >= ChildCount()) { return 0; }
            return GetChildAt(static_cast<SizeType>(index))->GetDesiredSize().Height;
        }

        /// <summary>追加十进制整数（用于自动生成段标题）。</summary>
        /// <param name="out">输出。</param>
        /// <param name="value">整数。</param>
        static void AppendNumber(String& out, Int32 value)
        {
            if (value == 0) { out.PushBack('0'); return; }
            if (value < 0) { out.PushBack('-'); value = -value; }
            char digits[12] = {};
            Int32 count = 0;
            while (value > 0 && count < 11)
            {
                digits[count++] = static_cast<char>('0' + value % 10);
                value /= 10;
            }
            while (count > 0) { out.PushBack(digits[--count]); }
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WINUIACCORDION_H
