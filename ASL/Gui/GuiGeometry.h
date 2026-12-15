#pragma once

// ============================================================================
//  ASL/Gui/GuiGeometry.h
//  GUI 几何工具：2D 仿射变换、多边形三角化、贝塞尔展平
//
//  为什么单独成层
//  --------------------------------------------------------------------------
//  * 软件光栅器只认「轴对齐矩形 / 椭圆 / 多边形」，旋转、斜切、Path 曲线都要
//    先落到这些原语上，几何换算集中在这里，Shape 控件只负责声明形状；
//  * GPU 后端没有多边形填充原语（只有四边形），靠三角化 + 三角形四边形化
//    复用同一条管线，因此三角化必须与软件路径共用同一份实现，避免两边不一致。
// ============================================================================

#include "GuiPrimitives.h"

#include "../Collections/List.h"
#include "../Core/Types.h"

#include <cmath>

namespace ASL::Gui
{
    /// <summary>2D 仿射变换（WPF RenderTransform 的矩阵部分）。</summary>
    /// <remarks>
    /// 行主序 2×3：[M11 M12; M21 M22] + 平移。与 WPF 的 Matrix 字段同名，
    /// 方便照着文档写：X' = X*M11 + Y*M21 + OffsetX，Y' = X*M12 + Y*M22 + OffsetY。
    /// </remarks>
    struct GuiTransform
    {
        /// <summary>X 方向对 X 的系数。</summary>
        Float32 M11 = 1.0f;
        /// <summary>X 方向对 Y 的系数。</summary>
        Float32 M12 = 0.0f;
        /// <summary>Y 方向对 X 的系数。</summary>
        Float32 M21 = 0.0f;
        /// <summary>Y 方向对 Y 的系数。</summary>
        Float32 M22 = 1.0f;
        /// <summary>X 平移。</summary>
        Float32 OffsetX = 0.0f;
        /// <summary>Y 平移。</summary>
        Float32 OffsetY = 0.0f;

        /// <summary>单位变换。</summary>
        [[nodiscard]] static GuiTransform Identity() noexcept { return GuiTransform(); }

        /// <summary>平移。</summary>
        /// <param name="x">X 位移。</param>
        /// <param name="y">Y 位移。</param>
        /// <returns>变换。</returns>
        [[nodiscard]] static GuiTransform Translate(Float32 x, Float32 y) noexcept
        {
            GuiTransform result;
            result.OffsetX = x;
            result.OffsetY = y;
            return result;
        }

        /// <summary>缩放。</summary>
        /// <param name="x">X 倍率。</param>
        /// <param name="y">Y 倍率。</param>
        /// <returns>变换。</returns>
        [[nodiscard]] static GuiTransform Scale(Float32 x, Float32 y) noexcept
        {
            GuiTransform result;
            result.M11 = x;
            result.M22 = y;
            return result;
        }

        /// <summary>绕原点旋转（角度制，正值为屏幕坐标下的顺时针）。</summary>
        /// <param name="degrees">角度。</param>
        /// <returns>变换。</returns>
        [[nodiscard]] static GuiTransform Rotate(Float32 degrees) noexcept
        {
            const Float32 radians = degrees * 3.14159265358979323846f / 180.0f;
            const Float32 cosine = std::cos(radians);
            const Float32 sine = std::sin(radians);
            GuiTransform result;
            result.M11 = cosine;
            result.M12 = sine;
            result.M21 = -sine;
            result.M22 = cosine;
            return result;
        }

        /// <summary>绕指定点旋转。</summary>
        /// <param name="degrees">角度。</param>
        /// <param name="centerX">中心 X。</param>
        /// <param name="centerY">中心 Y。</param>
        /// <returns>变换。</returns>
        [[nodiscard]] static GuiTransform RotateAt(Float32 degrees, Float32 centerX,
                                                   Float32 centerY) noexcept
        {
            GuiTransform result = Rotate(degrees);
            result.OffsetX = centerX - (centerX * result.M11 + centerY * result.M21);
            result.OffsetY = centerY - (centerX * result.M12 + centerY * result.M22);
            return result;
        }

