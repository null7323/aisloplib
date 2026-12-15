#pragma once

// ============================================================================
//  ASL/Drawing/Drawing2D/GradientBrush.h
//  渐变画刷 —— 对应 System.Drawing.Drawing2D.LinearGradientBrush /
//  PathGradientBrush
//
//  实现方式
//  --------------------------------------------------------------------------
//  两者都继承 Drawing::Brush 并重写 SampleColor(x, y)：Graphics 的填充路径
//  逐像素调用它取色，因此渐变在矩形、椭圆、多边形、GraphicsPath、Region
//  上都能生效，不需要为每种形状写一套渐变代码。
//
//  支持
//  --------------------------------------------------------------------------
//  * LinearGradientBrush：两点/矩形 + 角度、双色、多段 ColorBlend、WrapMode
//  * PathGradientBrush：中心色 + 边界色、CenterPoint、FocusScales（径向）
//  * RadialGradientBrush：椭圆中心 + 双色、焦点偏移、Clamp/Repeat/Mirror
//
//  差异
//  --------------------------------------------------------------------------
//  * 没有 GammaCorrection / 变换矩阵 / 混合三角形（Blend 的三角形形式）；
//  * PathGradientBrush 只做"中心 → 归一化半径"的径向插值，不按路径距离场
//    做精确求解——对图标与按钮这类用途肉眼无差别。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Collections/List.h"
#include "../Graphics.h"
#include "GraphicsPath.h"

