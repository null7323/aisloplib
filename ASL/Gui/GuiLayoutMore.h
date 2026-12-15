#pragma once
#ifndef ASL_GUI_LAYOUT_MORE_H
#define ASL_GUI_LAYOUT_MORE_H

// ============================================================================
//  ASL/Gui/GuiLayoutMore.h
//  进阶布局容器：叠放、比例约束与百分比定位
//
//  背景
//  --------------------------------------------------------------------------
//  Gui.h / GuiControls.h / GuiContainers.h 已提供 StackPanel、Grid、Canvas、
//  DockPanel、WrapPanel 与 UniformGrid。本头补齐另外三种常见排版能力：
//    * OverlayPanel      —— 子元素叠放在同一内容区，按对齐方式摆放，
//                           最后一个子元素绘制在最上层（对话框、徽标角标）；
//    * AspectRatioPanel  —— 单子元素按固定宽高比缩放并居中（视频画面、
//                           封面图、缩略图网格）；
//    * PercentPanel      —— 每个子元素用 0..1 的比例矩形定位，
//                           适合随窗口缩放的仪表盘。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 比例值自动钳制到 0..1；宽高为 0 的槽位只排列零尺寸矩形；
//  * 叠放容器的期望尺寸为子元素期望尺寸的最大值，不含自身 Margin；
//  * 比例容器无子元素时使用 16:9 的默认期望尺寸；
//  * 所有容器沿用整数像素坐标，余数留在右侧/下方，不做亚像素插值。
// ============================================================================

#include "Gui.h"

#include <cmath>
#include <vector>