        /// <summary>是否为单位变换。</summary>
        [[nodiscard]] bool IsIdentity() const noexcept
        {
            return M11 == 1.0f && M12 == 0.0f && M21 == 0.0f && M22 == 1.0f &&
                   OffsetX == 0.0f && OffsetY == 0.0f;
        }

        /// <summary>是否含旋转/斜切（此时轴对齐原语必须降级为多边形）。</summary>
        [[nodiscard]] bool IsAxisAligned() const noexcept
        {
            return M12 == 0.0f && M21 == 0.0f;
        }

        /// <summary>组合：先应用 other，再应用自身。</summary>
        /// <param name="other">先应用的变换。</param>
        /// <returns>组合后的变换。</returns>
        [[nodiscard]] GuiTransform Then(const GuiTransform& other) const noexcept
        {
            GuiTransform result;
            result.M11 = M11 * other.M11 + M12 * other.M21;
            result.M12 = M11 * other.M12 + M12 * other.M22;
            result.M21 = M21 * other.M11 + M22 * other.M21;
            result.M22 = M21 * other.M12 + M22 * other.M22;
            result.OffsetX = OffsetX + M11 * other.OffsetX + M12 * other.OffsetY;
            result.OffsetY = OffsetY + M21 * other.OffsetX + M22 * other.OffsetY;
            return result;
        }

        /// <summary>变换一个点。</summary>
        /// <param name="x">输入 X。</param>
        /// <param name="y">输入 Y。</param>
        /// <param name="outX">输出 X。</param>
        /// <param name="outY">输出 Y。</param>
        void Apply(Float32 x, Float32 y, Float32& outX, Float32& outY) const noexcept
        {
            outX = x * M11 + y * M21 + OffsetX;
            outY = x * M12 + y * M22 + OffsetY;
        }

        /// <summary>变换矩形四个角并返回包围盒。</summary>
        /// <param name="rect">输入矩形。</param>
        /// <returns>变换后的包围盒（外扩到整数像素）。</returns>
        [[nodiscard]] UiRect ApplyToRect(const UiRect& rect) const noexcept
        {
            const Float32 xs[4] = {static_cast<Float32>(rect.X), static_cast<Float32>(rect.X + rect.Width),
                                   static_cast<Float32>(rect.X), static_cast<Float32>(rect.X + rect.Width)};
            const Float32 ys[4] = {static_cast<Float32>(rect.Y), static_cast<Float32>(rect.Y),
                                   static_cast<Float32>(rect.Y + rect.Height),
                                   static_cast<Float32>(rect.Y + rect.Height)};
            Float32 minX = 0.0f;
            Float32 minY = 0.0f;
            Float32 maxX = 0.0f;
            Float32 maxY = 0.0f;
            for (int i = 0; i < 4; ++i)
            {
                Float32 x = 0.0f;
                Float32 y = 0.0f;
                Apply(xs[i], ys[i], x, y);
                if (i == 0)
                {
                    minX = maxX = x;
                    minY = maxY = y;
                }
                else
                {
                    minX = x < minX ? x : minX;
                    minY = y < minY ? y : minY;
                    maxX = x > maxX ? x : maxX;
                    maxY = y > maxY ? y : maxY;
                }
            }
            const Int32 left = static_cast<Int32>(std::floor(minX));
            const Int32 top = static_cast<Int32>(std::floor(minY));
            const Int32 right = static_cast<Int32>(std::ceil(maxX));
            const Int32 bottom = static_cast<Int32>(std::ceil(maxY));
            return UiRect(left, top, right - left, bottom - top);
        }
    };

