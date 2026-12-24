#pragma once
#ifndef ASL_GUI_SHELL_H
#define ASL_GUI_SHELL_H

// ============================================================================
//  ASL/Gui/GuiShell.h
//  应用外壳部件：信息条、面包屑、工具栏与分隔线
//
//  背景
//  --------------------------------------------------------------------------
//  桌面应用常见的外壳元素：
//    * InfoBar       —— 信息/成功/警告/错误四级横幅，左侧色条 + 圆形图标，
//                       可显示详情与关闭按钮；
//    * BreadcrumbBar —— 面包屑导航，点击条目切换选中并通知；
//    * ToolBar       —— 水平工具条容器，按子元素期望尺寸排列并垂直居中；
//    * Divider       —— 水平/竖直分隔线，水平线可带居中标签。
//  四者只依赖 RenderContext 与内嵌字体。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * InfoBar 关闭后期望尺寸为 0，不绘制；关闭事件通过 DelegateList 通知；
//  * 面包屑点击命中按条目文本区计算，禁用时不响应；
//  * 工具栏溢出不做换行，超出部分由父级裁剪；
//  * 分隔线标签为空时绘制整条线。
// ============================================================================

#include "Gui.h"

#include <vector>

namespace ASL::Gui
{
    /// <summary>信息条级别。</summary>
    enum class GuiSeverity : UInt8
    {
        /// <summary>信息。</summary>
        Info,
        /// <summary>成功。</summary>
        Success,
        /// <summary>警告。</summary>
        Warning,
        /// <summary>错误。</summary>
        Error
    };

