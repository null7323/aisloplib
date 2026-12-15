// ============================================================================
//  ASL/Gui/GuiWinUIColor.h
//  WinUI 颜色选择控件：
//    * ColorSpectrum —— 二维饱和度/明度色板 + 色相条
//
//  控件自绘；HSV 与 ARGB 的互转由本控件提供，供取色类控件复用。
// ============================================================================
#ifndef ASL_GUI_WINUICOLOR_H
#define ASL_GUI_WINUICOLOR_H

#include "Gui.h"

#include <cmath>

namespace ASL::Gui
{
    /// <summary>
    /// 颜色光谱：左侧为饱和度（横轴）/明度（纵轴）色板，右侧为色相条。
    /// 支持鼠标取色、方向键调色，以及 HSV/ARGB 互转。
    /// </summary>
    class ColorSpectrum final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ColorSpectrum"; }

        /// <summary>色相（0..360；超出范围自动环绕）。</summary>
        Float64 Hue = 0.0;
        /// <summary>饱和度（0..1）。</summary>
        Float64 Saturation = 1.0;
        /// <summary>明度（0..1）。</summary>
        Float64 Value = 1.0;
        /// <summary>色相条宽度。</summary>
        Int32 HueBarWidth = 20;
        /// <summary>色板与色相条的间距。</summary>
        Int32 Gap = 8;
        /// <summary>色板渲染块大小（越小越细腻，1 = 逐像素）。</summary>
        Int32 BlockSize = 2;
        /// <summary>缩略指示器半径。</summary>
        Int32 ThumbRadius = 5;
        /// <summary>边框颜色。</summary>
        Drawing::Color BorderColor = Drawing::Color::FromArgb(0xFF8A8A8Au);
        /// <summary>指示器描边颜色。</summary>
        Drawing::Color ThumbOutline = Drawing::Color::White;
        /// <summary>颜色变化（参数为新颜色）。</summary>
        DelegateList<void(ColorSpectrum&, Drawing::Color)> ColorChanged;

        /// <summary>可聚焦。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>当前 HSV 对应的 ARGB 颜色。</summary>
        /// <returns>不透明颜色。</returns>
        [[nodiscard]] Drawing::Color SelectedColor() const noexcept
        {
            return HsvToColor(Hue, Saturation, Value);
        }

        /// <summary>把 HSV 转成 ARGB（H 环绕、S/V 钳制）。</summary>
        /// <param name="hue">色相（度）。</param>
        /// <param name="saturation">饱和度。</param>
        /// <param name="value">明度。</param>
        /// <returns>不透明颜色。</returns>
        [[nodiscard]] static Drawing::Color HsvToColor(Float64 hue,
                                                       Float64 saturation,
                                                       Float64 value) noexcept
        {
            hue = std::fmod(hue, 360.0);
            if (hue < 0.0) { hue += 360.0; }
            saturation = Clamp01(saturation);
            value = Clamp01(value);
            const Float64 chroma = value * saturation;
            const Float64 sector = hue / 60.0;
            const Float64 x = chroma * (1.0 - std::fabs(std::fmod(sector, 2.0) - 1.0));
            Float64 red = 0.0;
            Float64 green = 0.0;
            Float64 blue = 0.0;
            if (sector < 1.0) { red = chroma; green = x; }
            else if (sector < 2.0) { red = x; green = chroma; }
            else if (sector < 3.0) { green = chroma; blue = x; }
            else if (sector < 4.0) { green = x; blue = chroma; }
            else if (sector < 5.0) { red = x; blue = chroma; }
            else { red = chroma; blue = x; }
            const Float64 offset = value - chroma;
            return Drawing::Color::FromArgb(
                255,
                static_cast<Int32>((red + offset) * 255.0 + 0.5),
                static_cast<Int32>((green + offset) * 255.0 + 0.5),
                static_cast<Int32>((blue + offset) * 255.0 + 0.5));
        }