namespace ASL::Gui
{
    /// <summary>叠放面板：所有子元素共享同一内容区的对齐布局。</summary>
    class OverlayPanel final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "OverlayPanel"; }

        /// <summary>测量：取所有可见子元素期望尺寸的最大值。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 width = 0;
            Int32 height = 0;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                child->Measure(available);
                const UiSize& desired = child->GetDesiredSize();
                if (desired.Width > width) { width = desired.Width; }
                if (desired.Height > height) { height = desired.Height; }
            }
            return UiSize(width, height);
        }

        /// <summary>排列：每个子元素都放在内容区内，按自身对齐方式定位。</summary>
        /// <param name="arrangedRect">最终矩形。</param>
        void ArrangeOverride(const UiRect& arrangedRect) override
        {
            const Int32 contentX = arrangedRect.X + Padding.Left;
            const Int32 contentY = arrangedRect.Y + Padding.Top;
            Int32 contentWidth = arrangedRect.Width - Padding.Horizontal();
            Int32 contentHeight = arrangedRect.Height - Padding.Vertical();
            if (contentWidth < 0) { contentWidth = 0; }
            if (contentHeight < 0) { contentHeight = 0; }
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    child->Arrange(UiRect(contentX, contentY, 0, 0));
                    continue;
                }
                const UiSize& desired = child->GetDesiredSize();
                Int32 width = (child->HorizontalAlignment ==
                               UiHorizontalAlignment::Stretch)
                                  ? contentWidth
                                  : desired.Width;
                Int32 height = (child->VerticalAlignment ==
                                UiVerticalAlignment::Stretch)
                                   ? contentHeight
                                   : desired.Height;
                if (width > contentWidth) { width = contentWidth; }
                if (height > contentHeight) { height = contentHeight; }
                Int32 x = contentX;
                if (child->HorizontalAlignment == UiHorizontalAlignment::Center)
                {
                    x = contentX + (contentWidth - width) / 2;
                }
                else if (child->HorizontalAlignment == UiHorizontalAlignment::Right)
                {
                    x = contentX + contentWidth - width;
                }
                Int32 y = contentY;
                if (child->VerticalAlignment == UiVerticalAlignment::Center)
                {
                    y = contentY + (contentHeight - height) / 2;
                }
                else if (child->VerticalAlignment == UiVerticalAlignment::Bottom)
                {
                    y = contentY + contentHeight - height;
                }
                child->Arrange(UiRect(x, y, width, height));
            }
        }
    };

    /// <summary>比例约束面板：把子元素放进固定宽高比的内容框并居中。</summary>
    class AspectRatioPanel final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "AspectRatioPanel"; }

        /// <summary>宽高比（宽除以高，必须为正；否则回退 16:9）。</summary>
        double AspectRatio = 16.0 / 9.0;

        /// <summary>构造：默认 320×180。</summary>
        AspectRatioPanel()
        {
            DesiredWidth = 320;
            DesiredHeight = 180;
        }

        /// <summary>测量：子元素期望尺寸按比例约束，同时不超出可用空间。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const double ratio = Ratio();
            Int32 width = 320;
            Int32 height = 180;
            if (children.Count() > 0)
            {
                children[0]->Measure(available);
                const UiSize& desired = children[0]->GetDesiredSize();
                if (desired.Width > 0 && desired.Height > 0)
                {
                    width = desired.Width;
                    height = desired.Height;
                }
            }
            FitToRatio(width, height, ratio);
            FitInside(width, height, available);
            return UiSize(width, height);
        }

        /// <summary>排列：内容区内按比例取最大矩形，居中后排列全部子元素。</summary>
        /// <param name="arrangedRect">最终矩形。</param>
        void ArrangeOverride(const UiRect& arrangedRect) override
        {
            Int32 contentWidth = arrangedRect.Width - Padding.Horizontal();
            Int32 contentHeight = arrangedRect.Height - Padding.Vertical();
            if (contentWidth < 0) { contentWidth = 0; }
            if (contentHeight < 0) { contentHeight = 0; }
            Int32 width = contentWidth;
            Int32 height = contentHeight;
            FitToRatio(width, height, Ratio());
            if (width > contentWidth) { width = contentWidth; }
            if (height > contentHeight) { height = contentHeight; }
            const Int32 x = arrangedRect.X + Padding.Left + (contentWidth - width) / 2;
            const Int32 y = arrangedRect.Y + Padding.Top + (contentHeight - height) / 2;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    child->Arrange(UiRect(x, y, 0, 0));
                    continue;
                }
                child->Arrange(UiRect(x, y, width, height));
            }
        }

    private:
        /// <summary>有效比例（非法值回退 16:9）。</summary>
        [[nodiscard]] double Ratio() const noexcept
        {
            return (AspectRatio > 0.0 && std::isfinite(AspectRatio))
                       ? AspectRatio
                       : (16.0 / 9.0);
        }

        /// <summary>把宽高调整为恰好满足比例（以较大偏差的一边为准）。</summary>
        static void FitToRatio(Int32& width, Int32& height, double ratio) noexcept
        {
            if (width <= 0 || height <= 0)
            {
                width = 320;
                height = static_cast<Int32>(320.0 / ratio + 0.5);
                if (height < 1) { height = 1; }
                return;
            }
            const double current = static_cast<double>(width) / height;
            if (current > ratio)
            {
                width = static_cast<Int32>(static_cast<double>(height) * ratio + 0.5);
            }
            else
            {
                height = static_cast<Int32>(static_cast<double>(width) / ratio + 0.5);
            }
            if (width < 1) { width = 1; }
            if (height < 1) { height = 1; }
        }

        /// <summary>在可用空间有界时继续收缩，保持比例。</summary>
        static void FitInside(Int32& width, Int32& height,
                              const UiSize& available) noexcept
        {
            constexpr Int32 unbounded = 2147483647;
            const bool boundedWidth =
                available.Width > 0 && available.Width < unbounded;
            const bool boundedHeight =
                available.Height > 0 && available.Height < unbounded;
            if (!boundedWidth && !boundedHeight)
            {
                return;
            }
            const double scaleWidth =
                boundedWidth ? static_cast<double>(available.Width) / width : 1.0;
            const double scaleHeight =
                boundedHeight ? static_cast<double>(available.Height) / height : 1.0;
            double scale = scaleWidth < scaleHeight ? scaleWidth : scaleHeight;
            if (scale >= 1.0)
            {
                return;
            }
            if (scale < 0.0) { scale = 0.0; }
            width = static_cast<Int32>(static_cast<double>(width) * scale);
            height = static_cast<Int32>(static_cast<double>(height) * scale);
            if (width < 1) { width = 1; }
            if (height < 1) { height = 1; }
        }
    };

    /// <summary>百分比槽位（相对内容区的 0..1 矩形）。</summary>
    struct PercentSlot final
    {
        /// <summary>左边缘比例。</summary>
        double X = 0.0;
        /// <summary>上边缘比例。</summary>
        double Y = 0.0;
        /// <summary>宽度比例。</summary>
        double Width = 1.0;
        /// <summary>高度比例。</summary>
        double Height = 1.0;
    };

    /// <summary>百分比定位面板：每个子元素按比例矩形摆放，随容器缩放。</summary>
    class PercentPanel final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "PercentPanel"; }

        /// <summary>设置指定下标的比例槽位（超出时自动补齐默认整区槽位）。</summary>
        /// <param name="index">子元素下标。</param>
        /// <param name="slot">比例矩形。</param>
        void SetSlot(SizeType index, const PercentSlot& slot)
        {
            if (index >= slots.size())
            {
                slots.resize(index + 1);
            }
            slots[index] = ClampSlot(slot);
            InvalidateMeasure();
        }

        /// <summary>读取指定下标的槽位；未设置时返回整区。</summary>
        /// <param name="index">子元素下标。</param>
        /// <returns>槽位。</returns>
        [[nodiscard]] PercentSlot GetSlot(SizeType index) const
        {
            return index < slots.size() ? slots[index] : PercentSlot{};
        }

        /// <summary>已设置槽位数。</summary>
        [[nodiscard]] SizeType SlotCount() const noexcept { return slots.size(); }

        /// <summary>测量：每个子元素按完整可用空间测量，期望取最大值。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 width = 0;
            Int32 height = 0;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                child->Measure(available);
                const UiSize& desired = child->GetDesiredSize();
                if (desired.Width > width) { width = desired.Width; }
                if (desired.Height > height) { height = desired.Height; }
            }
            return UiSize(width, height);
        }

        /// <summary>排列：按槽位比例换算成像素矩形并排列子元素。</summary>
        /// <param name="arrangedRect">最终矩形。</param>
        void ArrangeOverride(const UiRect& arrangedRect) override
        {
            const Int32 contentX = arrangedRect.X + Padding.Left;
            const Int32 contentY = arrangedRect.Y + Padding.Top;
            Int32 contentWidth = arrangedRect.Width - Padding.Horizontal();
            Int32 contentHeight = arrangedRect.Height - Padding.Vertical();
            if (contentWidth < 0) { contentWidth = 0; }
            if (contentHeight < 0) { contentHeight = 0; }
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    child->Arrange(UiRect(contentX, contentY, 0, 0));
                    continue;
                }
                const PercentSlot slot = GetSlot(index);
                const Int32 x = contentX + ToPixels(slot.X, contentWidth);
                const Int32 y = contentY + ToPixels(slot.Y, contentHeight);
                const Int32 width = ToPixels(slot.Width, contentWidth);
                const Int32 height = ToPixels(slot.Height, contentHeight);
                child->Arrange(UiRect(x, y, width, height));
            }
        }

    private:
        /// <summary>各子元素的比例槽位。</summary>
        std::vector<PercentSlot> slots;

        /// <summary>钳制槽位到合法范围。</summary>
        [[nodiscard]] static PercentSlot ClampSlot(const PercentSlot& slot) noexcept
        {
            PercentSlot result;
            result.X = Clamp01(slot.X);
            result.Y = Clamp01(slot.Y);
            result.Width = Clamp01(slot.Width);
            result.Height = Clamp01(slot.Height);
            if (result.X + result.Width > 1.0)
            {
                result.Width = 1.0 - result.X;
            }
            if (result.Y + result.Height > 1.0)
            {
                result.Height = 1.0 - result.Y;
            }
            return result;
        }

        /// <summary>钳制到 0..1。</summary>
        [[nodiscard]] static double Clamp01(double value) noexcept
        {
            if (!(value > 0.0)) { return 0.0; }
            return value > 1.0 ? 1.0 : value;
        }

        /// <summary>比例换算像素（四舍五入，负数按 0）。</summary>
        [[nodiscard]] static Int32 ToPixels(double fraction, Int32 extent) noexcept
        {
            const double result = fraction * static_cast<double>(extent) + 0.5;
            return result > 0.0 ? static_cast<Int32>(result) : 0;
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_LAYOUT_MORE_H
