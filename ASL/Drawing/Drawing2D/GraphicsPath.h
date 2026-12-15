#pragma once

// ============================================================================
//  ASL/Drawing/Drawing2D/GraphicsPath.h
//  图形路径 —— 对应 System.Drawing.Drawing2D.GraphicsPath
//
//  支持
//  --------------------------------------------------------------------------
//  * 直线、折线、矩形、椭圆、圆弧、扇形、三次贝塞尔、多边形
//  * 基数样条（AddCurve / AddClosedCurve，tension = 0.5 即 Catmull-Rom）
//  * 图元序列（StartFigure / CloseFigure），填充模式（Alternate / Winding）
//  * 展开（Flatten）：把贝塞尔细分成折线，供扫描线填充使用
//  * 可见性判定（IsVisible）、仿射变换（Transform）、近似加粗（Widen）
//  * 路径拼接与整体替换（AddPath / Assign）
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 没有 AddString 与路径渐变画刷；
//  * 坐标是 Float32，填充时按四舍五入落到像素网格；
//  * Widen 只做偏移轮廓的近似，不做布尔求并（见方法说明）。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Collections/List.h"
#include "../Primitives.h"
#include "Matrix.h"

#include <cmath>

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing::Drawing2D
{
    /// <summary>类型 <c>FillMode</c>：职责与用法见下列公开成员。</summary>
    enum class FillMode : UInt8
    {
        /// <summary>枚举值 <c>Alternate</c>。</summary>
        Alternate = 0,
        /// <summary>枚举值 <c>Winding</c>。</summary>
        Winding = 1
    };

    /// <summary>路径点类型（与 .NET 的 PathPointType 对齐的子集）</summary>
    enum class PathPointType : UInt8
    {
        /// <summary>枚举值 <c>Start</c>。</summary>
        Start = 0,
        /// <summary>枚举值 <c>Line</c>。</summary>
        Line = 1,
        /// <summary>枚举值 <c>Bezier</c>。</summary>
        Bezier = 3,
        /// <summary>枚举值 <c>Bezier3</c>。</summary>
        Bezier3 = 3,
        /// <summary>枚举值 <c>CloseSubpath</c>。</summary>
        CloseSubpath = 0x80
    };

    /// <summary>一条由若干图元组成的 2D 路径，可描边也可填充。</summary>
    /// <remarks>
    /// <para><b>精度</b>：曲线（<c>AddCurve</c> / <c>AddClosedCurve</c>）以三次贝塞尔表示，
    /// <c>Flatten</c> 对每条贝塞尔固定采样 16 段，即每个控制点区间输出 16 个折线顶点；
    /// 椭圆与扇形固定 32 段、<c>AddArc</c> 固定 24 段。采样是均匀参数采样而非按曲率自适应，
    /// 因此大半径或高张力曲线的弦高误差会随尺度线性增长。</para>
    /// <para><b>可见性</b>：<c>IsVisible</c> 先 <c>Flatten</c>，再对每个图元按"隐式闭合"的
    /// 多边形做射线法判定，复杂度 O(段数)：一次调用会遍历全部展平后的边，
    /// 逐像素做命中测试时应先把路径缓存成位图或改用 <c>Region</c>。</para>
    /// <para><b>加粗</b>：<c>Widen</c> 用偏移 + 半圆端帽拼出一条近似轮廓，
    /// 顶点处只做平均法线斜接（等效于固定斜切），既不处理自交也不与自身求并，
    /// 得到的闭合路径可以直接交给 <c>FillPath</c>，但不是严格意义上的布尔加粗。</para>
    /// </remarks>
    class GraphicsPath
    {
    public:
        /// <summary>提供 <c>GraphicsPath</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        GraphicsPath() = default;
        /// <summary>提供 <c>GraphicsPath</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="mode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit GraphicsPath(FillMode mode) : fillMode(mode) {}

        /// <summary>提供 <c>Mode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] FillMode Mode() const noexcept { return fillMode; }
        /// <summary>设置 <c>SetFillMode</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="mode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetFillMode(FillMode mode) noexcept { fillMode = mode; }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return points.IsEmpty(); }

        /// <summary>提供 <c>Points</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<PointF>& Points() const noexcept { return points; }
        /// <summary>提供 <c>Types</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Byte>& Types() const noexcept { return types; }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset()
        {
            points.Clear();
            types.Clear();
        }

        // ---- 构建 ----------------------------------------------------------
        /// <summary>开始一个新图元：下一个写入的点成为新图元的起点。</summary>
        /// <remarks>只置位"待起始"标记，真正的 <c>Start</c> 类型点在下一个点写入时由
        /// <c>EnsureStarted</c> 补上，因此不会产生多余的点。路径为空时无操作（新图元本来
        /// 就从头开始）；已有内容时无论上一图元是否闭合都会断开，不会从上一图元的末点连线。
        /// 连续多次调用等价于一次。</remarks>
        void StartFigure()
        {
            if (points.IsEmpty())
            {
                return;
            }
            // 新图元：延迟到第一个点时写入 Start，避免产生孤立的点。
            pendingStart = true;
        }

        /// <summary>执行 <c>CloseFigure</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CloseFigure()
        {
            if (!points.IsEmpty())
            {
                types[types.Count() - 1] = static_cast<Byte>(types[types.Count() - 1] | 0x80);
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="from">其类型与用途由方法签名决定。</param>
        /// <param name="to">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddLine(const PointF& from, const PointF& to)
        {
            EnsureStarted(from);
            AddPoint(to, PathPointType::Line);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="x1">其类型与用途由方法签名决定。</param>
        /// <param name="y1">其类型与用途由方法签名决定。</param>
        /// <param name="x2">其类型与用途由方法签名决定。</param>
        /// <param name="y2">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddLine(Float32 x1, Float32 y1, Float32 x2, Float32 y2)
        {
            AddLine(PointF(x1, y1), PointF(x2, y2));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="linePoints">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddLines(const Collections::List<PointF>& linePoints)
        {
            if (linePoints.IsEmpty())
            {
                return;
            }
            EnsureStarted(linePoints[0]);
            for (ASL::SizeType i = 1; i < linePoints.Count(); ++i)
            {
                AddPoint(linePoints[i], PathPointType::Line);
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="polygonPoints">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddPolygon(const Collections::List<PointF>& polygonPoints)
        {
            if (polygonPoints.Count() < 2)
            {
                return;
            }
            EnsureStarted(polygonPoints[0]);
            for (ASL::SizeType i = 1; i < polygonPoints.Count(); ++i)
            {
                AddPoint(polygonPoints[i], PathPointType::Line);
            }
            CloseFigure();
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="rectangle">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddRectangle(const RectangleF& rectangle)
        {
            const Float32 left = rectangle.X;
            const Float32 top = rectangle.Y;
            const Float32 right = rectangle.X + rectangle.Width;
            const Float32 bottom = rectangle.Y + rectangle.Height;
            EnsureStarted(PointF(left, top));
            AddPoint(PointF(right, top), PathPointType::Line);
            AddPoint(PointF(right, bottom), PathPointType::Line);
            AddPoint(PointF(left, bottom), PathPointType::Line);
            CloseFigure();
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="rectangle">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddEllipse(const RectangleF& rectangle)
        {
            const Float32 radiusX = rectangle.Width / 2.0f;
            const Float32 radiusY = rectangle.Height / 2.0f;
            const Float32 centerX = rectangle.X + radiusX;
            const Float32 centerY = rectangle.Y + radiusY;
            const Int32 segments = 32;
            for (Int32 i = 0; i <= segments; ++i)
            {
                const Float32 angle = static_cast<Float32>(i) * 6.28318530718f /
                                      static_cast<Float32>(segments);
                const PointF point(centerX + radiusX * std::cos(angle),
                                   centerY + radiusY * std::sin(angle));
                if (i == 0)
                {
                    EnsureStarted(point);
                }
                else
                {
                    AddPoint(point, PathPointType::Line);
                }
            }
            CloseFigure();
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="rectangle">其类型与用途由方法签名决定。</param>
        /// <param name="startAngle">其类型与用途由方法签名决定。</param>
        /// <param name="sweepAngle">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddArc(const RectangleF& rectangle, Float32 startAngle, Float32 sweepAngle)
        {
            const Float32 radiusX = rectangle.Width / 2.0f;
            const Float32 radiusY = rectangle.Height / 2.0f;
            const Float32 centerX = rectangle.X + radiusX;
            const Float32 centerY = rectangle.Y + radiusY;
            const Int32 segments = 24;
            for (Int32 i = 0; i <= segments; ++i)
            {
                const Float32 angle = (startAngle + sweepAngle * static_cast<Float32>(i) /
                                                        static_cast<Float32>(segments)) *
                                      3.14159265358979f / 180.0f;
                const PointF point(centerX + radiusX * std::cos(angle),
                                   centerY + radiusY * std::sin(angle));
                if (i == 0)
                {
                    EnsureStarted(point);
                }
                else
                {
                    AddPoint(point, PathPointType::Line);
                }
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="p1">其类型与用途由方法签名决定。</param>
        /// <param name="p2">其类型与用途由方法签名决定。</param>
        /// <param name="p3">其类型与用途由方法签名决定。</param>
        /// <param name="p4">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddBezier(const PointF& p1, const PointF& p2, const PointF& p3, const PointF& p4)
        {
            EnsureStarted(p1);
            AddPoint(p2, PathPointType::Bezier);
            AddPoint(p3, PathPointType::Bezier);
            AddPoint(p4, PathPointType::Bezier);
        }

        /// <summary>函数 <c>AddBezier</c>：按参数完成对应操作。</summary>
        /// <param name="x1">输入参数 <c>x1</c>。</param>
        /// <param name="y1">输入参数 <c>y1</c>。</param>
        /// <param name="x2">输入参数 <c>x2</c>。</param>
        /// <param name="y2">输入参数 <c>y2</c>。</param>
        /// <param name="x3">输入参数 <c>x3</c>。</param>
        /// <param name="y3">输入参数 <c>y3</c>。</param>
        /// <param name="x4">输入参数 <c>x4</c>。</param>
        /// <param name="y4">输入参数 <c>y4</c>。</param>
        /// <returns>操作结果。</returns>
        void AddBezier(Float32 x1, Float32 y1, Float32 x2, Float32 y2, Float32 x3, Float32 y3,
                       Float32 x4, Float32 y4)
        {
            AddBezier(PointF(x1, y1), PointF(x2, y2), PointF(x3, y3), PointF(x4, y4));
        }

        /// <summary>追加一条经过全部给定点的基数样条（cardinal spline）。</summary>
        /// <param name="curvePoints">样条依次经过的点；少于 2 个时不做任何改动。</param>
        /// <param name="tension">张力，先钳到 [0, 1]；0.5 等价于 Catmull-Rom，
        /// 0 退化为折线，越接近 1 曲线越松弛（控制点越靠近端点）。</param>
        /// <remarks>每两个相邻点之间的曲线转成一条三次贝塞尔，切线取
        /// <c>(next - previous) * tension / 3</c>：张力 0.5 时系数恰为 1/6，与
        /// Catmull-Rom 的标准控制点一致。首点用自身充当"前一个点"、尾点用自身充当
        /// "后一个点"，因此端点处的切线只受单侧邻点影响。写入路径的是贝塞尔控制点
        /// （每段 3 个），<c>Flatten</c> 再对每段采样 16 点。</remarks>
        void AddCurve(const Collections::List<PointF>& curvePoints, Float32 tension = 0.5f)
        {
            if (curvePoints.Count() < 2)
            {
                return;
            }
            const Float32 scale = ClampTension(tension) / 3.0f;
            EnsureStarted(curvePoints[0]);
            for (ASL::SizeType i = 0; i + 1 < curvePoints.Count(); ++i)
            {
                const PointF& start = curvePoints[i];
                const PointF& end = curvePoints[i + 1];
                const PointF& previous = i == 0 ? start : curvePoints[i - 1];
                const PointF& next = i + 2 < curvePoints.Count() ? curvePoints[i + 2] : end;
                AddCardinalSegment(previous, start, end, next, scale);
            }
        }

        /// <summary>追加一条首尾相连的闭合基数样条。</summary>
        /// <param name="curvePoints">样条依次经过的点；少于 2 个时不做任何改动，
        /// 恰好 2 个时退化为一条闭合直线段。</param>
        /// <param name="tension">张力，先钳到 [0, 1]；0.5 等价于 Catmull-Rom。</param>
        /// <remarks>与 <c>AddCurve</c> 使用同一套 Catmull-Rom 转贝塞尔公式，区别是邻点按
        /// 环形索引取模，最后一段从尾点回到首点，因此路径的最后一个点精确等于首点，
        /// 随后由 <c>CloseFigure</c> 打上闭合标记。少于 3 个点时环上没有足够邻点，
        /// 直接按 <c>AddPolygon</c> 处理。</remarks>
        void AddClosedCurve(const Collections::List<PointF>& curvePoints, Float32 tension = 0.5f)
        {
            const ASL::SizeType count = curvePoints.Count();
            if (count < 2)
            {
                return;
            }
            if (count < 3)
            {
                AddPolygon(curvePoints);
                return;
            }

            const Float32 scale = ClampTension(tension) / 3.0f;
            EnsureStarted(curvePoints[0]);
            for (ASL::SizeType i = 0; i < count; ++i)
            {
                const PointF& start = curvePoints[i];
                const PointF& end = curvePoints[(i + 1) % count];
                const PointF& previous = curvePoints[(i + count - 1) % count];
                const PointF& next = curvePoints[(i + 2) % count];
                AddCardinalSegment(previous, start, end, next, scale);
            }
            CloseFigure();
        }

        /// <summary>追加一个扇形：圆心 + 一段圆弧 + 两条半径围成的区域。</summary>
        /// <param name="rectangle">外接矩形；扇形取该矩形的内切椭圆。</param>
        /// <param name="startAngle">起始角，单位度；0 度指向 x 轴正向。</param>
        /// <param name="sweepAngle">扫过角度，单位度；正值按屏幕坐标顺时针（y 向下）推进。</param>
        /// <remarks>角度换算与 <c>AddArc</c> 完全一致，保证同一组角度下两者的弧线重合。
        /// 圆弧固定 32 段（33 个采样点，首尾都写入），首点写圆心、末点闭合，
        /// 因此路径上一定包含圆心本身。负的 <paramref name="sweepAngle"/> 合法，
        /// 表示逆时针画弧。</remarks>
        void AddPie(const RectangleF& rectangle, Float32 startAngle, Float32 sweepAngle)
        {
            const Float32 radiusX = rectangle.Width / 2.0f;
            const Float32 radiusY = rectangle.Height / 2.0f;
            const Float32 centerX = rectangle.X + radiusX;
            const Float32 centerY = rectangle.Y + radiusY;
            const Int32 segments = 32;
            EnsureStarted(PointF(centerX, centerY));
            for (Int32 i = 0; i <= segments; ++i)
            {
                const Float32 angle = (startAngle + sweepAngle * static_cast<Float32>(i) /
                                                        static_cast<Float32>(segments)) *
                                      3.14159265358979f / 180.0f;
                AddPoint(PointF(centerX + radiusX * std::cos(angle),
                                centerY + radiusY * std::sin(angle)),
                         PathPointType::Line);
            }
            CloseFigure();
        }

        /// <summary>追加若干个矩形，等价于按顺序逐个调用 <c>AddRectangle</c>。</summary>
        /// <param name="rectangles">矩形序列，允许为空。</param>
        /// <remarks>每个矩形都会独立 <c>StartFigure</c>（由 <c>EnsureStarted</c> 完成），
        /// 上一图元未闭合时会先补一条到新矩形左上角的连线，与逐个调用的行为一致。</remarks>
        void AddRectangles(const Collections::List<RectangleF>& rectangles)
        {
            for (ASL::SizeType i = 0; i < rectangles.Count(); ++i)
            {
                AddRectangle(rectangles[i]);
            }
        }

        /// <summary>追加若干个椭圆，等价于按顺序逐个调用 <c>AddEllipse</c>。</summary>
        /// <param name="ellipses">椭圆的外接矩形序列，允许为空。</param>
        /// <remarks>每个椭圆固定 32 段采样并闭合；图元之间的连接规则同
        /// <c>AddRectangles</c>。</remarks>
        void AddEllipses(const Collections::List<RectangleF>& ellipses)
        {
            for (ASL::SizeType i = 0; i < ellipses.Count(); ++i)
            {
                AddEllipse(ellipses[i]);
            }
        }

        /// <summary>把另一条路径的全部图元追加到当前路径末尾，可整体平移。</summary>
        /// <param name="other">被追加的路径；允许传入当前对象自身。</param>
        /// <param name="dx">追加点的水平偏移，正数向右。</param>
        /// <param name="dy">追加点的垂直偏移，正数向下。</param>
        /// <remarks>点与类型成对复制，类型里的闭合标记（0x80）原样保留，因此图元边界不会
        /// 因为拼接而丢失。不对图元做去重或自动闭合：若当前路径的最后一个图元尚未闭合，
        /// 追加进来的图元紧随其后，交点判定与填充时按各自独立的子路径处理。
        /// 偏移只作用于坐标，不改变 <c>FillMode</c>。自追加时先复制一份再写入，
        /// 避免遍历期间容器扩容导致迭代失效。</remarks>
        void AddPath(const GraphicsPath& other, Float32 dx = 0.0f, Float32 dy = 0.0f)
        {
            const GraphicsPath* source = &other;
            GraphicsPath snapshot;
            if (source == this)
            {
                snapshot = other;
                source = &snapshot;
            }

            points.Reserve(points.Count() + source->points.Count());
            types.Reserve(types.Count() + source->types.Count());
            for (ASL::SizeType i = 0; i < source->points.Count(); ++i)
            {
                points.PushBack(PointF(source->points[i].X + dx, source->points[i].Y + dy));
                types.PushBack(source->types[i]);
            }
            pendingStart = false;
        }

        /// <summary>用另一条路径的内容整体替换当前路径（不是追加）。</summary>
        /// <param name="other">作为新内容的路径；允许传入当前对象自身（此时无操作）。</param>
        /// <remarks>点、类型、填充模式与"待起始图元"标记一并复制，替换后当前路径与
        /// <paramref name="other"/> 内容相同但互相独立。适用于复用同一个对象绘制不同路径，
        /// 避免反复构造 <c>GraphicsPath</c>。</remarks>
        void Assign(const GraphicsPath& other)
        {
            if (this == &other)
            {
                return;
            }
            points = other.points;
            types = other.types;
            fillMode = other.fillMode;
            pendingStart = other.pendingStart;
        }

        // ---- 展开 ----------------------------------------------------------
        /// <summary>把路径展开成若干折线（每个图元一段）。</summary>
        /// <returns>展平后的图元列表；闭合图元的首尾点重合，开放图元保持原样。</returns>
        /// <remarks>曲线按固定段数采样成折线，每个图元单独一段。构建期写入的闭合标记
        /// （<c>CloseSubpath</c>，0x80 位）不体现在坐标里，因此这里按图元跟踪：只要该图元
        /// 内出现过闭合标记，且末点与首点不重合（容差 1e-6，按坐标量级缩放），就把首点
        /// 追加到该图元末尾。
        /// 于是<b>闭合图元返回的折线首尾点一定重合</b>，下游的 <c>DrawPath</c> /
        /// <c>Widen</c> / <c>FillPath</c> 直接按"相邻点连线"处理即可，无需再关心闭合标记；
        /// 开放图元（无闭合标记）保持原样、不追加首点。<c>AddEllipse</c> /
        /// <c>AddClosedCurve</c> 的末点本就等于首点，不会重复追加。</remarks>
        [[nodiscard]] Collections::List<Collections::List<PointF>> Flatten() const
        {
            Collections::List<Collections::List<PointF>> result;
            Collections::List<PointF> current;
            PointF previous;
            bool closed = false;

            // 结束当前图元：闭合者补齐收尾边，使首尾点重合。
            // 容差 1e-6 按坐标量级缩放：Float32 在 |坐标| ≈ 32 处的 ulp 已约 2e-6，
            // 固定的绝对容差会把 AddEllipse 本来就重合的收尾点误判成未重合而重复追加。
            const auto flushFigure = [&result, &current, &closed]()
            {
                if (current.Count() >= 2)
                {
                    const PointF& first = current[0];
                    const PointF& last = current[current.Count() - 1];
                    const Float32 scale =
                        std::fmax(1.0f, std::fmax(std::fabs(first.X),
                                                  std::fmax(std::fabs(first.Y),
                                                            std::fmax(std::fabs(last.X),
                                                                      std::fabs(last.Y)))));
                    if (closed && Distance(first, last) > 1e-6f * scale)
                    {
                        current.PushBack(first);
                    }
                    result.PushBack(current);
                }
                current.Clear();
                closed = false;
            };

            for (ASL::SizeType i = 0; i < points.Count(); ++i)
            {
                const Byte rawType = types[i];
                const Byte type = rawType & 0x7F;
                const bool closedHere = (rawType & 0x80) != 0;
                if (type == static_cast<Byte>(PathPointType::Start))
                {
                    if (!current.IsEmpty())
                    {
                        flushFigure();
                    }
                    current.PushBack(points[i]);
                    previous = points[i];
                    closed = closedHere;
                    continue;
                }
                if (type == static_cast<Byte>(PathPointType::Bezier) &&
                    i + 2 < points.Count())
                {
                    const PointF control1 = points[i];
                    const PointF control2 = points[i + 1];
                    const PointF end = points[i + 2];
                    const Int32 segments = 16;
                    for (Int32 s = 1; s <= segments; ++s)
                    {
                        const Float32 t = static_cast<Float32>(s) / static_cast<Float32>(segments);
                        const Float32 u = 1.0f - t;
                        const PointF sample(
                            u * u * u * previous.X + 3 * u * u * t * control1.X +
                                3 * u * t * t * control2.X + t * t * t * end.X,
                            u * u * u * previous.Y + 3 * u * u * t * control1.Y +
                                3 * u * t * t * control2.Y + t * t * t * end.Y);
                        current.PushBack(sample);
                    }
                    previous = end;
                    closed = closed || closedHere || (types[i + 1] & 0x80) != 0 ||
                             (types[i + 2] & 0x80) != 0;
                    i += 2;
                    continue;
                }
                current.PushBack(points[i]);
                previous = points[i];
                closed = closed || closedHere;
            }
            if (!current.IsEmpty())
            {
                flushFigure();
            }
            return result;
        }

        /// <summary>获取 <c>GetBounds</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] RectangleF GetBounds() const
        {
            if (points.IsEmpty())
            {
                return RectangleF();
            }
            Float32 minX = points[0].X;
            Float32 minY = points[0].Y;
            Float32 maxX = minX;
            Float32 maxY = minY;
            for (ASL::SizeType i = 1; i < points.Count(); ++i)
            {
                minX = points[i].X < minX ? points[i].X : minX;
                maxX = points[i].X > maxX ? points[i].X : maxX;
                minY = points[i].Y < minY ? points[i].Y : minY;
                maxY = points[i].Y > maxY ? points[i].Y : maxY;
            }
            return RectangleF(minX, minY, maxX - minX, maxY - minY);
        }

        // ---- 可见性 --------------------------------------------------------
        /// <summary>判断一个点是否落在路径的填充区域内。</summary>
        /// <param name="point">待判定的点，坐标与路径点同一坐标系。</param>
        /// <returns>点在填充区域内或恰好落在边界上时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        /// <remarks>先把路径 <c>Flatten</c> 成折线，再对每个图元按隐式闭合处理（与填充语义一致：
        /// 开放图元在填充时同样会补上收尾边）。<c>FillMode::Alternate</c> 用奇偶规则、
        /// <c>Winding</c> 用非零环绕数，环绕数的正负由边与射线的叉积符号累计。
        /// 边界判定用点到线段的距离（容差 1e-3），命中即视为可见，避免射线正好穿过顶点时
        /// 因浮点误差翻转结果。复杂度 O(段数)，每次调用都会重新展平，逐像素测试代价很高。</remarks>
        [[nodiscard]] bool IsVisible(const PointF& point) const
        {
            const Collections::List<Collections::List<PointF>> figures = Flatten();
            Int32 winding = 0;
            for (ASL::SizeType f = 0; f < figures.Count(); ++f)
            {
                const Collections::List<PointF>& figure = figures[f];
                const ASL::SizeType count = figure.Count();
                if (count < 2)
                {
                    continue;
                }
                for (ASL::SizeType i = 0; i < count; ++i)
                {
                    const PointF& from = figure[i];
                    const PointF& to = figure[(i + 1) % count];
                    if (IsOnSegment(point, from, to))
                    {
                        return true;
                    }
                    // isLeft(from, to, point)：边在点的左侧时为正，用于环绕方向累计。
                    const Float32 side = (to.X - from.X) * (point.Y - from.Y) -
                                         (point.X - from.X) * (to.Y - from.Y);
                    if (fillMode == FillMode::Winding)
                    {
                        if (from.Y <= point.Y)
                        {
                            if (to.Y > point.Y && side > 0.0f)
                            {
                                ++winding;
                            }
                        }
                        else if (to.Y <= point.Y && side < 0.0f)
                        {
                            --winding;
                        }
                    }
                    else if ((from.Y > point.Y) != (to.Y > point.Y))
                    {
                        // 半开区间比较保证射线穿过顶点时只计一次；只统计右侧交点。
                        const Float32 t = (point.Y - from.Y) / (to.Y - from.Y);
                        if (from.X + t * (to.X - from.X) > point.X)
                        {
                            ++winding;
                        }
                    }
                }
            }
            return fillMode == FillMode::Winding ? winding != 0 : (winding % 2) != 0;
        }

        /// <summary>判断坐标 (x, y) 是否落在路径的填充区域内。</summary>
        /// <param name="x">点的横坐标。</param>
        /// <param name="y">点的纵坐标。</param>
        /// <returns>等价于 <c>IsVisible(PointF(x, y))</c>。</returns>
        /// <remarks>坐标按原值使用，不做像素取整；规则与容差见 <c>IsVisible(const PointF&amp;)</c>。</remarks>
        [[nodiscard]] bool IsVisible(Float32 x, Float32 y) const
        {
            return IsVisible(PointF(x, y));
        }

        // ---- 变换与轮廓化 ------------------------------------------------
        /// <summary>用仿射矩阵就地变换路径中的全部点。</summary>
        /// <param name="matrix">作用于每个点的 3x2 仿射矩阵，含平移分量。</param>
        /// <remarks>逐点调用 <c>Matrix::TransformPoint</c>，<c>types</c> 原样保留（闭合标记、
        /// 贝塞尔控制点角色都不变）。曲线控制点一并变换，因此变换后的贝塞尔与"先变换
        /// 采样点再重建"在仿射变换下等价（仿射保持参数曲线的形状）。奇异矩阵不会报错，
        /// 所有点会被压到一条线或一个点上。</remarks>
        void Transform(const Matrix& matrix)
        {
            for (ASL::SizeType i = 0; i < points.Count(); ++i)
            {
                points[i] = matrix.TransformPoint(points[i]);
            }
        }

        /// <summary>按画笔宽度把路径偏移成一条闭合轮廓，可直接交给 <c>FillPath</c> 填充。</summary>
        /// <param name="penWidth">画笔宽度（直径）；小于等于 0 时返回空路径。</param>
        /// <returns>新的路径，填充模式与当前路径相同；每个展平图元输出一条闭合子路径。</returns>
        /// <remarks>
        /// <para><b>算法</b>：先 <c>Flatten</c>，对每条折线逐顶点计算左右两侧的平均法线
        /// （相邻段方向旋转 90° 后求和再归一化，即固定斜切式的简单斜接，不做 miter 长度限制），
        /// 顺序写入"左侧正向 → 末端半圆（8 段近似）→ 右侧反向 → 首端半圆"，
        /// 最后闭合，得到一个宽 <paramref name="penWidth"/> 的带状轮廓。</para>
        /// <para><b>近似性</b>：这是几何偏移而非布尔加粗——曲线以 16 段折线近似，
        /// 半圆端帽以 8 段折线近似，尖角处不做延伸限制，自交处也不求并，
        /// 因此锐角外侧会略微收窄、窄于笔宽的缝隙不会被填平。需要精确轮廓时应使用
        /// 真正的布尔运算库。空路径或展平后不足两点的图元会被跳过。</para>
        /// </remarks>
        [[nodiscard]] GraphicsPath Widen(Float32 penWidth) const
        {
            GraphicsPath result(fillMode);
            if (penWidth <= 0.0f)
            {
                return result;
            }

            const Float32 half = penWidth / 2.0f;
            const Collections::List<Collections::List<PointF>> figures = Flatten();
            for (ASL::SizeType f = 0; f < figures.Count(); ++f)
            {
                // 去掉连续重复点，避免零长度线段产生 NaN 法线。
                Collections::List<PointF> polyline;
                for (ASL::SizeType i = 0; i < figures[f].Count(); ++i)
                {
                    const PointF& point = figures[f][i];
                    if (polyline.IsEmpty() || Distance(point, polyline[polyline.Count() - 1]) > 1e-6f)
                    {
                        polyline.PushBack(point);
                    }
                }
                const ASL::SizeType count = polyline.Count();
                if (count < 2)
                {
                    continue;
                }

                // 每个顶点的左侧法线：相邻两段法线之和的方向。
                Collections::List<PointF> normals;
                for (ASL::SizeType i = 0; i < count; ++i)
                {
                    const PointF incoming = i > 0 ? LeftNormal(polyline[i], polyline[i - 1]) : PointF();
                    const PointF outgoing =
                        i + 1 < count ? LeftNormal(polyline[i + 1], polyline[i]) : PointF();
                    PointF normal(incoming.X + outgoing.X, incoming.Y + outgoing.Y);
                    if (i == 0)
                    {
                        normal = outgoing;
                    }
                    else if (i + 1 == count)
                    {
                        normal = incoming;
                    }
                    if (normal.X == 0.0f && normal.Y == 0.0f)
                    {
                        normal = incoming.X == 0.0f && incoming.Y == 0.0f ? outgoing : incoming;
                    }
                    normal = Normalize(normal);
                    if (normal.X == 0.0f && normal.Y == 0.0f)
                    {
                        normal = PointF(0.0f, -1.0f);
                    }
                    normals.PushBack(normal);
                }

                // 左侧：正向偏移。
                result.EnsureStarted(PointF(polyline[0].X + normals[0].X * half,
                                            polyline[0].Y + normals[0].Y * half));
                for (ASL::SizeType i = 1; i < count; ++i)
                {
                    result.AddPoint(PointF(polyline[i].X + normals[i].X * half,
                                           polyline[i].Y + normals[i].Y * half),
                                    PathPointType::Line);
                }

                // 末端端帽：从左侧法线绕到右侧法线，经过前进方向。
                const PointF endDirection = Normalize(PointF(
                    polyline[count - 1].X - polyline[count - 2].X,
                    polyline[count - 1].Y - polyline[count - 2].Y));
                for (Int32 k = 1; k < HalfCircleSegments; ++k)
                {
                    const Float32 angle = 3.14159265358979f * static_cast<Float32>(k) /
                                          static_cast<Float32>(HalfCircleSegments);
                    const Float32 cosine = std::cos(angle);
                    const Float32 sine = std::sin(angle);
                    result.AddPoint(
                        PointF(polyline[count - 1].X +
                                   half * (normals[count - 1].X * cosine + endDirection.X * sine),
                               polyline[count - 1].Y +
                                   half * (normals[count - 1].Y * cosine + endDirection.Y * sine)),
                        PathPointType::Line);
                }

                // 右侧：反向偏移。
                for (ASL::SizeType i = count; i-- > 0;)
                {
                    result.AddPoint(PointF(polyline[i].X - normals[i].X * half,
                                           polyline[i].Y - normals[i].Y * half),
                                    PathPointType::Line);
                }

                // 首端端帽：从右侧法线绕到左侧法线，经过反向前进方向。
                const PointF startDirection = Normalize(
                    PointF(polyline[0].X - polyline[1].X, polyline[0].Y - polyline[1].Y));
                for (Int32 k = 1; k < HalfCircleSegments; ++k)
                {
                    const Float32 angle = 3.14159265358979f * static_cast<Float32>(k) /
                                          static_cast<Float32>(HalfCircleSegments);
                    const Float32 cosine = std::cos(angle);
                    const Float32 sine = std::sin(angle);
                    result.AddPoint(
                        PointF(polyline[0].X +
                                   half * (-normals[0].X * cosine + startDirection.X * sine),
                               polyline[0].Y +
                                   half * (-normals[0].Y * cosine + startDirection.Y * sine)),
                        PathPointType::Line);
                }
                result.CloseFigure();
            }
            return result;
        }

    private:
        /// <summary>张力钳位：把任意输入压到 [0, 1]，NaN 视作 0。</summary>
        /// <param name="tension">调用方给出的张力。</param>
        /// <returns>位于 [0, 1] 的张力值。</returns>
        /// <remarks>不做这一层钳位时，负张力会让曲线朝反方向甩出去、大于 1 的张力
        /// 会让控制点越过相邻点，产生难以预期的自交。</remarks>
        static Float32 ClampTension(Float32 tension)
        {
            if (!(tension > 0.0f))
            {
                return 0.0f;
            }
            return tension > 1.0f ? 1.0f : tension;
        }

        /// <summary>把一段 Catmull-Rom 曲线转成三次贝塞尔并写入路径。</summary>
        /// <param name="previous">段起点前一个邻点，用于计算起点切线。</param>
        /// <param name="start">段起点（写入时已作为上一个端点存在）。</param>
        /// <param name="end">段终点。</param>
        /// <param name="next">段终点后一个邻点，用于计算终点切线。</param>
        /// <param name="scale">切线缩放系数，等于 tension / 3；0.5 张力时为 1/6。</param>
        /// <remarks>控制点取 <c>start + (end - previous) * scale</c> 与
        /// <c>end - (next - start) * scale</c>；三点共线时两个控制点也落在同一直线上，
        /// 因此退化曲线不会拱出直线之外。每次写入 3 个 <c>Bezier</c> 点，
        /// 与 <c>Flatten</c> 的三点一组解析方式对应。</remarks>
        void AddCardinalSegment(const PointF& previous, const PointF& start, const PointF& end,
                                const PointF& next, Float32 scale)
        {
            const PointF control1(start.X + (end.X - previous.X) * scale,
                                  start.Y + (end.Y - previous.Y) * scale);
            const PointF control2(end.X - (next.X - start.X) * scale,
                                  end.Y - (next.Y - start.Y) * scale);
            AddPoint(control1, PathPointType::Bezier);
            AddPoint(control2, PathPointType::Bezier);
            AddPoint(end, PathPointType::Bezier);
        }

        /// <summary>计算两点间距离。</summary>
        /// <param name="a">第一个点。</param>
        /// <param name="b">第二个点。</param>
        /// <returns>欧氏距离，非负。</returns>
        static Float32 Distance(const PointF& a, const PointF& b)
        {
            const Float32 dx = a.X - b.X;
            const Float32 dy = a.Y - b.Y;
            return std::sqrt(dx * dx + dy * dy);
        }

        /// <summary>把向量归一化为单位长度。</summary>
        /// <param name="vector">任意非零向量；零向量或极短向量直接返回 (0, 0)。</param>
        /// <returns>单位向量；输入退化时返回零向量，由调用方决定保底方向。</returns>
        static PointF Normalize(const PointF& vector)
        {
            const Float32 length = std::sqrt(vector.X * vector.X + vector.Y * vector.Y);
            if (!(length > 1e-6f))
            {
                return PointF();
            }
            return PointF(vector.X / length, vector.Y / length);
        }

        /// <summary>求从 <paramref name="from"/> 指向 <paramref name="to"/> 的方向的左侧法线。</summary>
        /// <param name="to">线段终点。</param>
        /// <param name="from">线段起点。</param>
        /// <returns>方向 (dx, dy) 旋转 90° 后的单位向量 (dy, -dx)；y 轴向下时指向线段左上方。</returns>
        /// <remarks>偏移方向只需全局一致，选择哪一侧不影响加粗结果，只影响轮廓顶点的绕行方向。</remarks>
        static PointF LeftNormal(const PointF& to, const PointF& from)
        {
            return Normalize(PointF(to.Y - from.Y, -(to.X - from.X)));
        }

        /// <summary>判断点是否落在线段上（含端点），容差 <c>BoundaryEpsilon</c>。</summary>
        /// <param name="point">待判定的点。</param>
        /// <param name="from">线段起点。</param>
        /// <param name="to">线段终点。</param>
        /// <returns>点到线段的距离不超过容差时返回 <c>true</c>。</returns>
        /// <remarks>先把点投影到线段上并钳到 [0, 1]，再比较垂距，因此端点外的点不会被
        /// 误判为在线段上；退化成一点的线段按点距比较。</remarks>
        static bool IsOnSegment(const PointF& point, const PointF& from, const PointF& to)
        {
            const Float32 dx = to.X - from.X;
            const Float32 dy = to.Y - from.Y;
            const Float32 lengthSquared = dx * dx + dy * dy;
            if (lengthSquared <= 1e-12f)
            {
                return Distance(point, from) <= BoundaryEpsilon;
            }
            Float32 t = ((point.X - from.X) * dx + (point.Y - from.Y) * dy) / lengthSquared;
            t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
            const Float32 offsetX = from.X + t * dx - point.X;
            const Float32 offsetY = from.Y + t * dy - point.Y;
            return offsetX * offsetX + offsetY * offsetY <= BoundaryEpsilon * BoundaryEpsilon;
        }

        /// <summary>边界判定容差：点到线段距离不超过它即视为落在边界上。</summary>
        static constexpr Float32 BoundaryEpsilon = 1e-3f;
        /// <summary>端帽半圆的折线段数；端帽实际由 8 段折线近似。</summary>
        static constexpr Int32 HalfCircleSegments = 8;

        /// <summary>提供 <c>EnsureStarted</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="point">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureStarted(const PointF& point)
        {
            // 上一图元未关闭时，新图元从上一个点连线
            if (!points.IsEmpty() && (types[types.Count() - 1] & 0x80) == 0 && !pendingStart)
            {
                AddPoint(point, PathPointType::Line);
                return;
            }
            pendingStart = false;
            points.PushBack(point);
            types.PushBack(static_cast<Byte>(PathPointType::Start));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="point">其类型与用途由方法签名决定。</param>
        /// <param name="type">类型标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddPoint(const PointF& point, PathPointType type)
        {
            if (points.IsEmpty())
            {
                points.PushBack(point);
                types.PushBack(static_cast<Byte>(PathPointType::Start));
                return;
            }
            points.PushBack(point);
            types.PushBack(static_cast<Byte>(type));
        }

        /// <summary>保存 <c>points</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<PointF> points;
        /// <summary>保存 <c>types</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> types;
        /// <summary>保存 <c>fillMode</c> 的状态；类型与取值范围见声明。</summary>
        FillMode fillMode = FillMode::Alternate;
        /// <summary>保存 <c>pendingStart</c> 的状态；类型与取值范围见声明。</summary>
        bool pendingStart = false;
    };

}  // namespace ASL::Drawing::Drawing2D

#endif  // ASL_ENABLE_DRAWING