    /// <summary>浮点路径点（形状在变换前用浮点，避免累积取整误差）。</summary>
    struct GuiPointF
    {
        /// <summary>字段 <c>X</c>：保存所属类型的状态。</summary>
        Float32 X = 0.0f;
        /// <summary>字段 <c>Y</c>：保存所属类型的状态。</summary>
        Float32 Y = 0.0f;
    };

    /// <summary>几何算法集合。</summary>
    class GuiGeometry
    {
    public:
        /// <summary>构造 <c>GuiGeometry</c>：按参数初始化实例。</summary>
        GuiGeometry() = delete;

        /// <summary>多边形有向面积（正为顺时针，屏幕坐标下）。</summary>
        /// <param name="points">顶点。</param>
        /// <param name="count">顶点数。</param>
        /// <returns>面积的二倍。</returns>
        [[nodiscard]] static Float32 SignedArea2(const GuiPointF* points, SizeType count) noexcept
        {
            if (points == nullptr || count < 3) { return 0.0f; }
            Float32 sum = 0.0f;
            for (SizeType i = 0; i < count; ++i)
            {
                const GuiPointF& current = points[i];
                const GuiPointF& next = points[(i + 1) % count];
                sum += current.X * next.Y - next.X * current.Y;
            }
            return sum;
        }

        /// <summary>生成椭圆近似多边形。</summary>
        /// <param name="rect">包围矩形。</param>
        /// <param name="segments">段数（建议 16..64）。</param>
        /// <param name="output">输出顶点（追加写入）。</param>
        static void EllipsePoints(const UiRect& rect, Int32 segments,
                                  Collections::List<GuiPointF>& output)
        {
            const Int32 safeSegments = segments < 3 ? 3 : segments;
            const Float32 centerX = static_cast<Float32>(rect.X) + static_cast<Float32>(rect.Width) * 0.5f;
            const Float32 centerY = static_cast<Float32>(rect.Y) + static_cast<Float32>(rect.Height) * 0.5f;
            const Float32 radiusX = static_cast<Float32>(rect.Width) * 0.5f;
            const Float32 radiusY = static_cast<Float32>(rect.Height) * 0.5f;
            for (Int32 i = 0; i < safeSegments; ++i)
            {
                const Float32 angle = static_cast<Float32>(i) * 6.28318530718f /
                                      static_cast<Float32>(safeSegments);
                GuiPointF point;
                point.X = centerX + std::cos(angle) * radiusX;
                point.Y = centerY + std::sin(angle) * radiusY;
                output.PushBack(point);
            }
        }

        /// <summary>圆角矩形的多边形近似（每角 quarterSegments 段）。</summary>
        /// <param name="rect">矩形。</param>
        /// <param name="radius">圆角半径。</param>
        /// <param name="quarterSegments">每个圆角的段数。</param>
        /// <param name="output">输出顶点。</param>
        static void RoundedRectPoints(const UiRect& rect, Int32 radius, Int32 quarterSegments,
                                      Collections::List<GuiPointF>& output)
        {
            const Float32 maxRadius = static_cast<Float32>(rect.Width < rect.Height ? rect.Width : rect.Height) * 0.5f;
            const Float32 r = radius <= 0 ? 0.0f
                                          : (static_cast<Float32>(radius) < maxRadius
                                                 ? static_cast<Float32>(radius)
                                                 : maxRadius);
            if (r <= 0.0f)
            {
                output.PushBack(GuiPointF{static_cast<Float32>(rect.X), static_cast<Float32>(rect.Y)});
                output.PushBack(GuiPointF{static_cast<Float32>(rect.X + rect.Width), static_cast<Float32>(rect.Y)});
                output.PushBack(GuiPointF{static_cast<Float32>(rect.X + rect.Width),
                                          static_cast<Float32>(rect.Y + rect.Height)});
                output.PushBack(GuiPointF{static_cast<Float32>(rect.X), static_cast<Float32>(rect.Y + rect.Height)});
                return;
            }
            const Int32 segments = quarterSegments < 1 ? 1 : quarterSegments;
            const Float32 left = static_cast<Float32>(rect.X);
            const Float32 top = static_cast<Float32>(rect.Y);
            const Float32 right = static_cast<Float32>(rect.X + rect.Width);
            const Float32 bottom = static_cast<Float32>(rect.Y + rect.Height);
            struct Corner
            {
                Float32 CenterX;
                Float32 CenterY;
                Float32 StartAngle;
            };
            const Corner corners[4] = {
                {left + r, top + r, 3.14159265f},
                {right - r, top + r, 4.71238898f},
                {right - r, bottom - r, 0.0f},
                {left + r, bottom - r, 1.57079633f},
            };
            for (const Corner& corner : corners)
            {
                for (Int32 i = 0; i <= segments; ++i)
                {
                    const Float32 angle = corner.StartAngle +
                                          static_cast<Float32>(i) * 1.57079633f /
                                              static_cast<Float32>(segments);
                    GuiPointF point;
                    point.X = corner.CenterX + std::cos(angle) * r;
                    point.Y = corner.CenterY + std::sin(angle) * r;
                    output.PushBack(point);
                }
            }
        }