    /// <summary>信息横幅。</summary>
    class InfoBar final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "InfoBar"; }

        /// <summary>级别。</summary>
        GuiSeverity Severity = GuiSeverity::Info;
        /// <summary>主文本。</summary>
        String Text;
        /// <summary>详情文本（空 = 不绘制）。</summary>
        String Detail;
        /// <summary>是否展开。</summary>
        bool IsOpen = true;
        /// <summary>是否显示关闭按钮。</summary>
        bool ShowClose = true;
        /// <summary>背景色。</summary>
        Drawing::Color BackgroundColor = Drawing::Color::FromArgb(0xFF252526u);
        /// <summary>主文本色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>详情文本色。</summary>
        Drawing::Color DetailColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>关闭按钮颜色。</summary>
        Drawing::Color CloseColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>信息级颜色。</summary>
        Drawing::Color InfoColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>成功级颜色。</summary>
        Drawing::Color SuccessColor = Drawing::Color::FromArgb(0xFF22C55Eu);
        /// <summary>警告级颜色。</summary>
        Drawing::Color WarningColor = Drawing::Color::FromArgb(0xFFF59E0Bu);
        /// <summary>错误级颜色。</summary>
        Drawing::Color ErrorColor = Drawing::Color::FromArgb(0xFFEF4444u);

        /// <summary>别名 <c>CloseToken</c>：等价于声明中的目标类型。</summary>
        using CloseToken = DelegateList<void(InfoBar&)>::Token;

        /// <summary>订阅关闭。</summary>
        /// <param name="handler">回调。</param>
        /// <returns>移除令牌。</returns>
        CloseToken AddCloseHandler(const Delegate<void(InfoBar&)>& handler)
        {
            return closeHandlers.Add(handler);
        }

        /// <summary>取消关闭订阅。</summary>
        /// <param name="token">AddCloseHandler 返回的令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveCloseHandler(CloseToken token)
        {
            return closeHandlers.Remove(token);
        }

        /// <summary>关闭信息条并通知。</summary>
        void Close()
        {
            if (!IsOpen)
            {
                return;
            }
            IsOpen = false;
            InvalidateMeasure();
            (void)closeHandlers.Invoke(*this);
        }

        /// <summary>主题表面色（背景）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            (void)border;
            (void)hover;
            BackgroundColor = surface;
        }

        /// <summary>主题前景色（主文本）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>测量：图标 + 文本 + 关闭按钮。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (!IsOpen)
            {
                return UiSize(0, 0);
            }
            const Int32 primary =
                GuiFontMetrics::MeasureWidth(Text.View(), 1);
            const Int32 secondary =
                GuiFontMetrics::MeasureWidth(Detail.View(), 1);
            const Int32 textWidth = primary > secondary ? primary : secondary;
            const Int32 textHeight =
                GuiFontMetrics::MeasureHeight(1)
                + (Detail.IsEmpty() ? 0 : GuiFontMetrics::MeasureHeight(1) + 2);
            Int32 height = textHeight + 16;
            if (height < 40) { height = 40; }
            return UiSize(textWidth + 16 + 18 + 16 + (ShowClose ? 28 : 0),
                          height);
        }

        /// <summary>渲染色条、图标、文本与关闭按钮。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (!IsOpen || finalRect.Width <= 0 || finalRect.Height <= 0)
            {
                return;
            }
            context.FillRoundedRectangle(finalRect, BackgroundColor,
                                         CornerRadius);
            const Drawing::Color tone = SeverityColor();
            context.FillRectangle(
                UiRect(finalRect.X, finalRect.Y, 4, finalRect.Height), tone);
            const Int32 centerY = finalRect.Y + finalRect.Height / 2;
            const Int32 iconRadius = 9;
            const Int32 iconCenterX = finalRect.X + 4 + 12 + iconRadius;
            context.FillEllipse(
                UiRect(iconCenterX - iconRadius, centerY - iconRadius,
                       iconRadius * 2, iconRadius * 2),
                tone);
            const char* glyph = "i";
            if (Severity == GuiSeverity::Success) { glyph = "v"; }
            if (Severity == GuiSeverity::Warning) { glyph = "!"; }
            if (Severity == GuiSeverity::Error) { glyph = "x"; }
            const Int32 glyphWidth = GuiFontMetrics::MeasureWidth(
                StringView(glyph, 1), 1);
            const Int32 glyphHeight = GuiFontMetrics::MeasureHeight(1);
            context.DrawText(StringView(glyph, 1),
                             iconCenterX - glyphWidth / 2,
                             centerY - glyphHeight / 2,
                             Drawing::Color::White, 1);

            const Int32 textX = iconCenterX + iconRadius + 10;
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            Int32 textY = centerY - textHeight / 2;
            if (!Detail.IsEmpty())
            {
                textY = centerY - textHeight - 1;
            }
            context.DrawText(Text.View(), textX, textY, Foreground, 1);
            if (!Detail.IsEmpty())
            {
                context.DrawText(Detail.View(), textX,
                                 textY + textHeight + 2, DetailColor, 1);
            }
            if (ShowClose)
            {
                const UiRect close = CloseRect();
                const Int32 closeWidth =
                    GuiFontMetrics::MeasureWidth(StringView("x", 1), 1);
                context.DrawText(StringView("x", 1),
                                 close.X + (close.Width - closeWidth) / 2,
                                 close.Y + (close.Height - glyphHeight) / 2,
                                 CloseColor, 1);
            }
        }

        /// <summary>按下：记录关闭按钮按压。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || !IsOpen || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            pressedClose = ShowClose && CloseRect().Contains(args.Position);
            return pressedClose;
        }

        /// <summary>释放：在关闭按钮内完成关闭。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const bool wasPressed = pressedClose;
            pressedClose = false;
            if (wasPressed && args.Button == UiMouseButton::Left &&
                CloseRect().Contains(args.Position))
            {
                Close();
                return true;
            }
            return UiElement::OnMouseReleased(args);
        }

    private:
        /// <summary>关闭按钮是否处于按压。</summary>
        bool pressedClose = false;
        /// <summary>关闭回调。</summary>
        DelegateList<void(InfoBar&)> closeHandlers;

        /// <summary>当前级别颜色。</summary>
        [[nodiscard]] Drawing::Color SeverityColor() const noexcept
        {
            switch (Severity)
            {
            case GuiSeverity::Success: return SuccessColor;
            case GuiSeverity::Warning: return WarningColor;
            case GuiSeverity::Error: return ErrorColor;
            default: return InfoColor;
            }
        }

        /// <summary>关闭按钮命中矩形。</summary>
        [[nodiscard]] UiRect CloseRect() const noexcept
        {
            const Int32 size = 20;
            return UiRect(finalRect.X + finalRect.Width - size - 8,
                          finalRect.Y + (finalRect.Height - size) / 2,
                          size, size);
        }
    };

    /// <summary>面包屑导航。</summary>
    class BreadcrumbBar final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "BreadcrumbBar"; }

        /// <summary>条目文本。</summary>
        std::vector<String> Items;
        /// <summary>当前选中下标（-1 = 无）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>分隔符。</summary>
        String Separator = String(">");
        /// <summary>常规前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>选中前景色。</summary>
        Drawing::Color SelectedForeground = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>悬停前景色。</summary>
        Drawing::Color HoverForeground = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>分隔符颜色。</summary>
        Drawing::Color SeparatorColor = Drawing::Color::FromArgb(0xFF707070u);
        /// <summary>字体缩放。</summary>
        Int32 FontScale = 1;

        /// <summary>别名 <c>SelectToken</c>：等价于声明中的目标类型。</summary>
        using SelectToken = DelegateList<void(BreadcrumbBar&, Int32)>::Token;

        /// <summary>订阅选中变化。</summary>
        /// <param name="handler">回调（控件引用 + 新下标）。</param>
        /// <returns>移除令牌。</returns>
        SelectToken AddSelectHandler(
            const Delegate<void(BreadcrumbBar&, Int32)>& handler)
        {
            return selectHandlers.Add(handler);
        }

        /// <summary>取消选中变化订阅。</summary>
        /// <param name="token">AddSelectHandler 返回的令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveSelectHandler(SelectToken token)
        {
            return selectHandlers.Remove(token);
        }

        /// <summary>追加条目。</summary>
        /// <param name="text">文本。</param>
        void AddItem(const String& text)
        {
            Items.push_back(text);
            if (SelectedIndex < 0)
            {
                SelectedIndex = static_cast<Int32>(Items.size()) - 1;
            }
            InvalidateMeasure();
        }

        /// <summary>清空条目。</summary>
        void Clear()
        {
            Items.clear();
            SelectedIndex = -1;
            InvalidateMeasure();
        }

        /// <summary>设置选中下标并通知（越界钳制）。</summary>
        /// <param name="index">下标。</param>
        void SetSelected(Int32 index)
        {
            if (Items.empty())
            {
                SelectedIndex = -1;
                return;
            }
            Int32 clamped = index;
            if (clamped < 0) { clamped = 0; }
            if (clamped >= static_cast<Int32>(Items.size()))
            {
                clamped = static_cast<Int32>(Items.size()) - 1;
            }
            if (clamped == SelectedIndex)
            {
                return;
            }
            SelectedIndex = clamped;
            (void)selectHandlers.Invoke(*this, SelectedIndex);
        }

        /// <summary>主题强调色（选中条目）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            SelectedForeground = color;
        }

        /// <summary>主题前景色（常规条目）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
            HoverForeground = color;
        }

        /// <summary>测量：条目 + 分隔符宽度。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (Items.empty())
            {
                return UiSize(0, 0);
            }
            Int32 width = 0;
            for (SizeType index = 0; index < Items.size(); ++index)
            {
                width += GuiFontMetrics::MeasureWidth(Items[index].View(), FontScale)
                         + 12;
                if (index + 1 < Items.size())
                {
                    width += GuiFontMetrics::MeasureWidth(Separator.View(), FontScale)
                             + 12;
                }
            }
            return UiSize(width, GuiFontMetrics::MeasureHeight(FontScale) + 8);
        }

        /// <summary>渲染条目、分隔符与选中/悬停下划线。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Items.empty())
            {
                return;
            }
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            const Int32 textY = finalRect.Y + (finalRect.Height - textHeight) / 2;
            Int32 cursorX = finalRect.X;
            for (SizeType index = 0; index < Items.size(); ++index)
            {
                const Int32 textWidth =
                    GuiFontMetrics::MeasureWidth(Items[index].View(), FontScale);
                Drawing::Color color = Foreground;
                if (static_cast<Int32>(index) == SelectedIndex)
                {
                    color = SelectedForeground;
                }
                else if (static_cast<Int32>(index) == hoverIndex)
                {
                    color = HoverForeground;
                }
                context.DrawText(Items[index].View(), cursorX + 6, textY,
                                 color, FontScale);
                if (static_cast<Int32>(index) == SelectedIndex)
                {
                    context.FillRectangle(
                        UiRect(cursorX + 6, textY + textHeight + 1, textWidth, 1),
                        SelectedForeground);
                }
                cursorX += textWidth + 12;
                if (index + 1 < Items.size())
                {
                    context.DrawText(Separator.View(), cursorX + 2, textY,
                                     SeparatorColor, FontScale);
                    cursorX += GuiFontMetrics::MeasureWidth(Separator.View(),
                                                     FontScale) + 12;
                }
            }
        }

        /// <summary>移动：更新悬停条目。</summary>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            hoverIndex = IndexAt(args.Position);
            return UiElement::OnMouseMove(args) || hoverIndex >= 0;
        }

        /// <summary>按下：记录待选条目。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            pressedIndex = IndexAt(args.Position);
            return pressedIndex >= 0;
        }

        /// <summary>释放：同一选区内完成选择。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const Int32 pending = pressedIndex;
            pressedIndex = -1;
            if (pending < 0 || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMouseReleased(args);
            }
            if (IndexAt(args.Position) == pending)
            {
                SetSelected(pending);
                return true;
            }
            return false;
        }

    private:
        /// <summary>悬停下标。</summary>
        Int32 hoverIndex = -1;
        /// <summary>按下下标。</summary>
        Int32 pressedIndex = -1;
        /// <summary>选中回调。</summary>
        DelegateList<void(BreadcrumbBar&, Int32)> selectHandlers;

        /// <summary>把坐标换算成条目下标。</summary>
        [[nodiscard]] Int32 IndexAt(const UiPoint& point) const
        {
            if (Items.empty() || !finalRect.Contains(point))
            {
                return -1;
            }
            Int32 cursorX = finalRect.X;
            const SizeType ItemsSize = Items.size();
            for (SizeType index = 0; index < ItemsSize; ++index)
            {
                const Int32 textWidth =
                    GuiFontMetrics::MeasureWidth(Items[index].View(), FontScale);
                const Int32 cellWidth = textWidth + 12;
                if (point.X >= cursorX && point.X < cursorX + cellWidth)
                {
                    return static_cast<Int32>(index);
                }
                cursorX += cellWidth;
                if (index + 1 < Items.size())
                {
                    cursorX += GuiFontMetrics::MeasureWidth(Separator.View(),
                                                     FontScale) + 12;
                }
            }
            return -1;
        }
    };

    /// <summary>水平工具栏容器。</summary>
    class ToolBar final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ToolBar"; }

        /// <summary>子元素间距。</summary>
        Int32 Spacing = 6;

        /// <summary>构造：默认高度 34、内边距 6。</summary>
        ToolBar()
        {
            DesiredHeight = 34;
            Padding = UiThickness(6);
            CornerRadius = 8;
        }

        /// <summary>测量：宽度求和，高度取最大子元素。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 width = 0;
            Int32 height = 0;
            bool first = true;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                child->Measure(available);
                const UiSize& desired = child->GetDesiredSize();
                width += desired.Width + (first ? 0 : Spacing);
                if (desired.Height > height) { height = desired.Height; }
                first = false;
            }
            return UiSize(width + Padding.Horizontal(),
                          height + Padding.Vertical());
        }

        /// <summary>排列：子元素从左到右、垂直居中。</summary>
        /// <param name="arrangedRect">最终矩形。</param>
        void ArrangeOverride(const UiRect& arrangedRect) override
        {
            const Int32 contentY = arrangedRect.Y + Padding.Top;
            const Int32 contentHeight =
                arrangedRect.Height - Padding.Vertical();
            Int32 cursor = arrangedRect.X + Padding.Left;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                const UiSize& desired = child->GetDesiredSize();
                Int32 height = desired.Height;
                if (height > contentHeight) { height = contentHeight; }
                const Int32 y = contentY + (contentHeight - height) / 2;
                child->Arrange(UiRect(cursor, y, desired.Width, height));
                cursor += desired.Width + Spacing;
            }
        }
    };

    /// <summary>分隔线。</summary>
    class Divider final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Divider"; }

        /// <summary>方向。</summary>
        UiOrientation Orientation = UiOrientation::Horizontal;
        /// <summary>线颜色。</summary>
        Drawing::Color LineColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>线宽。</summary>
        Int32 Thickness = 1;
        /// <summary>居中标签（仅水平方向）。</summary>
        String Label;
        /// <summary>标签颜色。</summary>
        Drawing::Color LabelColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>标签缩放。</summary>
        Int32 FontScale = 1;
        /// <summary>标签两侧留白。</summary>
        Int32 Gap = 8;

        /// <summary>主题表面色（线）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            (void)surface;
            (void)hover;
            LineColor = border;
        }

        /// <summary>主题前景色（标签）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            LabelColor = color;
        }

        /// <summary>测量：水平取标签宽度或默认 40；竖直固定 1×32。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (Orientation == UiOrientation::Vertical)
            {
                return UiSize(Thickness > 0 ? Thickness : 1, 32);
            }
            if (Label.IsEmpty())
            {
                return UiSize(40, Thickness > 0 ? Thickness : 1);
            }
            return UiSize(GuiFontMetrics::MeasureWidth(Label.View(), FontScale)
                              + Gap * 2,
                          GuiFontMetrics::MeasureHeight(FontScale));
        }

        /// <summary>渲染线或带标签的双段线。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 thickness = Thickness > 0 ? Thickness : 1;
            if (Orientation == UiOrientation::Vertical)
            {
                context.FillRectangle(
                    UiRect(finalRect.X, finalRect.Y, thickness,
                           finalRect.Height),
                    LineColor);
                return;
            }
            const Int32 lineY = finalRect.Y + finalRect.Height / 2;
            if (Label.IsEmpty())
            {
                context.FillRectangle(
                    UiRect(finalRect.X, lineY, finalRect.Width, thickness),
                    LineColor);
                return;
            }
            const Int32 textWidth =
                GuiFontMetrics::MeasureWidth(Label.View(), FontScale);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            const Int32 labelX =
                finalRect.X + (finalRect.Width - textWidth) / 2;
            const Int32 leftEnd = labelX - Gap;
            if (leftEnd > finalRect.X)
            {
                context.FillRectangle(
                    UiRect(finalRect.X, lineY, leftEnd - finalRect.X,
                           thickness),
                    LineColor);
            }
            const Int32 rightStart = labelX + textWidth + Gap;
            if (rightStart < finalRect.X + finalRect.Width)
            {
                context.FillRectangle(
                    UiRect(rightStart, lineY,
                           finalRect.X + finalRect.Width - rightStart,
                           thickness),
                    LineColor);
            }
            context.DrawText(Label.View(), labelX,
                             finalRect.Y + (finalRect.Height - textHeight) / 2,
                             LabelColor, FontScale);
        }
    };
}  // namespace ASL::Gui

// 浮层（Toast/ModalDialog）依赖本头的 GuiSeverity；放在末尾保证两个头
// 都能独立包含。
#include "GuiOverlays.h"

#endif  // ASL_GUI_SHELL_H