#include <cmath>

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing::Drawing2D
{
    /// <summary>类型 <c>WrapMode</c>：职责与用法见下列公开成员。</summary>
    enum class WrapMode : UInt8
    {
        /// <summary>枚举值 <c>Tile</c>。</summary>
        Tile = 0,
        /// <summary>枚举值 <c>TileFlipX</c>。</summary>
        TileFlipX = 1,
        /// <summary>枚举值 <c>TileFlipY</c>。</summary>
        TileFlipY = 2,
        /// <summary>枚举值 <c>TileFlipXY</c>。</summary>
        TileFlipXY = 3,
        /// <summary>枚举值 <c>Clamp</c>。</summary>
        Clamp = 4,
        /// <summary>超出 [0,1] 后按 1 取模循环，例如 1.5 取 0.5。</summary>
        Repeat = 5,
        /// <summary>超出 [0,1] 后做三角波往返，例如 1.5 取 0.5、2.5 取 0.5。</summary>
        Mirror = 6
    };

    // ========================================================================
    //  ColorBlend
    // ========================================================================
    /// <summary>类型 <c>ColorBlend</c>：职责与用法见下列公开成员。</summary>
    class ColorBlend
    {
    public:
        /// <summary>提供 <c>ColorBlend</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ColorBlend() = default;

        /// <summary>提供 <c>ColorBlend</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ColorBlend(Int32 count)
        {
            if (count <= 0)
            {
                return;
            }
            colors.Resize(static_cast<ASL::SizeType>(count), Color(255, 0, 0, 0));
            positions.Resize(static_cast<ASL::SizeType>(count), 0.0f);
            for (Int32 i = 0; i < count; ++i)
            {
                positions[static_cast<ASL::SizeType>(i)] =
                    count == 1 ? 0.0f : static_cast<Float32>(i) / static_cast<Float32>(count - 1);
            }
        }

        /// <summary>提供 <c>Colors</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Color>& Colors() noexcept { return colors; }
        /// <summary>提供 <c>Colors</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Color>& Colors() const noexcept { return colors; }
        /// <summary>提供 <c>Positions</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Float32>& Positions() noexcept { return positions; }
        /// <summary>提供 <c>Positions</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Float32>& Positions() const noexcept
        {
            return positions;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int32 Count() const noexcept { return static_cast<Int32>(colors.Count()); }

    private:
        /// <summary>保存 <c>colors</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Color> colors;
        /// <summary>保存 <c>positions</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Float32> positions;
    };

    namespace Implementation
    {
        /// <summary>执行 <c>Lerp</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="from">其类型与用途由方法签名决定。</param>
        /// <param name="to">其类型与用途由方法签名决定。</param>
        /// <param name="t">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Color Lerp(Color from, Color to, Float32 t) noexcept
        {
            if (t <= 0.0f) { return from; }
            if (t >= 1.0f) { return to; }
            const auto mix = [t](UInt8 a, UInt8 b) -> UInt8
            {
                return static_cast<UInt8>(static_cast<Float32>(a) +
                                          (static_cast<Float32>(b) - static_cast<Float32>(a)) * t +
                                          0.5f);
            };
            return Color(mix(from.A, to.A), mix(from.R, to.R), mix(from.G, to.G), mix(from.B, to.B));
        }

        /// <summary>在 ColorBlend 上按位置插值（位置必须升序）</summary>
        [[nodiscard]] inline Color SampleBlend(const ColorBlend& blend, Color fallback,
                                               Float32 t, WrapMode wrap) noexcept
        {
            if (blend.Count() == 0)
            {
                return fallback;
            }
            if (wrap == WrapMode::Clamp)
            {
                t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
            }
            else if (wrap == WrapMode::Mirror)
            {
                // 三角波往返：先按 2 取模到 [0,2)，负周期补回正值，再把后半段折回前半段
                Float32 w = std::fmod(t, 2.0f);
                if (w < 0.0f)
                {
                    w += 2.0f;
                }
                t = w > 1.0f ? 2.0f - w : w;
            }
            else
            {
                t = t - std::floor(t);
            }
            const Collections::List<Color>& colors = blend.Colors();
            const Collections::List<Float32>& positions = blend.Positions();
            if (t <= positions[0])
            {
                return colors[0];
            }
            for (ASL::SizeType i = 1; i < colors.Count(); ++i)
            {
                if (t <= positions[i])
                {
                    const Float32 span = positions[i] - positions[i - 1];
                    const Float32 local = span <= 0.0f ? 0.0f : (t - positions[i - 1]) / span;
                    return Lerp(colors[i - 1], colors[i], local);
                }
            }
            return colors[colors.Count() - 1];
        }
    }  // namespace Implementation

    // ========================================================================
    //  LinearGradientBrush
    // ========================================================================
    /// <summary>类型 <c>LinearGradientBrush</c>：职责与用法见下列公开成员。</summary>
    class LinearGradientBrush final : public Brush
    {
    public:
        /// <summary>提供 <c>LinearGradientBrush</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="start">其类型与用途由方法签名决定。</param>
        /// <param name="end">其类型与用途由方法签名决定。</param>
        /// <param name="color1">其类型与用途由方法签名决定。</param>
        /// <param name="color2">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        LinearGradientBrush(const PointF& start, const PointF& end, Color color1, Color color2)
            : Brush(color1)
            , startPoint(start)
            , endPoint(end)
        {
            colorBlend.Colors().PushBack(color1);
            colorBlend.Colors().PushBack(color2);
            colorBlend.Positions().PushBack(0.0f);
            colorBlend.Positions().PushBack(1.0f);
        }

        /// <summary>构造 <c>LinearGradientBrush</c>：按参数初始化实例。</summary>
        /// <param name="rectangle">输入参数 <c>rectangle</c>。</param>
        /// <param name="color1">输入参数 <c>color1</c>。</param>
        /// <param name="color2">输入参数 <c>color2</c>。</param>
        /// <param name="angleDegrees">输入参数 <c>angleDegrees</c>。</param>
        LinearGradientBrush(const Rectangle& rectangle, Color color1, Color color2,
                            Float32 angleDegrees)
            : Brush(color1)
        {
            const Float32 radians = angleDegrees * 3.14159265358979f / 180.0f;
            const Float32 centerX = static_cast<Float32>(rectangle.X) +
                                    static_cast<Float32>(rectangle.Width) / 2.0f;
            const Float32 centerY = static_cast<Float32>(rectangle.Y) +
                                    static_cast<Float32>(rectangle.Height) / 2.0f;
            const Float32 halfLength = (static_cast<Float32>(rectangle.Width) *
                                            std::fabs(std::cos(radians)) +
                                        static_cast<Float32>(rectangle.Height) *
                                            std::fabs(std::sin(radians))) /
                                       2.0f;
            startPoint = PointF(centerX - halfLength * std::cos(radians),
                                centerY - halfLength * std::sin(radians));
            endPoint = PointF(centerX + halfLength * std::cos(radians),
                              centerY + halfLength * std::sin(radians));
            colorBlend.Colors().PushBack(color1);
            colorBlend.Colors().PushBack(color2);
            colorBlend.Positions().PushBack(0.0f);
            colorBlend.Positions().PushBack(1.0f);
        }

        /// <summary>判断 <c>IsSolid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsSolid() const noexcept override { return false; }

        /// <summary>提供 <c>SampleColor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Color SampleColor(Float32 x, Float32 y) const noexcept override
        {
            const Float32 dx = endPoint.X - startPoint.X;
            const Float32 dy = endPoint.Y - startPoint.Y;
            const Float32 lengthSquared = dx * dx + dy * dy;
            if (lengthSquared <= 0.0001f)
            {
                return Brush::SampleColor(x, y);
            }
            const Float32 t = ((x - startPoint.X) * dx + (y - startPoint.Y) * dy) / lengthSquared;
            return Implementation::SampleBlend(colorBlend, brushColor, t, wrapMode);
        }

        /// <summary>提供 <c>Blend</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ColorBlend& Blend() noexcept { return colorBlend; }
        /// <summary>提供 <c>Blend</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const ColorBlend& Blend() const noexcept { return colorBlend; }
        /// <summary>设置 <c>SetBlend</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetBlend(const ColorBlend& value) { colorBlend = value; }

        /// <summary>提供 <c>Wrap</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] WrapMode Wrap() const noexcept { return wrapMode; }
        /// <summary>设置 <c>SetWrapMode</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetWrapMode(WrapMode value) noexcept { wrapMode = value; }

        /// <summary>提供 <c>StartPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const PointF& StartPoint() const noexcept { return startPoint; }
        /// <summary>提供 <c>EndPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const PointF& EndPoint() const noexcept { return endPoint; }

    private:
        /// <summary>保存 <c>startPoint</c> 的状态；类型与取值范围见声明。</summary>
        PointF startPoint;
        /// <summary>保存 <c>endPoint</c> 的状态；类型与取值范围见声明。</summary>
        PointF endPoint;
        /// <summary>保存 <c>colorBlend</c> 的状态；类型与取值范围见声明。</summary>
        ColorBlend colorBlend;
        /// <summary>保存 <c>wrapMode</c> 的状态；类型与取值范围见声明。</summary>
        WrapMode wrapMode = WrapMode::Clamp;
    };

    // ========================================================================
    //  PathGradientBrush
    // ========================================================================
    /// <summary>类型 <c>PathGradientBrush</c>：职责与用法见下列公开成员。</summary>
    class PathGradientBrush final : public Brush
    {
    public:
        /// <summary>提供 <c>PathGradientBrush</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PathGradientBrush(const GraphicsPath& path)
            : Brush(Color(255, 0, 0, 0))
            , bounds(path.GetBounds())
        {
            centerPoint = PointF(bounds.X + bounds.Width / 2.0f, bounds.Y + bounds.Height / 2.0f);
        }

        /// <summary>判断 <c>IsSolid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsSolid() const noexcept override { return false; }

        /// <summary>提供 <c>SampleColor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Color SampleColor(Float32 x, Float32 y) const noexcept override
        {
            const Float32 radiusX = bounds.Width / 2.0f;
            const Float32 radiusY = bounds.Height / 2.0f;
            if (radiusX <= 0.0001f || radiusY <= 0.0001f)
            {
                return centerColor;
            }
            const Float32 nx = (x - centerPoint.X) / radiusX;
            const Float32 ny = (y - centerPoint.Y) / radiusY;
            Float32 t = std::sqrt(nx * nx + ny * ny);
            if (focusScaleX > 0.0f && focusScaleX < 1.0f)
            {
                t = t / focusScaleX;
            }
            t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
            const Color edge = surroundColors.IsEmpty() ? borderColor : AverageSurround();
            return Implementation::Lerp(centerColor, edge, t);
        }

        /// <summary>设置 <c>SetCenterColor</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetCenterColor(Color value) noexcept { centerColor = value; }
        /// <summary>提供 <c>CenterColor</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Color CenterColor() const noexcept { return centerColor; }

        /// <summary>设置 <c>SetSurroundColors</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetSurroundColors(const Collections::List<Color>& values)
        {
            surroundColors = values;
        }
        /// <summary>提供 <c>SurroundColors</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Color>& SurroundColors() noexcept { return surroundColors; }

        /// <summary>设置 <c>SetCenterPoint</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetCenterPoint(const PointF& value) noexcept { centerPoint = value; }
        /// <summary>提供 <c>CenterPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const PointF& CenterPoint() const noexcept { return centerPoint; }

        /// <summary>对应 PathGradientBrush.FocusScales：缩小高光范围</summary>
        /// <param name="scaleX">其类型与用途由方法签名决定。</param>
        /// <param name="scaleY">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetFocusScales(Float32 scaleX, Float32 scaleY) noexcept
        {
            focusScaleX = scaleX;
            focusScaleY = scaleY;
        }

        /// <summary>提供 <c>Bounds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const RectangleF& Bounds() const noexcept { return bounds; }

        /// <summary>设置 <c>SetBorderColor</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetBorderColor(Color value) noexcept { borderColor = value; }

    private:
        /// <summary>提供 <c>AverageSurround</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Color AverageSurround() const noexcept
        {
            Int64 red = 0;
            Int64 green = 0;
            Int64 blue = 0;
            Int64 alpha = 0;
            for (ASL::SizeType i = 0; i < surroundColors.Count(); ++i)
            {
                red += surroundColors[i].R;
                green += surroundColors[i].G;
                blue += surroundColors[i].B;
                alpha += surroundColors[i].A;
            }
            const Int64 count = static_cast<Int64>(surroundColors.Count());
            return Color(static_cast<UInt8>(alpha / count), static_cast<UInt8>(red / count),
                         static_cast<UInt8>(green / count), static_cast<UInt8>(blue / count));
        }

        /// <summary>保存 <c>bounds</c> 的状态；类型与取值范围见声明。</summary>
        RectangleF bounds;
        /// <summary>保存 <c>centerPoint</c> 的状态；类型与取值范围见声明。</summary>
        PointF centerPoint;
        /// <summary>保存 <c>centerColor</c> 的状态；类型与取值范围见声明。</summary>
        Color centerColor = Color(255, 255, 255, 255);
        /// <summary>保存 <c>borderColor</c> 的状态；类型与取值范围见声明。</summary>
        Color borderColor = Color(255, 0, 0, 0);
        /// <summary>保存 <c>surroundColors</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Color> surroundColors;
        /// <summary>保存 <c>focusScaleX</c> 的状态；类型与取值范围见声明。</summary>
        Float32 focusScaleX = 1.0f;
        /// <summary>保存 <c>focusScaleY</c> 的状态；类型与取值范围见声明。</summary>
        Float32 focusScaleY = 1.0f;
    };

    // ========================================================================
    //  RadialGradientBrush
    // ========================================================================
    /// <summary>椭圆径向渐变画刷：按归一化半径在内外两色之间线性插值。</summary>
    /// <remarks>归一化半径 t = sqrt(((x-cx)/rx)^2 + ((y-cy)/ry)^2)，t=0 取内色、t&gt;=1 取外色；
    /// 颜色插值复用 <c>Implementation::Lerp</c>，alpha 与 RGB 同步插值。</remarks>
    class RadialGradientBrush final : public Brush
    {
    public:
        /// <summary>构造椭圆径向渐变，内外色与椭圆半径一次给定。</summary>
        /// <param name="centerX">椭圆中心横坐标（用户空间像素）。</param>
        /// <param name="centerY">椭圆中心纵坐标。</param>
        /// <param name="radiusX">横向半径；小于等于 0 时整幅退化为外色。</param>
        /// <param name="radiusY">纵向半径；小于等于 0 时整幅退化为外色。</param>
        /// <param name="innerColor">中心处颜色，含 alpha 通道。</param>
        /// <param name="outerColor">归一化半径达到 1 处的颜色，含 alpha 通道。</param>
        RadialGradientBrush(Float32 centerX, Float32 centerY, Float32 radiusX, Float32 radiusY,
                            Color innerColor, Color outerColor) noexcept
            : Brush(innerColor)
        {
            this->centerX = centerX;
            this->centerY = centerY;
            this->radiusX = radiusX;
            this->radiusY = radiusY;
            this->innerColor = innerColor;
            this->outerColor = outerColor;
        }

        /// <summary>构造同心圆形式的径向渐变，等价于 radiusX 与 radiusY 都取 radius 的椭圆版本。</summary>
        /// <param name="centerX">圆心横坐标（用户空间像素）。</param>
        /// <param name="centerY">圆心纵坐标。</param>
        /// <param name="radius">半径；小于等于 0 时整幅退化为外色。</param>
        /// <param name="innerColor">中心处颜色，含 alpha 通道。</param>
        /// <param name="outerColor">归一化半径达到 1 处的颜色，含 alpha 通道。</param>
        RadialGradientBrush(Float32 centerX, Float32 centerY, Float32 radius,
                            Color innerColor, Color outerColor) noexcept
            : RadialGradientBrush(centerX, centerY, radius, radius, innerColor, outerColor)
        {}

        /// <summary>取椭圆中心的横坐标。</summary>
        /// <returns>构造或 SetCenter 设定的横坐标（用户空间像素）。</returns>
        [[nodiscard]] Float32 CenterX() const noexcept { return centerX; }
        /// <summary>取椭圆中心的纵坐标。</summary>
        /// <returns>构造或 SetCenter 设定的纵坐标（用户空间像素）。</returns>
        [[nodiscard]] Float32 CenterY() const noexcept { return centerY; }
        /// <summary>取横向半径。</summary>
        /// <returns>横向半径；非正表示渐变已退化为外色。</returns>
        [[nodiscard]] Float32 RadiusX() const noexcept { return radiusX; }
        /// <summary>取纵向半径。</summary>
        /// <returns>纵向半径；非正表示渐变已退化为外色。</returns>
        [[nodiscard]] Float32 RadiusY() const noexcept { return radiusY; }
        /// <summary>取中心处颜色。</summary>
        /// <returns>t=0 时返回的颜色，含 alpha 通道。</returns>
        [[nodiscard]] Color InnerColor() const noexcept { return innerColor; }
        /// <summary>取边缘处颜色。</summary>
        /// <returns>t 钳到 1 时返回的颜色，含 alpha 通道。</returns>
        [[nodiscard]] Color OuterColor() const noexcept { return outerColor; }

        /// <summary>移动渐变中心，半径与颜色保持不变。</summary>
        /// <param name="x">新的中心横坐标。</param>
        /// <param name="y">新的中心纵坐标。</param>
        void SetCenter(Float32 x, Float32 y) noexcept
        {
            centerX = x;
            centerY = y;
        }

        /// <summary>同时设置横纵半径，可把圆渐变改成椭圆渐变。</summary>
        /// <param name="rx">新的横向半径；小于等于 0 时整幅退化为外色。</param>
        /// <param name="ry">新的纵向半径；小于等于 0 时整幅退化为外色。</param>
        void SetRadius(Float32 rx, Float32 ry) noexcept
        {
            radiusX = rx;
            radiusY = ry;
        }

        /// <summary>替换内外两色，之后采样立即按新颜色插值。</summary>
        /// <param name="inner">新的中心色，含 alpha 通道。</param>
        /// <param name="outer">新的边缘色，含 alpha 通道。</param>
        void SetColors(Color inner, Color outer) noexcept
        {
            innerColor = inner;
            outerColor = outer;
        }

        /// <summary>把采样点向中心收缩的比例：0 为无偏移（高光占满整个椭圆），越大高光越小、同一位置越接近外色。</summary>
        /// <param name="scale">焦点偏移比例，钳到 [0, 0.99]；内部按 t/(1-scale) 计算，避免除零。</param>
        void SetFocusScale(Float32 scale) noexcept
        {
            focusScale = scale < 0.0f ? 0.0f : (scale > 0.99f ? 0.99f : scale);
        }

        /// <summary>取当前焦点偏移比例。</summary>
        /// <returns>构造后的默认值 0，或 SetFocusScale 钳位后的值，范围 [0, 0.99]。</returns>
        [[nodiscard]] Float32 FocusScale() const noexcept { return focusScale; }

        /// <summary>设置归一化半径超出 [0,1] 之后的处理方式。</summary>
        /// <param name="mode">Clamp 取外色、Repeat 按 1 取模、Mirror 三角波往返；默认 Clamp。</param>
        void SetWrapMode(WrapMode mode) noexcept { wrapMode = mode; }
        /// <summary>取当前的边缘外处理方式。</summary>
        /// <returns>构造后的默认值 <c>WrapMode::Clamp</c>，或 SetWrapMode 设定的值。</returns>
        [[nodiscard]] WrapMode GetWrapMode() const noexcept { return wrapMode; }

        /// <summary>标识本画刷不是纯色，调用方不能拿 GetColor 代替逐像素采样。</summary>
        /// <returns>恒为 <c>false</c>。</returns>
        [[nodiscard]] bool IsSolid() const noexcept override { return false; }

        /// <summary>按归一化椭圆半径取色，供 Graphics 逐像素填充时调用。</summary>
        /// <param name="x">采样点横坐标（用户空间像素，可为小数）。</param>
        /// <param name="y">采样点纵坐标。</param>
        /// <returns>该点处的颜色；半径非正或 t 已钳到边界时返回外色。</returns>
        /// <remarks>先算 t，再乘 1/(1-focusScale) 做焦点偏移，随后按 WrapMode 折叠到 [0,1]，
        /// 最后在内外色之间做含 alpha 的线性插值；全程无分配，标记 noexcept。</remarks>
        [[nodiscard]] Color SampleColor(Float32 x, Float32 y) const noexcept override
        {
            if (radiusX <= 0.0f || radiusY <= 0.0f)
            {
                return outerColor;
            }
            const Float32 nx = (x - centerX) / radiusX;
            const Float32 ny = (y - centerY) / radiusY;
            Float32 t = std::sqrt(nx * nx + ny * ny);
            if (focusScale > 0.0f)
            {
                t = t / (1.0f - focusScale);
            }
            switch (wrapMode)
            {
            case WrapMode::Repeat:
                t = t - std::floor(t);
                break;
            case WrapMode::Mirror:
            {
                const Float32 cycle = t - std::floor(t * 0.5f) * 2.0f;
                t = cycle <= 1.0f ? cycle : 2.0f - cycle;
                break;
            }
            case WrapMode::Clamp:
            default:
                t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
                break;
            }
            return Implementation::Lerp(innerColor, outerColor, t);
        }

    private:
        /// <summary>椭圆中心的横坐标。</summary>
        Float32 centerX = 0.0f;
        /// <summary>椭圆中心的纵坐标。</summary>
        Float32 centerY = 0.0f;
        /// <summary>横向半径；非正时 SampleColor 直接返回外色。</summary>
        Float32 radiusX = 0.0f;
        /// <summary>纵向半径；非正时 SampleColor 直接返回外色。</summary>
        Float32 radiusY = 0.0f;
        /// <summary>中心处颜色（t=0）。</summary>
        Color innerColor = Color(255, 255, 255, 255);
        /// <summary>边缘处颜色（t&gt;=1）。</summary>
        Color outerColor = Color(255, 0, 0, 0);
        /// <summary>焦点偏移比例，范围 [0, 0.99]，0 表示不偏移。</summary>
        Float32 focusScale = 0.0f;
        /// <summary>归一化半径超出 [0,1] 后的处理方式。</summary>
        WrapMode wrapMode = WrapMode::Clamp;
    };

}  // namespace ASL::Drawing::Drawing2D

#endif  // ASL_ENABLE_DRAWING
