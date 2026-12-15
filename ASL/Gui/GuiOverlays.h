#pragma once
#ifndef ASL_GUI_OVERLAYS_H
#define ASL_GUI_OVERLAYS_H

// ============================================================================
//  ASL/Gui/GuiOverlays.h
//  浮层控件：自动消失通知与模态对话框
//
//  背景
//  --------------------------------------------------------------------------
//    * Toast       —— 圆角通知条，左侧级别色条 + 图标，剩余时间由
//                     Advance(dt) 递减，归零自动关闭并通知；
//    * ToastHost   —— 多条通知的堆叠宿主（四角定位、上限、自动移除）；
//    * ModalDialog —— 全区域遮罩 + 居中对话框，标题/正文/确认/取消，
//                     点击按钮返回结果并关闭（Enter 确认 / Esc 取消）。
//  两者都由调用方帧循环驱动，不读取系统时间。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * Toast 关闭后不再绘制；Show 可重新打开并重置剩余时间；
//  * ModalDialog 关闭后只绘制背景（不画遮罩）；点击对话框外不关闭；
//  * 所有坐标基于自身最终矩形，对话框在可用区域内居中并自动收窄；
//  * 禁用状态不处理鼠标输入。
// ============================================================================

#include "Gui.h"

#include <string>
#include <vector>

namespace ASL::Gui
{
    /// <summary>自动消失通知。</summary>
    class Toast final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Toast"; }

        /// <summary>级别。</summary>
        GuiSeverity Severity = GuiSeverity::Info;
        /// <summary>文本。</summary>
        String Message;
        /// <summary>是否显示。</summary>
        bool IsOpen = true;
        /// <summary>是否显示关闭按钮。</summary>
        bool ShowClose = true;
        /// <summary>显示时长（秒）。</summary>
        double Duration = 3.0;
        /// <summary>背景色。</summary>
        Drawing::Color BackgroundColor = Drawing::Color::FromArgb(0xFF252526u);
        /// <summary>文本色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u);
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

        /// <summary>别名 <c>ClosedToken</c>：等价于声明中的目标类型。</summary>
        using ClosedToken = DelegateList<void(Toast&)>::Token;

        /// <summary>订阅关闭。</summary>
        /// <param name="handler">回调。</param>
        /// <returns>移除令牌。</returns>
        ClosedToken AddClosedHandler(const Delegate<void(Toast&)>& handler)
        {
            return closedHandlers.Add(handler);
        }

        /// <summary>取消关闭订阅。</summary>
        /// <param name="token">AddClosedHandler 返回的令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveClosedHandler(ClosedToken token)
        {
            return closedHandlers.Remove(token);
        }

        /// <summary>重新显示并重置剩余时间。</summary>
        /// <param name="message">文本。</param>
        /// <param name="seconds">显示时长（秒，负值按 0）。</param>
        void Show(const String& message, double seconds)
        {
            Message = message;
            Duration = seconds > 0.0 ? seconds : 0.0;
            remaining = Duration;
            IsOpen = true;
            InvalidateMeasure();
        }

        /// <summary>立即关闭并通知。</summary>
        void Close()
        {
            if (!IsOpen)
            {
                return;
            }
            IsOpen = false;
            InvalidateMeasure();
            (void)closedHandlers.Invoke(*this);
        }

        /// <summary>剩余时间（秒）。</summary>
        [[nodiscard]] double Remaining() const noexcept { return remaining; }

        /// <summary>推进倒计时。</summary>
        /// <param name="deltaSeconds">增量（秒，负值忽略）。</param>
        void Advance(double deltaSeconds)
        {
            if (!IsOpen || deltaSeconds <= 0.0)
            {
                return;
            }
            remaining -= deltaSeconds;
            if (remaining <= 0.0)
            {
                remaining = 0.0;
                Close();
            }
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

        /// <summary>主题前景色（文本）。</summary>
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
            const Int32 textWidth =
                GuiFontMetrics::MeasureWidth(Message.View(), 1);
            return UiSize(textWidth + 38 + 12 + (ShowClose ? 26 : 0), 44);
        }