        /// <summary>把 ARGB 转成 HSV；灰色时 Hue 为 0。</summary>
        /// <param name="color">输入颜色。</param>
        /// <param name="hue">输出色相（度）。</param>
        /// <param name="saturation">输出饱和度。</param>
        /// <param name="value">输出明度。</param>
        static void ColorToHsv(const Drawing::Color& color, Float64& hue,
                               Float64& saturation, Float64& value) noexcept
        {
            const Float64 red = color.R / 255.0;
            const Float64 green = color.G / 255.0;
            const Float64 blue = color.B / 255.0;
            const Float64 maximum = red > green ? (red > blue ? red : blue)
                                                : (green > blue ? green : blue);
            const Float64 minimum = red < green ? (red < blue ? red : blue)
                                                : (green < blue ? green : blue);
            const Float64 delta = maximum - minimum;
            value = maximum;
            saturation = maximum <= 0.0 ? 0.0 : delta / maximum;
            hue = 0.0;
            if (delta <= 0.0) { return; }
            if (maximum == red)
            {
                hue = 60.0 * std::fmod((green - blue) / delta, 6.0);
            }
            else if (maximum == green)
            {
                hue = 60.0 * ((blue - red) / delta + 2.0);
            }
            else
            {
                hue = 60.0 * ((red - green) / delta + 4.0);
            }
            if (hue < 0.0) { hue += 360.0; }
        }

        /// <summary>按 ARGB 颜色设置 HSV 并触发回调。</summary>
        /// <param name="color">输入颜色。</param>
        void SetColor(const Drawing::Color& color)
        {
            Float64 hue = 0.0;
            Float64 saturation = 0.0;
            Float64 value = 0.0;
            ColorToHsv(color, hue, saturation, value);
            SetHsv(hue, saturation, value);
        }

        /// <summary>按 HSV 设置颜色并触发回调。</summary>
        /// <param name="hue">色相（度）。</param>
        /// <param name="saturation">饱和度。</param>
        /// <param name="value">明度。</param>
        void SetHsv(Float64 hue, Float64 saturation, Float64 value)
        {
            hue = std::fmod(hue, 360.0);
            if (hue < 0.0) { hue += 360.0; }
            saturation = Clamp01(saturation);
            value = Clamp01(value);
            if (hue == Hue && saturation == Saturation && value == Value) { return; }
            Hue = hue;
            Saturation = saturation;
            Value = value;
            InvalidateVisual();
            (void)ColorChanged.Invoke(*this, SelectedColor());
        }

        /// <summary>色板矩形（左侧，去掉色相条与间距）。</summary>
        /// <returns>色板矩形。</returns>
        [[nodiscard]] UiRect SpectrumRect() const noexcept
        {
            const Int32 width = finalRect.Width - HueBarWidth - Gap;
            return UiRect(finalRect.X, finalRect.Y, width > 0 ? width : 0,
                          finalRect.Height);
        }

        /// <summary>色相条矩形（右侧）。</summary>
        /// <returns>色相条矩形。</returns>
        [[nodiscard]] UiRect HueRect() const noexcept
        {
            return UiRect(finalRect.X + finalRect.Width - HueBarWidth, finalRect.Y,
                          HueBarWidth > 0 ? HueBarWidth : 0, finalRect.Height);
        }

        /// <summary>当前颜色的指示器矩形。</summary>
        /// <returns>指示器矩形。</returns>
        [[nodiscard]] UiRect ThumbRect() const noexcept
        {
            const UiRect spectrum = SpectrumRect();
            if (spectrum.IsEmpty()) { return UiRect(); }
            const Int32 radius = ThumbRadius > 0 ? ThumbRadius : 1;
            const Int32 x = spectrum.X +
                            static_cast<Int32>(Saturation * (spectrum.Width - 1));
            const Int32 y = spectrum.Y +
                            static_cast<Int32>((1.0 - Value) * (spectrum.Height - 1));
            return UiRect(x - radius, y - radius, radius * 2, radius * 2);
        }

