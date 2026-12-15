#pragma once

// ============================================================================
//  ASL/Gui/GuiShapes.h
//  图形元素：Rectangle / Ellipse / Line / Polygon / Polyline / Path / Arc / Pie / Image / NinePatch
//
//  与 WPF Shapes 的对应
//  --------------------------------------------------------------------------
//  * Shape 基类提供 Fill / Stroke / StrokeThickness / RenderTransform；
//  * Rectangle 支持 CornerRadius（对应 RadiusX/RadiusY 的简化版）；
//  * Ellipse 用多边形近似（32 段），经变换后仍保持轮廓；
//  * Line 对应 X1/Y1/X2/Y2，坐标相对元素左上角；
//  * Polygon / Polyline 用 Points；Path 支持 M/L/H/V/C/Q/Z 子集；
//  * Image 对应 System.Windows.Controls.Image：Source + Stretch + Tint。
//
//  渲染策略
//  --------------------------------------------------------------------------
//  形状先在自己的局部坐标（0..宽、0..高）里生成多边形，再套 RenderTransform，
//  最后平移进 finalRect。没有旋转/斜切时矩形与椭圆走光栅器的专用原语（更快、
//  与圆角按钮的观感一致）；一旦含旋转就统一降级为多边形填充，避免出现
//  「旋转后还是直角矩形」的错误。
// ============================================================================

#include "Gui.h"
#include "GuiGeometry.h"

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Imaging/ImageBuffer.h"

#include <cstdio>
#include <cstdlib>

namespace ASL::Gui
{
    /// <summary>图片拉伸模式（对应 WPF Stretch）。</summary>
    enum class GuiStretch : UInt8
    {
        /// <summary>不缩放，按原始尺寸绘制（超出部分裁剪）。</summary>
        None,
        /// <summary>拉伸填满，忽略宽高比。</summary>
        Fill,
        /// <summary>等比缩放，完整显示（可能留白）。</summary>
        Uniform,
        /// <summary>等比缩放，填满（可能裁剪）。</summary>
        UniformToFill
    };

    /// <summary>形状基类。</summary>
    class Shape : public UiElement
    {
    public:
        /// <summary>填充色；完全透明表示不填充。</summary>
        Drawing::Color Fill = Drawing::Color::FromArgb(0x00000000u);
        /// <summary>描边色；完全透明表示不描边。</summary>
        Drawing::Color Stroke = Drawing::Color::FromArgb(0x00000000u);
        /// <summary>描边宽度（像素，≥0）。</summary>
        Int32 StrokeThickness = 1;
        /// <summary>局部坐标到父坐标的变换。</summary>
        GuiTransform Transform;
        /// <summary>是否使用覆盖率抗锯齿（默认开启）。</summary>
        /// <remarks>
        /// 关闭后椭圆/圆角边缘回到整数跨度填充，适合像素画或与旧截图逐像素对齐。
        /// </remarks>
        bool AntiAlias = true;

        /// <summary>是否有可见填充。</summary>
        [[nodiscard]] bool HasFill() const noexcept { return Fill.A != 0; }
        /// <summary>是否有可见描边。</summary>
        [[nodiscard]] bool HasStroke() const noexcept
        {
            return Stroke.A != 0 && StrokeThickness > 0;
        }

    protected:
        /// <summary>把局部坐标点变换并平移到表面坐标。</summary>
        [[nodiscard]] GuiPointF MapPoint(Float32 x, Float32 y) const noexcept
        {
            GuiPointF result;
            Transform.Apply(x, y, result.X, result.Y);
            result.X += static_cast<Float32>(finalRect.X);
            result.Y += static_cast<Float32>(finalRect.Y);
            return result;
        }

        /// <summary>填充/描边一组局部坐标多边形点。</summary>
        /// <param name="context">绘制上下文。</param>
        /// <param name="local">局部坐标点。</param>
        /// <param name="closed">是否闭合（决定填充与首尾连线）。</param>
        void RenderPoints(RenderContext& context, const Collections::List<GuiPointF>& local,
                          bool closed)
        {
            if (local.Count() < 2) { return; }
            Collections::List<UiPoint> mapped;
            mapped.Resize(local.Count(), UiPoint{});
            for (SizeType i = 0; i < local.Count(); ++i)
            {
                const GuiPointF point = MapPoint(local[i].X, local[i].Y);
                mapped[i] = UiPoint(static_cast<Int32>(std::lround(point.X)),
                                    static_cast<Int32>(std::lround(point.Y)));
            }

            if (closed && HasFill() && local.Count() >= 3)
            {
                context.FillPolygon(mapped.Data(), mapped.Count(), Fill);
            }
            if (!HasStroke()) { return; }

            const SizeType segments = closed ? mapped.Count() : mapped.Count() - 1;
            for (SizeType i = 0; i < segments; ++i)
            {
                const UiPoint& from = mapped[i];
                const UiPoint& to = mapped[(i + 1) % mapped.Count()];
                StrokeSegment(context, from, to, Stroke, StrokeThickness);
            }
        }