        /// <summary>二次贝塞尔展平为折线。</summary>
        /// <param name="p0">起点。</param>
        /// <param name="control">控制点。</param>
        /// <param name="p1">终点。</param>
        /// <param name="segments">段数。</param>
        /// <param name="output">输出顶点（不含起点，含终点）。</param>
        static void QuadraticTo(const GuiPointF& p0, const GuiPointF& control, const GuiPointF& p1,
                                Int32 segments, Collections::List<GuiPointF>& output)
        {
            const Int32 steps = segments < 2 ? 2 : segments;
            for (Int32 i = 1; i <= steps; ++i)
            {
                const Float32 t = static_cast<Float32>(i) / static_cast<Float32>(steps);
                const Float32 u = 1.0f - t;
                GuiPointF point;
                point.X = u * u * p0.X + 2.0f * u * t * control.X + t * t * p1.X;
                point.Y = u * u * p0.Y + 2.0f * u * t * control.Y + t * t * p1.Y;
                output.PushBack(point);
            }
        }

        /// <summary>三次贝塞尔展平为折线。</summary>
        /// <param name="p0">起点。</param>
        /// <param name="c0">控制 1。</param>
        /// <param name="c1">控制 2。</param>
        /// <param name="p1">终点。</param>
        /// <param name="segments">段数。</param>
        /// <param name="output">输出顶点（不含起点，含终点）。</param>
        static void CubicTo(const GuiPointF& p0, const GuiPointF& c0, const GuiPointF& c1,
                            const GuiPointF& p1, Int32 segments, Collections::List<GuiPointF>& output)
        {
            const Int32 steps = segments < 2 ? 2 : segments;
            for (Int32 i = 1; i <= steps; ++i)
            {
                const Float32 t = static_cast<Float32>(i) / static_cast<Float32>(steps);
                const Float32 u = 1.0f - t;
                const Float32 u2 = u * u;
                const Float32 t2 = t * t;
                GuiPointF point;
                point.X = u2 * u * p0.X + 3.0f * u2 * t * c0.X + 3.0f * u * t2 * c1.X + t2 * t * p1.X;
                point.Y = u2 * u * p0.Y + 3.0f * u2 * t * c0.Y + 3.0f * u * t2 * c1.Y + t2 * t * p1.Y;
                output.PushBack(point);
            }
        }