        /// <summary>测量：默认 200×160，色相条与间距占用宽度。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 width = available.Width > 0 ? available.Width
                                                    : HueBarWidth + Gap + 160;
            const Int32 height = available.Height > 0 ? available.Height : 160;
            return UiSize(width, height);
        }

        /// <summary>布局：记录最终矩形。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override { finalRect = rect; }

        /// <summary>渲染：色板、色相条、边框与指示器。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect spectrum = SpectrumRect();
            const Int32 step = BlockSize > 0 ? BlockSize : 1;
            if (!spectrum.IsEmpty())
            {
                for (Int32 y = 0; y < spectrum.Height; y += step)
                {
                    const Float64 value =
                        1.0 - static_cast<Float64>(y) /
                                  (spectrum.Height > 1 ? spectrum.Height - 1 : 1);
                    for (Int32 x = 0; x < spectrum.Width; x += step)
                    {
                        const Float64 saturation =
                            static_cast<Float64>(x) /
                            (spectrum.Width > 1 ? spectrum.Width - 1 : 1);
                        context.FillRectangle(
                            UiRect(spectrum.X + x, spectrum.Y + y, step, step),
                            HsvToColor(Hue, saturation, value));
                    }
                }
                context.DrawRectangleOutline(spectrum, BorderColor);
            }
            const UiRect hueBar = HueRect();
            if (!hueBar.IsEmpty())
            {
                for (Int32 y = 0; y < hueBar.Height; ++y)
                {
                    const Float64 hue =
                        static_cast<Float64>(y) /
                        (hueBar.Height > 1 ? hueBar.Height - 1 : 1) * 360.0;
                    context.FillRectangle(UiRect(hueBar.X, hueBar.Y + y, hueBar.Width, 1),
                                          HsvToColor(hue, 1.0, 1.0));
                }
                context.DrawRectangleOutline(hueBar, BorderColor);
            }
            const UiRect thumb = ThumbRect();
            if (!thumb.IsEmpty())
            {
                context.FillEllipse(thumb, ThumbOutline);
                const UiRect inner(thumb.X + 1, thumb.Y + 1, thumb.Width - 2, thumb.Height - 2);
                context.FillEllipse(inner, SelectedColor());
            }
        }

        /// <summary>鼠标点击：色板设置饱和度/明度，色相条设置色相。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>命中控件返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left ||
                !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            const UiRect spectrum = SpectrumRect();
            if (!spectrum.IsEmpty() && spectrum.Contains(args.Position))
            {
                const Float64 saturation =
                    static_cast<Float64>(args.Position.X - spectrum.X) /
                    (spectrum.Width > 1 ? spectrum.Width - 1 : 1);
                const Float64 value =
                    1.0 - static_cast<Float64>(args.Position.Y - spectrum.Y) /
                              (spectrum.Height > 1 ? spectrum.Height - 1 : 1);
                SetHsv(Hue, saturation, value);
                return true;
            }
            const UiRect hueBar = HueRect();
            if (!hueBar.IsEmpty() && hueBar.Contains(args.Position))
            {
                const Float64 hue =
                    static_cast<Float64>(args.Position.Y - hueBar.Y) /
                    (hueBar.Height > 1 ? hueBar.Height - 1 : 1) * 360.0;
                SetHsv(hue, Saturation, Value);
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>键盘：左右调色相、上下调明度、PageUp/PageDown 调饱和度。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Left: SetHsv(Hue - 1.0, Saturation, Value); return true;
                case UiKey::Right: SetHsv(Hue + 1.0, Saturation, Value); return true;
                case UiKey::Up: SetHsv(Hue, Saturation, Value + 0.01); return true;
                case UiKey::Down: SetHsv(Hue, Saturation, Value - 0.01); return true;
                case UiKey::PageUp: SetHsv(Hue, Saturation + 0.05, Value); return true;
                case UiKey::PageDown: SetHsv(Hue, Saturation - 0.05, Value); return true;
                case UiKey::Home: SetHsv(0.0, Saturation, Value); return true;
                case UiKey::End: SetHsv(359.0, Saturation, Value); return true;
                default: return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>主题前景色。</summary>
        /// <param name="color">指示器描边颜色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            ThumbOutline = color;
        }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">未使用。</param>
        /// <param name="border">边框颜色。</param>
        /// <param name="hover">未使用。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            (void)surface;
            BorderColor = border;
            (void)hover;
        }

    private:
        /// <summary>把值钳制到 [0,1]。</summary>
        static Float64 Clamp01(Float64 value) noexcept
        {
            if (value < 0.0) { return 0.0; }
            if (value > 1.0) { return 1.0; }
            return value;
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WINUICOLOR_H