        /// <summary>画一段有宽度的线（宽度 1 时直接走 Bresenham）。</summary>
        static void StrokeSegment(RenderContext& context, const UiPoint& from, const UiPoint& to,
                                  const Drawing::Color& color, Int32 thickness)
        {
            if (thickness <= 1)
            {
                context.DrawLine(from.X, from.Y, to.X, to.Y, color);
                return;
            }
            const Float32 dx = static_cast<Float32>(to.X - from.X);
            const Float32 dy = static_cast<Float32>(to.Y - from.Y);
            const Float32 length = std::sqrt(dx * dx + dy * dy);
            if (length < 0.01f)
            {
                context.FillRectangle(UiRect(from.X, from.Y, thickness, thickness), color);
                return;
            }
            const Float32 half = static_cast<Float32>(thickness) * 0.5f;
            const Float32 nx = -dy * half / length;
            const Float32 ny = dx * half / length;
            UiPoint quad[4];
            quad[0] = UiPoint(static_cast<Int32>(std::lround(from.X + nx)),
                              static_cast<Int32>(std::lround(from.Y + ny)));
            quad[1] = UiPoint(static_cast<Int32>(std::lround(to.X + nx)),
                              static_cast<Int32>(std::lround(to.Y + ny)));
            quad[2] = UiPoint(static_cast<Int32>(std::lround(to.X - nx)),
                              static_cast<Int32>(std::lround(to.Y - ny)));
            quad[3] = UiPoint(static_cast<Int32>(std::lround(from.X - nx)),
                              static_cast<Int32>(std::lround(from.Y - ny)));
            context.FillPolygon(quad, 4, color);
        }
    };

    /// <summary>矩形（可带圆角）。</summary>
    class RectangleShape final : public Shape
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Rectangle"; }

        /// <summary>圆角半径（0 = 直角）。</summary>
        Int32 CornerRadius = 0;