        /// <summary>渲染通知条。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (!IsOpen || finalRect.Width <= 0 || finalRect.Height <= 0)
            {
                return;
            }
            context.FillRoundedRectangle(finalRect, BackgroundColor,
                                         CornerRadius > 0 ? CornerRadius : 10);
            const Drawing::Color tone = SeverityColor();
            context.FillRectangle(
                UiRect(finalRect.X, finalRect.Y, 4, finalRect.Height), tone);
            const Int32 centerY = finalRect.Y + finalRect.Height / 2;
            const Int32 iconRadius = 8;
            const Int32 iconCenterX = finalRect.X + 4 + 10 + iconRadius;
            context.FillEllipse(
                UiRect(iconCenterX - iconRadius, centerY - iconRadius,
                       iconRadius * 2, iconRadius * 2),
                tone);
            const char* glyph = "i";
            if (Severity == GuiSeverity::Success) { glyph = "v"; }
            if (Severity == GuiSeverity::Warning) { glyph = "!"; }
            if (Severity == GuiSeverity::Error) { glyph = "x"; }
            const StringView glyphView(glyph, 1);
            const Int32 glyphWidth = GuiFontMetrics::MeasureWidth(glyphView, 1);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            context.DrawText(glyphView, iconCenterX - glyphWidth / 2,
                             centerY - textHeight / 2,
                             Drawing::Color::White, 1);
            context.DrawText(Message.View(), iconCenterX + iconRadius + 10,
                             centerY - textHeight / 2, Foreground, 1);
            if (ShowClose)
            {
                const UiRect close = CloseRect();
                const StringView closeView("x", 1);
                const Int32 closeWidth = GuiFontMetrics::MeasureWidth(closeView, 1);
                context.DrawText(closeView,
                                 close.X + (close.Width - closeWidth) / 2,
                                 close.Y + (close.Height - textHeight) / 2,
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
        /// <summary>剩余秒数。</summary>
        double remaining = 3.0;
        /// <summary>关闭按钮按压。</summary>
        bool pressedClose = false;
        /// <summary>关闭回调。</summary>
        DelegateList<void(Toast&)> closedHandlers;

        /// <summary>级别颜色。</summary>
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

        /// <summary>关闭按钮矩形。</summary>
        [[nodiscard]] UiRect CloseRect() const noexcept
        {
            const Int32 size = 18;
            return UiRect(finalRect.X + finalRect.Width - size - 6,
                          finalRect.Y + (finalRect.Height - size) / 2,
                          size, size);
        }
    };

    /// <summary>模态对话框。</summary>
    class ModalDialog final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ModalDialog"; }

        /// <summary>标题。</summary>
        String Title;
        /// <summary>正文。</summary>
        String Message;
        /// <summary>确认按钮文本。</summary>
        String ConfirmText = String("OK");
        /// <summary>取消按钮文本。</summary>
        String CancelText = String("Cancel");
        /// <summary>是否显示取消按钮。</summary>
        bool ShowCancel = true;
        /// <summary>是否打开。</summary>
        bool IsOpen = false;
        /// <summary>遮罩颜色。</summary>
        Drawing::Color ScrimColor = Drawing::Color::FromArgb(0x99000000u);
        /// <summary>对话框背景。</summary>
        Drawing::Color BackgroundColor = Drawing::Color::FromArgb(0xFF252526u);
        /// <summary>标题颜色。</summary>
        Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>正文颜色。</summary>
        Drawing::Color MessageColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>确认按钮颜色。</summary>
        Drawing::Color ConfirmColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>取消按钮边框。</summary>
        Drawing::Color CancelBorder = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>按钮文本色。</summary>
        Drawing::Color ButtonTextColor = Drawing::Color::White;
        /// <summary>圆角。</summary>
        Int32 CornerRadius = 12;

        /// <summary>别名 <c>ResultToken</c>：等价于声明中的目标类型。</summary>
        using ResultToken = DelegateList<void(ModalDialog&, bool)>::Token;

        /// <summary>订阅结果（true = 确认，false = 取消）。</summary>
        /// <param name="handler">回调。</param>
        /// <returns>移除令牌。</returns>
        ResultToken AddResultHandler(
            const Delegate<void(ModalDialog&, bool)>& handler)
        {
            return resultHandlers.Add(handler);
        }

        /// <summary>取消结果订阅。</summary>
        /// <param name="token">AddResultHandler 返回的令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveResultHandler(ResultToken token)
        {
            return resultHandlers.Remove(token);
        }

        /// <summary>打开对话框。</summary>
        void Open()
        {
            IsOpen = true;
            InvalidateMeasure();
        }

        /// <summary>关闭对话框并通知结果。</summary>
        /// <param name="confirmed">是否确认。</param>
        void Close(bool confirmed)
        {
            if (!IsOpen)
            {
                return;
            }
            IsOpen = false;
            InvalidateMeasure();
            (void)resultHandlers.Invoke(*this, confirmed);
        }

        /// <summary>主题强调色（确认按钮）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            ConfirmColor = color;
        }