        /// <summary>
        /// 耳切法三角化简单多边形（支持凹多边形，逆/顺时针皆可）。
        /// </summary>
        /// <param name="points">顶点。</param>
        /// <param name="count">顶点数。</param>
        /// <param name="output">输出三角形顶点（3 个一组，追加写入）。</param>
        /// <returns>三角形个数。</returns>
        /// <remarks>
        /// 不做自交多边形的正确性保证（WPF 的 Path 也不保证）；顶点数超过 256 时
        /// 直接放弃返回 0，避免 UI 线程上出现 O(n²) 的坏输入。
        /// </remarks>
        static SizeType Triangulate(const GuiPointF* points, SizeType count,
                                    Collections::List<GuiPointF>& output)
        {
            if (points == nullptr || count < 3 || count > 256) { return 0; }

            Collections::List<SizeType> indices;
            const bool clockwise = SignedArea2(points, count) > 0.0f;
            for (SizeType i = 0; i < count; ++i)
            {
                indices.PushBack(clockwise ? i : count - 1 - i);
            }

            SizeType triangles = 0;
            Int32 guard = 0;
            while (indices.Count() > 3 && guard < 1024)
            {
                ++guard;
                bool clipped = false;
                for (SizeType i = 0; i < indices.Count(); ++i)
                {
                    const SizeType previous = indices[(i + indices.Count() - 1) % indices.Count()];
                    const SizeType current = indices[i];
                    const SizeType next = indices[(i + 1) % indices.Count()];
                    const GuiPointF& a = points[previous];
                    const GuiPointF& b = points[current];
                    const GuiPointF& c = points[next];
                    if (!IsConvex(a, b, c)) { continue; }

                    bool blocked = false;
                    for (SizeType k = 0; k < indices.Count(); ++k)
                    {
                        const SizeType test = indices[k];
                        if (test == previous || test == current || test == next) { continue; }
                        if (PointInTriangle(points[test], a, b, c))
                        {
                            blocked = true;
                            break;
                        }
                    }
                    if (blocked) { continue; }

                    output.PushBack(a);
                    output.PushBack(b);
                    output.PushBack(c);
                    ++triangles;
                    indices.RemoveAt(static_cast<Int32>(i));
                    clipped = true;
                    break;
                }
                if (!clipped)
                {
                    // 退化/自交：退化成扇形，保证「能画出来」而不是整块丢失
                    for (SizeType i = 1; i + 1 < indices.Count(); ++i)
                    {
                        output.PushBack(points[indices[0]]);
                        output.PushBack(points[indices[i]]);
                        output.PushBack(points[indices[i + 1]]);
                        ++triangles;
                    }
                    return triangles;
                }
            }
            if (indices.Count() == 3)
            {
                output.PushBack(points[indices[0]]);
                output.PushBack(points[indices[1]]);
                output.PushBack(points[indices[2]]);
                ++triangles;
            }
            return triangles;
        }

        /// <summary>点是否在三角形内（含边界，重心坐标法）。</summary>
        [[nodiscard]] static bool PointInTriangle(const GuiPointF& point, const GuiPointF& a,
                                                  const GuiPointF& b, const GuiPointF& c) noexcept
        {
            const Float32 d1 = Cross(a, b, point);
            const Float32 d2 = Cross(b, c, point);
            const Float32 d3 = Cross(c, a, point);
            const bool hasNegative = d1 < 0.0f || d2 < 0.0f || d3 < 0.0f;
            const bool hasPositive = d1 > 0.0f || d2 > 0.0f || d3 > 0.0f;
            return !(hasNegative && hasPositive);
        }

    private:
        /// <summary>叉积（用于凸性判定）。</summary>
        [[nodiscard]] static Float32 Cross(const GuiPointF& a, const GuiPointF& b,
                                           const GuiPointF& c) noexcept
        {
            return (b.X - a.X) * (c.Y - a.Y) - (b.Y - a.Y) * (c.X - a.X);
        }

        /// <summary>三点是否构成凸角（按顺时针整理后的判定）。</summary>
        [[nodiscard]] static bool IsConvex(const GuiPointF& a, const GuiPointF& b,
                                           const GuiPointF& c) noexcept
        {
            return Cross(a, b, c) > 0.0f;
        }
    };
}  // namespace ASL::Gui