        /// <summary>测量：使用显式尺寸，未指定时给 100×60。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 width = DesiredWidth > 0 ? DesiredWidth : 100;
            const Int32 height = DesiredHeight > 0 ? DesiredHeight : 60;
            return UiSize(width, height);
        }

        /// <summary>渲染。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Transform.IsIdentity() && Transform.IsAxisAligned())
            {
                if (HasFill())
                {
                    if (CornerRadius > 0)
                    {
                        if (AntiAlias)
                        {
                            context.FillRoundedRectangleAA(finalRect, Fill, CornerRadius);
                        }
                        else
                        {
                            context.FillRoundedRectangle(finalRect, Fill, CornerRadius);
                        }
                    }
                    else
                    {
                        context.FillRectangle(finalRect, Fill);
                    }
                }
                if (HasStroke())
                {
                    if (CornerRadius > 0)
                    {
                        context.DrawRoundedRectangleOutline(finalRect, Stroke, CornerRadius,
                                                            StrokeThickness);
                    }
                    else
                    {
                        context.DrawRectangleOutline(finalRect, Stroke);
                    }
                }
                return;
            }

            Collections::List<GuiPointF> local;
            GuiGeometry::RoundedRectPoints(UiRect(0, 0, finalRect.Width, finalRect.Height),
                                           CornerRadius, 4, local);
            RenderPoints(context, local, true);
        }
    };

    /// <summary>椭圆。</summary>
    class EllipseShape final : public Shape
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Ellipse"; }

        /// <summary>多边形近似段数。</summary>
        Int32 Segments = 32;

        /// <summary>测量。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 width = DesiredWidth > 0 ? DesiredWidth : 60;
            const Int32 height = DesiredHeight > 0 ? DesiredHeight : 60;
            return UiSize(width, height);
        }

        /// <summary>渲染。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Transform.IsIdentity())
            {
                if (HasFill())
                {
                    if (AntiAlias)
                    {
                        context.FillEllipseAA(finalRect, Fill);
                    }
                    else
                    {
                        context.FillEllipse(finalRect, Fill);
                    }
                }
                if (HasStroke())
                {
                    Collections::List<GuiPointF> outline;
                    GuiGeometry::EllipsePoints(UiRect(0, 0, finalRect.Width, finalRect.Height),
                                               Segments, outline);
                    RenderPoints(context, outline, true);
                }
                return;
            }
            Collections::List<GuiPointF> local;
            GuiGeometry::EllipsePoints(UiRect(0, 0, finalRect.Width, finalRect.Height), Segments,
                                       local);
            RenderPoints(context, local, true);
        }
    };

    /// <summary>线段。</summary>
    class LineShape final : public Shape
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Line"; }

        /// <summary>起点坐标（相对元素左上角）。</summary>
        Int32 X1 = 0;
        /// <summary>起点 Y。</summary>
        Int32 Y1 = 0;
        /// <summary>终点 X（-1 表示元素右下角）。</summary>
        Int32 X2 = -1;
        /// <summary>终点 Y（-1 表示元素右下角）。</summary>
        Int32 Y2 = -1;

        /// <summary>测量。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(DesiredWidth > 0 ? DesiredWidth : 100,
                          DesiredHeight > 0 ? DesiredHeight : 1);
        }

        /// <summary>渲染。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 x2 = X2 < 0 ? finalRect.Width : X2;
            const Int32 y2 = Y2 < 0 ? finalRect.Height : Y2;
            const GuiPointF from = MapPoint(static_cast<Float32>(X1), static_cast<Float32>(Y1));
            const GuiPointF to = MapPoint(static_cast<Float32>(x2), static_cast<Float32>(y2));
            StrokeSegment(context,
                          UiPoint(static_cast<Int32>(std::lround(from.X)),
                                  static_cast<Int32>(std::lround(from.Y))),
                          UiPoint(static_cast<Int32>(std::lround(to.X)),
                                  static_cast<Int32>(std::lround(to.Y))),
                          Stroke.A != 0 ? Stroke : Fill, StrokeThickness);
        }
    };

    /// <summary>多边形（填充 + 描边）。</summary>
    class PolygonShape final : public Shape
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Polygon"; }

        /// <summary>顶点（局部坐标）。</summary>
        Collections::List<GuiPointF> Points;

        /// <summary>测量：取顶点包围盒。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (Points.IsEmpty()) { return UiSize(0, 0); }
            Float32 maxX = Points[0].X;
            Float32 maxY = Points[0].Y;
            for (SizeType i = 1; i < Points.Count(); ++i)
            {
                maxX = Points[i].X > maxX ? Points[i].X : maxX;
                maxY = Points[i].Y > maxY ? Points[i].Y : maxY;
            }
            return UiSize(static_cast<Int32>(std::lround(maxX)),
                          static_cast<Int32>(std::lround(maxY)));
        }

        /// <summary>渲染。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            RenderPoints(context, Points, true);
        }
    };

    /// <summary>折线（只描边）。</summary>
    class PolylineShape final : public Shape
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Polyline"; }

        /// <summary>顶点（局部坐标）。</summary>
        Collections::List<GuiPointF> Points;

        /// <summary>测量。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (Points.IsEmpty()) { return UiSize(0, 0); }
            Float32 maxX = Points[0].X;
            Float32 maxY = Points[0].Y;
            for (SizeType i = 1; i < Points.Count(); ++i)
            {
                maxX = Points[i].X > maxX ? Points[i].X : maxX;
                maxY = Points[i].Y > maxY ? Points[i].Y : maxY;
            }
            return UiSize(static_cast<Int32>(std::lround(maxX)),
                          static_cast<Int32>(std::lround(maxY)));
        }

        /// <summary>渲染。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            RenderPoints(context, Points, false);
        }
    };

    /// <summary>
    /// 路径：支持 M/L/H/V/C/Q/Z（大小写皆可）的简版几何路径。
    /// </summary>
    /// <remarks>
    /// 仅支持单一路径数据字符串；不支持圆弧 A、圆弧参数化与填充规则切换。
    /// 曲线按固定 16 段展平，足够界面图标与装饰图形使用。
    /// </remarks>
    class PathShape final : public Shape
    {
    public:
        /// <summary>路径数据（如 "M0,0 L100,0 L50,80 Z"）。</summary>
        String Data;

        /// <summary>每条曲线的展平段数。</summary>
        Int32 CurveSegments = 16;

        /// <summary>测量：按路径点包围盒；解析失败时为 0×0。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            Collections::List<GuiPointF> points;
            Collections::List<bool> closedFlags;
            if (!Parse(points, closedFlags) || points.IsEmpty()) { return UiSize(0, 0); }
            Float32 maxX = points[0].X;
            Float32 maxY = points[0].Y;
            for (SizeType i = 1; i < points.Count(); ++i)
            {
                maxX = points[i].X > maxX ? points[i].X : maxX;
                maxY = points[i].Y > maxY ? points[i].Y : maxY;
            }
            return UiSize(static_cast<Int32>(std::lround(maxX)),
                          static_cast<Int32>(std::lround(maxY)));
        }

        /// <summary>渲染。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            Collections::List<GuiPointF> points;
            Collections::List<bool> closedFlags;
            if (!Parse(points, closedFlags) || points.IsEmpty()) { return; }

            // 解析结果用「闭合标志」分隔子路径：同一子路径内相邻绘制
            SizeType start = 0;
            for (SizeType i = 0; i < points.Count(); ++i)
            {
                const bool isLast = (i + 1 == points.Count());
                if (!isLast && !closedFlags[i + 1]) { continue; }
                Collections::List<GuiPointF> sub;
                for (SizeType k = start; k <= i; ++k) { sub.PushBack(points[k]); }
                RenderPoints(context, sub, closedFlags[start]);
                start = i + 1;
            }
        }

    private:
        /// <summary>解析路径数据；closedFlags[i] 表示「第 i 个点是否是所在子路径的起点且闭合」。</summary>
        bool Parse(Collections::List<GuiPointF>& points, Collections::List<bool>& closedFlags) const
        {
            points.Clear();
            closedFlags.Clear();
            if (Data.IsEmpty()) { return false; }

            const char* cursor = Data.CStr();
            GuiPointF current{0.0f, 0.0f};
            GuiPointF figureStart{0.0f, 0.0f};
            char command = 0;
            SizeType figureStartIndex = 0;
            bool hasFigure = false;

            const auto skipSeparators = [&]()
            {
                while (*cursor == ' ' || *cursor == ',' || *cursor == '\t' || *cursor == '\n' ||
                       *cursor == '\r')
                {
                    ++cursor;
                }
            };
            const auto readNumber = [&](Float32& value) -> bool
            {
                skipSeparators();
                char* end = nullptr;
                const Float32 parsed = std::strtof(cursor, &end);
                if (end == cursor) { return false; }
                value = parsed;
                cursor = end;
                return true;
            };
            const auto pushPoint = [&](Float32 x, Float32 y)
            {
                if (!hasFigure)
                {
                    hasFigure = true;
                    figureStartIndex = points.Count();
                    figureStart = GuiPointF{x, y};
                }
                points.PushBack(GuiPointF{x, y});
                closedFlags.PushBack(false);
            };

            while (*cursor != '\0')
            {
                skipSeparators();
                if (*cursor == '\0') { break; }
                const char letter = *cursor;
                if ((letter >= 'A' && letter <= 'Z') || (letter >= 'a' && letter <= 'z'))
                {
                    command = letter;
                    ++cursor;
                }
                else if (command == 0)
                {
                    return false;
                }

                const bool relative = command >= 'a' && command <= 'z';
                const char upper = static_cast<char>(relative ? command - 'a' + 'A' : command);
                switch (upper)
                {
                case 'M':
                {
                    Float32 x = 0.0f;
                    Float32 y = 0.0f;
                    if (!readNumber(x) || !readNumber(y)) { return false; }
                    if (relative) { x += current.X; y += current.Y; }
                    current = GuiPointF{x, y};
                    hasFigure = true;
                    figureStartIndex = points.Count();
                    figureStart = current;
                    points.PushBack(current);
                    closedFlags.PushBack(false);
                    command = relative ? 'l' : 'L';
                    break;
                }
                case 'L':
                {
                    Float32 x = 0.0f;
                    Float32 y = 0.0f;
                    if (!readNumber(x) || !readNumber(y)) { return false; }
                    if (relative) { x += current.X; y += current.Y; }
                    current = GuiPointF{x, y};
                    pushPoint(x, y);
                    break;
                }
                case 'H':
                {
                    Float32 x = 0.0f;
                    if (!readNumber(x)) { return false; }
                    if (relative) { x += current.X; }
                    current = GuiPointF{x, current.Y};
                    pushPoint(current.X, current.Y);
                    break;
                }
                case 'V':
                {
                    Float32 y = 0.0f;
                    if (!readNumber(y)) { return false; }
                    if (relative) { y += current.Y; }
                    current = GuiPointF{current.X, y};
                    pushPoint(current.X, current.Y);
                    break;
                }
                case 'Q':
                {
                    Float32 cx = 0.0f;
                    Float32 cy = 0.0f;
                    Float32 x = 0.0f;
                    Float32 y = 0.0f;
                    if (!readNumber(cx) || !readNumber(cy) || !readNumber(x) || !readNumber(y))
                    {
                        return false;
                    }
                    if (relative)
                    {
                        cx += current.X;
                        cy += current.Y;
                        x += current.X;
                        y += current.Y;
                    }
                    const GuiPointF from = current;
                    Collections::List<GuiPointF> curve;
                    GuiGeometry::QuadraticTo(from, GuiPointF{cx, cy}, GuiPointF{x, y},
                                             CurveSegments, curve);
                    for (SizeType i = 0; i < curve.Count(); ++i)
                    {
                        pushPoint(curve[i].X, curve[i].Y);
                    }
                    current = GuiPointF{x, y};
                    break;
                }
                case 'C':
                {
                    Float32 c0x = 0.0f;
                    Float32 c0y = 0.0f;
                    Float32 c1x = 0.0f;
                    Float32 c1y = 0.0f;
                    Float32 x = 0.0f;
                    Float32 y = 0.0f;
                    if (!readNumber(c0x) || !readNumber(c0y) || !readNumber(c1x) ||
                        !readNumber(c1y) || !readNumber(x) || !readNumber(y))
                    {
                        return false;
                    }
                    if (relative)
                    {
                        c0x += current.X;
                        c0y += current.Y;
                        c1x += current.X;
                        c1y += current.Y;
                        x += current.X;
                        y += current.Y;
                    }
                    const GuiPointF from = current;
                    Collections::List<GuiPointF> curve;
                    GuiGeometry::CubicTo(from, GuiPointF{c0x, c0y}, GuiPointF{c1x, c1y},
                                         GuiPointF{x, y}, CurveSegments, curve);
                    for (SizeType i = 0; i < curve.Count(); ++i)
                    {
                        pushPoint(curve[i].X, curve[i].Y);
                    }
                    current = GuiPointF{x, y};
                    break;
                }
                case 'Z':
                {
                    if (hasFigure && figureStartIndex < closedFlags.Count())
                    {
                        closedFlags[figureStartIndex] = true;
                    }
                    current = figureStart;
                    hasFigure = false;
                    break;
                }
                default:
                    return false;
                }
                if (*cursor != '\0')
                {
                    skipSeparators();
                    const char next = *cursor;
                    if (!((next >= 'A' && next <= 'Z') || (next >= 'a' && next <= 'z') ||
                          next == '-' || next == '+' || next == '.' ||
                          (next >= '0' && next <= '9')))
                    {
                        return false;
                    }
                }
            }
            return !points.IsEmpty();
        }
    };

    // ========================================================================
    //  ArcShape / PieShape —— 圆弧与扇形
    // ========================================================================

    /// <summary>圆弧：按起始角与扫掠角绘制椭圆弧（填充时闭合弦）。</summary>
    class ArcShape final : public Shape
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ArcShape"; }

        /// <summary>起始角（度；0 = 3 点钟方向，顺时针为正）。</summary>
        double StartAngle = 0.0;
        /// <summary>扫掠角（度；自动钳制到 -360..360）。</summary>
        double SweepAngle = 90.0;

        /// <summary>测量：默认 100×100。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(100, 100);
        }

        /// <summary>渲染圆弧。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            BuildArcPoints(StartAngle, SweepAngle, points);
            RenderPoints(context, points, HasFill());
        }

    private:
        /// <summary>生成局部坐标下的圆弧点（末尾追加中心用于填充时由调用方决定）。</summary>
        /// <param name="startAngle">起始角。</param>
        /// <param name="sweepAngle">扫掠角。</param>
        /// <param name="output">输出点。</param>
        void BuildArcPoints(double startAngle, double sweepAngle,
                            Collections::List<GuiPointF>& output) const
        {
            output.Clear();
            if (finalRect.Width <= 0 || finalRect.Height <= 0) { return; }
            if (sweepAngle > 360.0) { sweepAngle = 360.0; }
            if (sweepAngle < -360.0) { sweepAngle = -360.0; }
            if (sweepAngle > -0.01 && sweepAngle < 0.01) { return; }
            Int32 segments = static_cast<Int32>(std::fabs(sweepAngle) / 2.0) + 1;
            if (segments < 2) { segments = 2; }
            if (segments > 256) { segments = 256; }
            constexpr double pi = 3.14159265358979323846;
            const Float32 centerX = static_cast<Float32>(finalRect.Width) * 0.5f;
            const Float32 centerY = static_cast<Float32>(finalRect.Height) * 0.5f;
            const Float32 radiusX = centerX;
            const Float32 radiusY = centerY;
            for (Int32 index = 0; index <= segments; ++index)
            {
                const double angle =
                    (startAngle + sweepAngle * static_cast<double>(index) /
                                      static_cast<double>(segments)) *
                    pi / 180.0;
                GuiPointF point;
                point.X = centerX + radiusX * static_cast<Float32>(std::cos(angle));
                point.Y = centerY + radiusY * static_cast<Float32>(std::sin(angle));
                output.PushBack(point);
            }
        }

        /// <summary>复用的弧点缓冲。</summary>
        Collections::List<GuiPointF> points;
    };

    /// <summary>扇形：圆弧 + 中心点闭合，用于饼图/仪表。</summary>
    class PieShape final : public Shape
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "PieShape"; }

        /// <summary>起始角（度；0 = 3 点钟方向，顺时针为正）。</summary>
        double StartAngle = 0.0;
        /// <summary>扫掠角（度；自动钳制到 -360..360）。</summary>
        double SweepAngle = 90.0;

        /// <summary>测量：默认 100×100。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(100, 100);
        }

        /// <summary>渲染扇形。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            points.Clear();
            if (finalRect.Width <= 0 || finalRect.Height <= 0) { return; }
            double sweep = SweepAngle;
            if (sweep > 360.0) { sweep = 360.0; }
            if (sweep < -360.0) { sweep = -360.0; }
            if (sweep > -0.01 && sweep < 0.01) { return; }
            Int32 segments = static_cast<Int32>(std::fabs(sweep) / 2.0) + 1;
            if (segments < 2) { segments = 2; }
            if (segments > 256) { segments = 256; }
            constexpr double pi = 3.14159265358979323846;
            const Float32 centerX = static_cast<Float32>(finalRect.Width) * 0.5f;
            const Float32 centerY = static_cast<Float32>(finalRect.Height) * 0.5f;
            for (Int32 index = 0; index <= segments; ++index)
            {
                const double angle =
                    (StartAngle + sweep * static_cast<double>(index) /
                                      static_cast<double>(segments)) *
                    pi / 180.0;
                GuiPointF point;
                point.X = centerX + centerX * static_cast<Float32>(std::cos(angle));
                point.Y = centerY + centerY * static_cast<Float32>(std::sin(angle));
                points.PushBack(point);
            }
            GuiPointF center;
            center.X = centerX;
            center.Y = centerY;
            points.PushBack(center);
            RenderPoints(context, points, true);
        }

    private:
        /// <summary>复用的扇形点缓冲。</summary>
        Collections::List<GuiPointF> points;
    };

    /// <summary>图片控件（对应 WPF Image）。</summary>
    class Image final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Image"; }

        /// <summary>图像源（0xAARRGGBB）；生命周期由调用方保证。</summary>
        const Imaging::Image<UInt32>* Source = nullptr;
        /// <summary>拉伸模式。</summary>
        GuiStretch Stretch = GuiStretch::Uniform;
        /// <summary>染色（白 = 原样）。</summary>
        Drawing::Color Tint = Drawing::Color::FromArgb(0xFFFFFFFFu);
        /// <summary>仅支持缩放/平移；旋转与斜切会被忽略（软件采样器只能轴对齐）。</summary>
        GuiTransform Transform;

        /// <summary>测量：未指定尺寸时取源图尺寸。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (DesiredWidth > 0 && DesiredHeight > 0)
            {
                return UiSize(DesiredWidth, DesiredHeight);
            }
            if (Source != nullptr)
            {
                const Int32 width = DesiredWidth > 0 ? DesiredWidth
                                                     : static_cast<Int32>(Source->Width());
                const Int32 height = DesiredHeight > 0 ? DesiredHeight
                                                       : static_cast<Int32>(Source->Height());
                return UiSize(width, height);
            }
            return UiSize(DesiredWidth > 0 ? DesiredWidth : 0,
                          DesiredHeight > 0 ? DesiredHeight : 0);
        }

        /// <summary>渲染。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Source == nullptr || Source->Width() == 0 || Source->Height() == 0)
            {
                return;
            }
            const Int32 sourceWidth = static_cast<Int32>(Source->Width());
            const Int32 sourceHeight = static_cast<Int32>(Source->Height());

            UiRect destination = finalRect;
            switch (Stretch)
            {
            case GuiStretch::None:
                destination = UiRect(finalRect.X, finalRect.Y, sourceWidth, sourceHeight);
                break;
            case GuiStretch::Fill:
                break;
            case GuiStretch::Uniform:
            case GuiStretch::UniformToFill:
            {
                if (finalRect.Width <= 0 || finalRect.Height <= 0) { return; }
                const Float32 scaleX = static_cast<Float32>(finalRect.Width) /
                                       static_cast<Float32>(sourceWidth);
                const Float32 scaleY = static_cast<Float32>(finalRect.Height) /
                                       static_cast<Float32>(sourceHeight);
                const Float32 scale = Stretch == GuiStretch::Uniform
                                          ? (scaleX < scaleY ? scaleX : scaleY)
                                          : (scaleX > scaleY ? scaleX : scaleY);
                const Int32 width = static_cast<Int32>(static_cast<Float32>(sourceWidth) * scale + 0.5f);
                const Int32 height = static_cast<Int32>(static_cast<Float32>(sourceHeight) * scale + 0.5f);
                const Int32 x = finalRect.X + (finalRect.Width - width) / 2;
                const Int32 y = finalRect.Y + (finalRect.Height - height) / 2;
                destination = UiRect(x, y, width, height);
                break;
            }
            default:
                break;
            }

            destination.X += static_cast<Int32>(std::lround(Transform.OffsetX));
            destination.Y += static_cast<Int32>(std::lround(Transform.OffsetY));
            if (Transform.M11 != 1.0f || Transform.M22 != 1.0f)
            {
                destination.Width = static_cast<Int32>(
                    static_cast<Float32>(destination.Width) * Transform.M11 + 0.5f);
                destination.Height = static_cast<Int32>(
                    static_cast<Float32>(destination.Height) * Transform.M22 + 0.5f);
            }
            context.DrawImage(destination, Source->Data(), sourceWidth, sourceHeight, Tint);
        }
    };

    // ========================================================================
    //  NinePatchImage —— 九宫格图片
    // ========================================================================

    /// <summary>九宫格图片：四角保持原尺寸，四边与中心随控件拉伸。</summary>
    class NinePatchImage final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "NinePatchImage"; }

        /// <summary>图像源（0xAARRGGBB）；生命周期由调用方保证。</summary>
        const Imaging::Image<UInt32>* Source = nullptr;
        /// <summary>左侧边框宽度（源像素）。</summary>
        Int32 Left = 8;
        /// <summary>上侧边框高度（源像素）。</summary>
        Int32 Top = 8;
        /// <summary>右侧边框宽度（源像素）。</summary>
        Int32 Right = 8;
        /// <summary>下侧边框高度（源像素）。</summary>
        Int32 Bottom = 8;
        /// <summary>整体染色（白 = 原样）。</summary>
        Drawing::Color Tint = Drawing::Color::FromArgb(0xFFFFFFFFu);

        /// <summary>测量：未指定尺寸时取源图尺寸。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (Source == nullptr)
            {
                return UiSize(DesiredWidth > 0 ? DesiredWidth : 0,
                              DesiredHeight > 0 ? DesiredHeight : 0);
            }
            const Int32 width = DesiredWidth > 0 ? DesiredWidth
                                                 : static_cast<Int32>(Source->Width());
            const Int32 height = DesiredHeight > 0 ? DesiredHeight
                                                   : static_cast<Int32>(Source->Height());
            return UiSize(width, height);
        }

        /// <summary>渲染九个切片（角落原尺寸，边与中心拉伸）。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Source == nullptr || finalRect.Width <= 0 || finalRect.Height <= 0)
            {
                return;
            }
            const Int32 sourceWidth = static_cast<Int32>(Source->Width());
            const Int32 sourceHeight = static_cast<Int32>(Source->Height());
            if (sourceWidth <= 0 || sourceHeight <= 0) { return; }

            Int32 left = Left < 0 ? 0 : Left;
            if (left > sourceWidth) { left = sourceWidth; }
            Int32 right = Right < 0 ? 0 : Right;
            if (right > sourceWidth - left) { right = sourceWidth - left; }
            Int32 top = Top < 0 ? 0 : Top;
            if (top > sourceHeight) { top = sourceHeight; }
            Int32 bottom = Bottom < 0 ? 0 : Bottom;
            if (bottom > sourceHeight - top) { bottom = sourceHeight - top; }
            const Int32 sourceMiddleX = sourceWidth - left - right;
            const Int32 sourceMiddleY = sourceHeight - top - bottom;

            const Int32 destinationWidth = finalRect.Width;
            const Int32 destinationHeight = finalRect.Height;
            Int32 destinationLeft = left;
            if (destinationLeft > destinationWidth) { destinationLeft = destinationWidth; }
            Int32 destinationRight = right;
            if (destinationRight > destinationWidth - destinationLeft)
            {
                destinationRight = destinationWidth - destinationLeft;
            }
            Int32 destinationTop = top;
            if (destinationTop > destinationHeight) { destinationTop = destinationHeight; }
            Int32 destinationBottom = bottom;
            if (destinationBottom > destinationHeight - destinationTop)
            {
                destinationBottom = destinationHeight - destinationTop;
            }
            const Int32 destinationMiddleX =
                destinationWidth - destinationLeft - destinationRight;
            const Int32 destinationMiddleY =
                destinationHeight - destinationTop - destinationBottom;

            const Int32 sourceXs[3] = {0, left, left + sourceMiddleX};
            const Int32 sourceWs[3] = {left, sourceMiddleX, right};
            const Int32 sourceYs[3] = {0, top, top + sourceMiddleY};
            const Int32 sourceHs[3] = {top, sourceMiddleY, bottom};
            const Int32 destinationXs[3] = {finalRect.X, finalRect.X + destinationLeft,
                                            finalRect.X + destinationLeft + destinationMiddleX};
            const Int32 destinationWs[3] = {destinationLeft, destinationMiddleX,
                                            destinationRight};
            const Int32 destinationYs[3] = {finalRect.Y, finalRect.Y + destinationTop,
                                            finalRect.Y + destinationTop + destinationMiddleY};
            const Int32 destinationHs[3] = {destinationTop, destinationMiddleY,
                                            destinationBottom};

            for (Int32 row = 0; row < 3; ++row)
            {
                for (Int32 column = 0; column < 3; ++column)
                {
                    DrawSlice(context, sourceXs[column], sourceYs[row], sourceWs[column],
                              sourceHs[row], destinationXs[column], destinationYs[row],
                              destinationWs[column], destinationHs[row]);
                }
            }
        }

    private:
        /// <summary>复制一个源切片并绘制到目标矩形。</summary>
        void DrawSlice(RenderContext& context, Int32 sourceX, Int32 sourceY, Int32 sourceWidth,
                       Int32 sourceHeight, Int32 destinationX, Int32 destinationY,
                       Int32 destinationWidth, Int32 destinationHeight) const
        {
            if (sourceWidth <= 0 || sourceHeight <= 0 || destinationWidth <= 0 ||
                destinationHeight <= 0)
            {
                return;
            }
            Imaging::Image<UInt32> slice(static_cast<SizeType>(sourceWidth),
                                         static_cast<SizeType>(sourceHeight), 0u);
            for (Int32 y = 0; y < sourceHeight; ++y)
            {
                const UInt32* sourceRow = Source->Row(static_cast<SizeType>(sourceY + y));
                UInt32* sliceRow = slice.Row(static_cast<SizeType>(y));
                for (Int32 x = 0; x < sourceWidth; ++x)
                {
                    sliceRow[x] = sourceRow[sourceX + x];
                }
            }
            context.DrawImage(
                UiRect(destinationX, destinationY, destinationWidth, destinationHeight),
                slice.Data(), sourceWidth, sourceHeight, Tint);
        }
    };
}  // namespace ASL::Gui