        /// <summary>主题表面色（对话框背景/取消边框）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            (void)hover;
            BackgroundColor = surface;
            CancelBorder = border;
        }

        /// <summary>主题前景色（标题）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            TitleColor = color;
        }

        /// <summary>测量：打开时固定 320×180，关闭时为 0。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (!IsOpen)
            {
                return UiSize(0, 0);
            }
            return UiSize(320, 180);
        }

        /// <summary>渲染遮罩与居中对话框。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (!IsOpen || finalRect.Width <= 0 || finalRect.Height <= 0)
            {
                return;
            }
            context.FillRectangle(finalRect, ScrimColor);
            const UiRect dialog = DialogRect();
            context.FillRoundedRectangle(dialog, BackgroundColor,
                                         CornerRadius);
            const Int32 contentX = dialog.X + 16;
            const Int32 contentY = dialog.Y + 16;
            context.DrawText(Title.View(), contentX, contentY, TitleColor, 2);
            const Int32 titleHeight = GuiFontMetrics::MeasureHeight(2);
            context.DrawText(Message.View(), contentX,
                             contentY + titleHeight + 10, MessageColor, 1);
            DrawButton(context, ConfirmRect(), ConfirmText, ConfirmColor,
                       ButtonTextColor, false);
            if (ShowCancel)
            {
                DrawButton(context, CancelRect(), CancelText, CancelBorder,
                           ButtonTextColor, true);
            }
        }

        /// <summary>可聚焦：打开后可用 Enter/Esc 返回结果。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>键盘：Enter 确认，Esc 取消（无取消按钮时按取消结果关闭）。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsOpen) { return UiElement::OnKeyPressed(args); }
            if (args.Key == UiKey::Enter)
            {
                Close(true);
                return true;
            }
            if (args.Key == UiKey::Escape)
            {
                Close(false);
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>按下：记录按钮按压。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || !IsOpen || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            if (!DialogRect().Contains(args.Position))
            {
                return false;
            }
            pressedButton = 0;
            if (ConfirmRect().Contains(args.Position)) { pressedButton = 1; }
            else if (ShowCancel && CancelRect().Contains(args.Position))
            {
                pressedButton = 2;
            }
            return true;
        }

        /// <summary>释放：点击同一按钮时返回结果并关闭。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const Int32 pending = pressedButton;
            pressedButton = 0;
            if (!IsOpen || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMouseReleased(args);
            }
            if (pending == 1 && ConfirmRect().Contains(args.Position))
            {
                Close(true);
                return true;
            }
            if (pending == 2 && ShowCancel &&
                CancelRect().Contains(args.Position))
            {
                Close(false);
                return true;
            }
            return pending != 0;
        }

    private:
        /// <summary>按下的按钮（0 无 / 1 确认 / 2 取消）。</summary>
        Int32 pressedButton = 0;
        /// <summary>结果回调。</summary>
        DelegateList<void(ModalDialog&, bool)> resultHandlers;

        /// <summary>对话框矩形（居中并收窄）。</summary>
        [[nodiscard]] UiRect DialogRect() const noexcept
        {
            Int32 width = 320;
            Int32 height = 180;
            if (width > finalRect.Width - 20)
            {
                width = finalRect.Width - 20;
            }
            if (height > finalRect.Height - 20)
            {
                height = finalRect.Height - 20;
            }
            if (width < 80) { width = 80; }
            if (height < 80) { height = 80; }
            return UiRect(finalRect.X + (finalRect.Width - width) / 2,
                          finalRect.Y + (finalRect.Height - height) / 2,
                          width, height);
        }

        /// <summary>确认按钮矩形。</summary>
        [[nodiscard]] UiRect ConfirmRect() const noexcept
        {
            const UiRect dialog = DialogRect();
            const Int32 width = 72;
            const Int32 height = 28;
            const Int32 y = dialog.Y + dialog.Height - 16 - height;
            Int32 x = dialog.X + dialog.Width - 16 - width;
            if (ShowCancel)
            {
                x -= width + 8;
            }
            return UiRect(x, y, width, height);
        }

        /// <summary>取消按钮矩形。</summary>
        [[nodiscard]] UiRect CancelRect() const noexcept
        {
            const UiRect dialog = DialogRect();
            const Int32 width = 72;
            const Int32 height = 28;
            return UiRect(dialog.X + dialog.Width - 16 - width,
                          dialog.Y + dialog.Height - 16 - height, width,
                          height);
        }

        /// <summary>绘制按钮。</summary>
        void DrawButton(RenderContext& context, const UiRect& rect,
                        const String& text, const Drawing::Color& fill,
                        const Drawing::Color& textColor, bool outline) const
        {
            if (outline)
            {
                context.DrawRoundedRectangleOutline(rect, fill, 6, 1);
            }
            else
            {
                context.FillRoundedRectangle(rect, fill, 6);
            }
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(text.View(), 1);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            context.DrawText(text.View(), rect.X + (rect.Width - textWidth) / 2,
                             rect.Y + (rect.Height - textHeight) / 2,
                             textColor, 1);
        }
    };

    // ========================================================================
    //  ToastHost —— 通知堆叠宿主
    // ========================================================================

    /// <summary>通知宿主：按四角堆叠多条 Toast，自动移除到期通知并路由鼠标。</summary>
    class ToastHost final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ToastHost"; }

        /// <summary>堆叠方位。</summary>
        enum class PlacementMode : UInt8
        {
            /// <summary>右上。</summary>
            TopRight,
            /// <summary>左上。</summary>
            TopLeft,
            /// <summary>右下。</summary>
            BottomRight,
            /// <summary>左下。</summary>
            BottomLeft
        };
        /// <summary>堆叠方位（默认右上）。</summary>
        PlacementMode Placement = PlacementMode::TopRight;
        /// <summary>通知间距。</summary>
        Int32 Spacing = 8;
        /// <summary>与宿主边缘的留白。</summary>
        Int32 EdgeMargin = 12;
        /// <summary>同时保留的最大通知数（超出时删除最旧的）。</summary>
        SizeType MaxToasts = 5;

        /// <summary>构造：浮层可溢出自身矩形。</summary>
        ToastHost() { ClipToBounds = false; }

        /// <summary>析构：释放全部通知。</summary>
        ~ToastHost() override { Clear(); }

        /// <summary>构造 <c>ToastHost</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ToastHost&amp;</c>。</param>
        ToastHost(const ToastHost&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ToastHost&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ToastHost& operator=(const ToastHost&) = delete;

        /// <summary>创建并显示一条通知。</summary>
        /// <param name="message">文本。</param>
        /// <param name="severity">级别。</param>
        /// <param name="seconds">显示时长（秒）。</param>
        /// <returns>新建通知（所有权归宿主）。</returns>
        Toast* Show(const String& message, GuiSeverity severity = GuiSeverity::Info,
                    double seconds = 3.0)
        {
            auto* toast = new Toast();
            toast->Severity = severity;
            toast->Show(message, seconds);
            Add(toast);
            return toast;
        }

        /// <summary>接管一条通知（所有权移交宿主）。</summary>
        /// <param name="toast">通知；为空时忽略。</param>
        void Add(Toast* toast)
        {
            if (toast == nullptr) { return; }
            toasts.push_back(toast);
            while (MaxToasts > 0 && toasts.size() > MaxToasts)
            {
                delete toasts.front();
                toasts.erase(toasts.begin());
            }
            InvalidateMeasure();
        }

        /// <summary>推进全部通知倒计时并移除已关闭项。</summary>
        /// <param name="deltaSeconds">增量（秒）。</param>
        void Advance(double deltaSeconds)
        {
            if (deltaSeconds <= 0.0) { return; }
            for (SizeType index = 0; index < toasts.size();)
            {
                Toast* toast = toasts[index];
                toast->Advance(deltaSeconds);
                if (!toast->IsOpen)
                {
                    delete toast;
                    toasts.erase(toasts.begin() + static_cast<std::ptrdiff_t>(index));
                }
                else
                {
                    ++index;
                }
            }
            InvalidateMeasure();
        }

        /// <summary>释放全部通知。</summary>
        void Clear()
        {
            for (Toast* toast : toasts)
            {
                delete toast;
            }
            toasts.clear();
            InvalidateMeasure();
        }

        /// <summary>当前通知数量。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return toasts.size(); }

        /// <summary>按下标取通知。</summary>
        /// <param name="index">下标。</param>
        /// <returns>通知指针；越界返回 nullptr。</returns>
        [[nodiscard]] Toast* At(SizeType index) const
        {
            return index < toasts.size() ? toasts[index] : nullptr;
        }

        /// <summary>测量：宽度取最宽通知，高度为全部通知之和。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            if (toasts.empty()) { return UiSize(0, 0); }
            Int32 width = 0;
            Int32 height = 0;
            for (Toast* toast : toasts)
            {
                toast->Measure(UiSize(available.Width, available.Height));
                const UiSize& size = toast->GetDesiredSize();
                if (size.Width > width) { width = size.Width; }
                height += size.Height;
            }
            height += Spacing * static_cast<Int32>(toasts.size() - 1);
            return UiSize(width, height);
        }

        /// <summary>排列：按方位逐条堆叠。</summary>
        /// <param name="rect">本控件矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            if (toasts.empty()) { return; }
            Int32 totalHeight = 0;
            for (Toast* toast : toasts)
            {
                totalHeight += toast->GetDesiredSize().Height;
            }
            totalHeight += Spacing * static_cast<Int32>(toasts.size() - 1);
            const bool bottom = Placement == PlacementMode::BottomRight ||
                                Placement == PlacementMode::BottomLeft;
            const bool right = Placement == PlacementMode::TopRight ||
                               Placement == PlacementMode::BottomRight;
            Int32 cursor = bottom ? (rect.Y + rect.Height - EdgeMargin - totalHeight)
                                  : (rect.Y + EdgeMargin);
            for (Toast* toast : toasts)
            {
                const UiSize size = toast->GetDesiredSize();
                const Int32 x = right ? (rect.X + rect.Width - EdgeMargin - size.Width)
                                      : (rect.X + EdgeMargin);
                toast->Arrange(UiRect(x, cursor, size.Width, size.Height));
                cursor += size.Height + Spacing;
            }
        }

        /// <summary>渲染全部通知。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            for (Toast* toast : toasts)
            {
                toast->RenderSelfAndChildren(context);
            }
        }

        /// <summary>命中测试：通知优先于宿主自身。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中的通知或宿主。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            for (SizeType index = toasts.size(); index > 0; --index)
            {
                if (toasts[index - 1]->GetFinalRect().Contains(point))
                {
                    return toasts[index - 1];
                }
            }
            return UiElement::HitTest(point);
        }

    private:
        /// <summary>通知（裸指针，本控件拥有所有权）。</summary>
        std::vector<Toast*> toasts;
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_OVERLAYS_H
