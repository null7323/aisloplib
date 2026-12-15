#pragma once

// ============================================================================
//  ASL/Gui/GuiWindowFrame.h
//  窗口外壳：标题栏 + 最小化/最大化/关闭按钮 + 拖动 + 内容区
//
//  与 WPF 的关系
//  --------------------------------------------------------------------------
//  WPF 的 WindowChrome 把非客户区交给系统或自绘模板；本库没有窗口管理器，
//  所以这里提供一个**画在表面内**的窗口外壳（用于多窗口面板、模态卡片、
//  停靠布局里的「浮窗」）。真正的 OS 窗口见 GuiHardwareWindow。
//
//  行为
//  --------------------------------------------------------------------------
//  * 标题栏高度可配；标题过长时尾部省略；
//  * 点击关闭：隐藏自身并触发 Closed；
//  * 点击最大化：在「原始尺寸」与「父区域」之间切换（IsMaximized）；
//  * 标题栏拖动：改变自身 finalRect（父布局下次重排会复位，文档里说明）。
// ============================================================================

#include "Gui.h"

#include "../Core/Types.h"
#include "../String.h"

#include <functional>

namespace ASL::Gui
{
    /// <summary>窗口外壳控件。</summary>
    class WindowFrame : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "WindowFrame"; }

        /// <summary>标题。</summary>
        String Title = String("Window");
        /// <summary>标题栏高度。</summary>
        Int32 TitleBarHeight = 30;
        /// <summary>按钮宽度。</summary>
        Int32 ButtonWidth = 32;
        /// <summary>是否显示最小化按钮。</summary>
        bool ShowMinimizeButton = true;
        /// <summary>是否显示最大化按钮。</summary>
        bool ShowMaximizeButton = true;
        /// <summary>是否显示关闭按钮。</summary>
        bool ShowCloseButton = true;
        /// <summary>标题栏背景。</summary>
        Drawing::Color TitleBarBackground = Drawing::Color::FromArgb(0xFF2D2D30u);
        /// <summary>标题文字色。</summary>
        Drawing::Color TitleBarForeground = Drawing::Color::FromArgb(0xFFF0F0F0u);
        /// <summary>按钮悬停背景。</summary>
        Drawing::Color ButtonHoverBackground = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>关闭按钮悬停背景。</summary>
        Drawing::Color CloseHoverBackground = Drawing::Color::FromArgb(0xFFC42B1Cu);
        /// <summary>边框色。</summary>
        Drawing::Color FrameBorder = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>关闭回调。</summary>
        std::function<void(WindowFrame&)> Closed;
        /// <summary>最大化状态变化回调。</summary>
        std::function<void(WindowFrame&, bool)> MaximizedChanged;

        /// <summary>是否已最大化。</summary>
        [[nodiscard]] bool IsMaximized() const noexcept { return maximized; }

        /// <summary>设置内容（接管所有权，替换旧内容）。</summary>
        /// <param name="content">内容元素。</param>
        void SetContent(UiElement* content)
        {
            contentSlot.Reset(content);
            InvalidateMeasure();
        }

        /// <summary>当前内容。</summary>
        [[nodiscard]] UiElement* Content() const noexcept { return contentSlot.Get(); }

        /// <summary>关闭窗口（隐藏 + 回调）。</summary>
        void Close()
        {
            Visibility = UiVisibility::Collapsed;
            if (Closed) { Closed(*this); }
        }

        /// <summary>切换最大化。</summary>
        void ToggleMaximize()
        {
            maximized = !maximized;
            if (maximized)
            {
                restoreRect = UiRect(finalRect.X, finalRect.Y, finalRect.Width, finalRect.Height);
                int parentWidth = finalRect.Width;
                int parentHeight = finalRect.Height;
                if (GetParent() != nullptr)
                {
                    parentWidth = GetParent()->GetFinalRect().Width;
                    parentHeight = GetParent()->GetFinalRect().Height;
                }
                finalRect = UiRect(0, 0, parentWidth, parentHeight);
            }
            else
            {
                finalRect = restoreRect;
            }
            ArrangeContent();
            if (MaximizedChanged) { MaximizedChanged(*this, maximized); }
        }

        /// <summary>测量：标题栏 + 内容。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 contentWidth = 160;
            Int32 contentHeight = 100;
            if (contentSlot.Get() != nullptr)
            {
                contentSlot.Get()->Measure(available);
                const UiSize& contentSize = contentSlot.Get()->GetDesiredSize();
                contentWidth = contentSize.Width;
                contentHeight = contentSize.Height;
            }
            return UiSize(contentWidth, contentHeight + TitleBarHeight);
        }

        /// <summary>排列：内容放在标题栏之下。</summary>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            (void)finalRect;
            ArrangeContent();
        }

        /// <summary>渲染：边框 + 标题栏 + 按钮 + 内容。</summary>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            if (Visibility != UiVisibility::Visible) { return; }
            if (finalRect.Width <= 0 || finalRect.Height <= 0) { return; }
            if (Background.A != 0) { context.FillRectangle(finalRect, Background); }
            if (FrameBorder.A != 0) { context.DrawRectangleOutline(finalRect, FrameBorder); }

            const UiRect bar(finalRect.X, finalRect.Y, finalRect.Width, TitleBarHeight);
            context.FillRectangle(bar, TitleBarBackground);

            // 标题（右侧留出按钮区）
            const Int32 buttonsWidth = ButtonAreaWidth();
            const Int32 titleWidth = finalRect.Width - buttonsWidth - 12;
            if (titleWidth > 0)
            {
                String text = Title;
                if (GuiFontMetrics::MeasureWidth(text.View()) > titleWidth)
                {
                    while (!text.IsEmpty() &&
                           GuiFontMetrics::MeasureWidth(text.View()) + GuiFont::Advance > titleWidth)
                    {
                        text.Resize(text.Length() - 1);
                    }
                    text.Append(StringView("..."));
                }
                const Int32 textY = bar.Y + (TitleBarHeight - GuiFontMetrics::GlyphHeight()) / 2;
                context.DrawText(text.View(), bar.X + 8, textY, TitleBarForeground);
            }

            // 按钮
            Int32 buttonX = finalRect.X + finalRect.Width - buttonsWidth;
            if (ShowMinimizeButton)
            {
                DrawButtonBackground(context, buttonX, hoveredButton == ButtonKind::Minimize,
                                     ButtonHoverBackground);
                const Int32 centerX = buttonX + ButtonWidth / 2;
                const Int32 centerY = bar.Y + TitleBarHeight / 2;
                context.FillRectangle(UiRect(centerX - 5, centerY, 10, 1), TitleBarForeground);
                buttonX += ButtonWidth;
            }
            if (ShowMaximizeButton)
            {
                DrawButtonBackground(context, buttonX, hoveredButton == ButtonKind::Maximize,
                                     ButtonHoverBackground);
                const Int32 centerX = buttonX + ButtonWidth / 2;
                const Int32 centerY = bar.Y + TitleBarHeight / 2;
                if (maximized)
                {
                    context.DrawRectangleOutline(UiRect(centerX - 5, centerY - 4, 8, 7), TitleBarForeground);
                    context.DrawRectangleOutline(UiRect(centerX - 3, centerY - 6, 8, 7), TitleBarForeground);
                }
                else
                {
                    context.DrawRectangleOutline(UiRect(centerX - 5, centerY - 4, 10, 8), TitleBarForeground);
                }
                buttonX += ButtonWidth;
            }
            if (ShowCloseButton)
            {
                DrawButtonBackground(context, buttonX, hoveredButton == ButtonKind::Close,
                                     CloseHoverBackground);
                const Int32 centerX = buttonX + ButtonWidth / 2;
                const Int32 centerY = bar.Y + TitleBarHeight / 2;
                context.DrawLine(centerX - 4, centerY - 4, centerX + 4, centerY + 4, TitleBarForeground);
                context.DrawLine(centerX + 4, centerY - 4, centerX - 4, centerY + 4, TitleBarForeground);
            }

            if (contentSlot.Get() != nullptr)
            {
                contentSlot.Get()->RenderSelfAndChildren(context);
            }
        }

        /// <summary>鼠标按下：按钮 / 标题栏拖动。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            const ButtonKind kind = ButtonAt(args.Position.X, args.Position.Y);
            if (kind != ButtonKind::None)
            {
                pressedButton = kind;
                return true;
            }
            if (IsInTitleBar(args.Position))
            {
                dragging = true;
                dragStart = args.Position;
                dragOriginX = finalRect.X;
                dragOriginY = finalRect.Y;
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>鼠标移动：拖动窗口或更新按钮悬停。</summary>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            if (dragging)
            {
                finalRect.X = dragOriginX + (args.Position.X - dragStart.X);
                finalRect.Y = dragOriginY + (args.Position.Y - dragStart.Y);
                ArrangeContent();
                return true;
            }
            const ButtonKind hover = ButtonAt(args.Position.X, args.Position.Y);
            if (hover != hoveredButton)
            {
                hoveredButton = hover;
                return true;
            }
            return UiElement::OnMouseMove(args);
        }

        /// <summary>鼠标释放：触发按钮动作。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            dragging = false;
            const ButtonKind kind = ButtonAt(args.Position.X, args.Position.Y);
            const ButtonKind pressed = pressedButton;
            pressedButton = ButtonKind::None;
            if (kind == ButtonKind::None || kind != pressed) { return false; }
            switch (kind)
            {
            case ButtonKind::Close: Close(); break;
            case ButtonKind::Maximize: ToggleMaximize(); break;
            case ButtonKind::Minimize:
                // 最小化在表面内没有「任务栏」，折叠内容只留标题栏
                collapsedContent = !collapsedContent;
                finalRect.Height = collapsedContent ? TitleBarHeight : restoreHeight();
                ArrangeContent();
                break;
            default: break;
            }
            return true;
        }

    private:
        /// <summary>标题栏上的按钮种类。</summary>
        enum class ButtonKind : UInt8
        {
            /// <summary>枚举值 <c>None</c>。</summary>
            None,
            /// <summary>枚举值 <c>Minimize</c>。</summary>
            Minimize,
            /// <summary>枚举值 <c>Maximize</c>。</summary>
            Maximize,
            /// <summary>枚举值 <c>Close</c>。</summary>
            Close
        };

        /// <summary>按钮区总宽。</summary>
        [[nodiscard]] Int32 ButtonAreaWidth() const noexcept
        {
            Int32 width = 0;
            if (ShowMinimizeButton) { width += ButtonWidth; }
            if (ShowMaximizeButton) { width += ButtonWidth; }
            if (ShowCloseButton) { width += ButtonWidth; }
            return width;
        }

        /// <summary>是否点在标题栏（且不在按钮上）。</summary>
        [[nodiscard]] bool IsInTitleBar(const UiPoint& point) const noexcept
        {
            return point.X >= finalRect.X && point.X < finalRect.X + finalRect.Width &&
                   point.Y >= finalRect.Y && point.Y < finalRect.Y + TitleBarHeight;
        }

        /// <summary>点在哪个按钮上。</summary>
        [[nodiscard]] ButtonKind ButtonAt(Int32 x, Int32 y) const noexcept
        {
            if (!IsInTitleBar(UiPoint(x, y))) { return ButtonKind::None; }
            Int32 buttonX = finalRect.X + finalRect.Width - ButtonAreaWidth();
            if (ShowMinimizeButton)
            {
                if (x >= buttonX && x < buttonX + ButtonWidth) { return ButtonKind::Minimize; }
                buttonX += ButtonWidth;
            }
            if (ShowMaximizeButton)
            {
                if (x >= buttonX && x < buttonX + ButtonWidth) { return ButtonKind::Maximize; }
                buttonX += ButtonWidth;
            }
            if (ShowCloseButton && x >= buttonX && x < buttonX + ButtonWidth)
            {
                return ButtonKind::Close;
            }
            return ButtonKind::None;
        }

        /// <summary>按钮底色（悬停时用高亮色）。</summary>
        void DrawButtonBackground(RenderContext& context, Int32 x, bool hover,
                                 const Drawing::Color& hoverColor) const
        {
            if (!hover) { return; }
            context.FillRectangle(UiRect(x, finalRect.Y, ButtonWidth, TitleBarHeight), hoverColor);
        }

        /// <summary>排列内容区。</summary>
        void ArrangeContent()
        {
            if (contentSlot.Get() == nullptr) { return; }
            contentSlot.Get()->Arrange(UiRect(finalRect.X, finalRect.Y + TitleBarHeight,
                                              finalRect.Width,
                                              finalRect.Height - TitleBarHeight));
        }

        /// <summary>展开后的高度（最小化前的值）。</summary>
        [[nodiscard]] Int32 restoreHeight() const noexcept
        {
            return restoreRect.Height > 0 ? restoreRect.Height : finalRect.Height;
        }

        Memory::UniquePointer<UiElement> contentSlot;
        UiPoint dragStart;
        Int32 dragOriginX = 0;
        Int32 dragOriginY = 0;
        UiRect restoreRect;
        ButtonKind pressedButton = ButtonKind::None;
        ButtonKind hoveredButton = ButtonKind::None;
        bool dragging = false;
        bool maximized = false;
        bool collapsedContent = false;
    };
}  // namespace ASL::Gui
