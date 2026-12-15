#pragma once

// ============================================================================
//  ASL/Geometry/PolygonClipping.h
//  Sutherland-Hodgman 多边形对矩形裁剪
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Geometry/ 下有凸包/线段相交，但没有视口裁剪。图形管线、地图渲染、UI 裁剪
//  都需要把多边形裁到矩形内。Sutherland-Hodgman 是经典算法，四边逐次裁剪，
//  每步只处理"内/外/跨越"三种情况，可用 Python 独立实现对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 对矩形四条边依次裁剪，保留内侧点、加入交点；
//  * 交点用参数 t 线性插值（整数坐标取整）；
//  * 返回裁剪后顶点数（可能为 0）。
//
//  边界
//  --------------------------------------------------------------------------
//  顶点数 <3 返回 0；裁剪结果可能退化为 1-2 点（本实现如实返回）。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Geometry
{
    /// <summary>整数二维点。</summary>
    struct Point2I
    {
        /// <summary>x 坐标。</summary>
        Int32 X = 0;
        /// <summary>y 坐标。</summary>
        Int32 Y = 0;
    };

    /// <summary>Sutherland-Hodgman 裁剪器。</summary>
    class PolygonClipping final
    {
    private:
        /// <summary>裁剪缓冲（最多 32 点）。</summary>
        static constexpr SizeType MaxPoints = 32;

        /// <summary>与竖线求交。</summary>
        [[nodiscard]] static Point2I IntersectX(Point2I a, Point2I b, Int32 x) noexcept
        {
            if (a.X == b.X) { return Point2I{x, a.Y}; }
            const double t = static_cast<double>(x - a.X) / static_cast<double>(b.X - a.X);
            return Point2I{x, static_cast<Int32>(a.Y + t * (b.Y - a.Y))};
        }

        /// <summary>与横线求交。</summary>
        [[nodiscard]] static Point2I IntersectY(Point2I a, Point2I b, Int32 y) noexcept
        {
            if (a.Y == b.Y) { return Point2I{a.X, y}; }
            const double t = static_cast<double>(y - a.Y) / static_cast<double>(b.Y - a.Y);
            return Point2I{static_cast<Int32>(a.X + t * (b.X - a.X)), y};
        }

        /// <summary>对一条边裁剪（enabled 决定内/外）。</summary>
        /// <param name="input">输入点。</param>
        /// <param name="count">输入点数。</param>
        /// <param name="inside">内侧判定。</param>
        /// <param name="cross">求交函数。</param>
        /// <param name="output">输出点。</param>
        /// <returns>输出点数。</returns>
        template <typename InsideFn, typename CrossFn>
        static SizeType ClipEdge(const Point2I* input, SizeType count,
                                 InsideFn inside, CrossFn cross, Point2I* output) noexcept
        {
            SizeType produced = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Point2I current = input[i];
                const Point2I previous = input[(i + count - 1) % count];
                const bool currentInside = inside(current);
                const bool previousInside = inside(previous);
                if (currentInside)
                {
                    if (!previousInside && produced < MaxPoints)
                    {
                        output[produced++] = cross(previous, current);
                    }
                    if (produced < MaxPoints)
                    {
                        output[produced++] = current;
                    }
                }
                else if (previousInside && produced < MaxPoints)
                {
                    output[produced++] = cross(previous, current);
                }
            }
            return produced;
        }

    public:
        /// <summary>构造 <c>PolygonClipping</c>：按参数初始化实例。</summary>
        PolygonClipping() = delete;

        /// <summary>把多边形裁到矩形。</summary>
        /// <param name="input">输入顶点。</param>
        /// <param name="count">顶点数。</param>
        /// <param name="x0">左边界。</param>
        /// <param name="y0">上边界。</param>
        /// <param name="x1">右边界。</param>
        /// <param name="y1">下边界。</param>
        /// <param name="output">输出顶点（至少 MaxPoints 容量）。</param>
        /// <returns>裁剪后顶点数。</returns>
        [[nodiscard]] static SizeType Clip(const Point2I* input, SizeType count,
                                           Int32 x0, Int32 y0, Int32 x1, Int32 y1,
                                           Point2I* output) noexcept
        {
            if (input == nullptr || output == nullptr || count < 3 || count > MaxPoints)
            {
                return 0;
            }
            Point2I bufferA[MaxPoints];
            Point2I bufferB[MaxPoints];
            SizeType current = ClipEdge(input, count,
                [x0](Point2I p) { return p.X >= x0; },
                [x0](Point2I a, Point2I b) { return IntersectX(a, b, x0); }, bufferA);
            if (current == 0) { return 0; }
            current = ClipEdge(bufferA, current,
                [x1](Point2I p) { return p.X <= x1; },
                [x1](Point2I a, Point2I b) { return IntersectX(a, b, x1); }, bufferB);
            if (current == 0) { return 0; }
            current = ClipEdge(bufferB, current,
                [y0](Point2I p) { return p.Y >= y0; },
                [y0](Point2I a, Point2I b) { return IntersectY(a, b, y0); }, bufferA);
            if (current == 0) { return 0; }
            current = ClipEdge(bufferA, current,
                [y1](Point2I p) { return p.Y <= y1; },
                [y1](Point2I a, Point2I b) { return IntersectY(a, b, y1); }, output);
            return current;
        }
    };
}  // namespace ASL::Geometry
