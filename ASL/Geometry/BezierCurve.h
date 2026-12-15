#pragma once

// ============================================================================
//  ASL/Geometry/BezierCurve.h
//  二次/三次 Bezier 曲线求值与切向量
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Geometry/ 有凸包与多边形，但没有曲线。UI 缓动、路径动画、矢量图形都用
//  Bezier。求值本身简单，但"参数 t 用有理数避免浮点累积"与"退化情况"易错。
//  本文件用整数参数 (tNum/tDen) 求值，可用 Python 独立实现对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 二次：B(t) = (1-t)^2·P0 + 2(1-t)t·P1 + t^2·P2；
//  * 三次：同理三阶；
//  * t 用 num/den 表示，内部转 double 计算，结果四舍五入为整数点。
//
//  边界
//  --------------------------------------------------------------------------
//  den=0 返回 P0；t 超出 [0,1] 仍按公式外插。
// ============================================================================

#include "../Core/Types.h"
#include "PolygonClipping.h"

#include <cmath>

namespace ASL::Geometry
{
    /// <summary>Bezier 曲线工具。</summary>
    class BezierCurve final
    {
    public:
        /// <summary>构造 <c>BezierCurve</c>：按参数初始化实例。</summary>
        BezierCurve() = delete;

        /// <summary>二次 Bezier 求值。</summary>
        /// <param name="p0">起点。</param>
        /// <param name="p1">控制点。</param>
        /// <param name="p2">终点。</param>
        /// <param name="tNumerator">t 的分子。</param>
        /// <param name="tDenominator">t 的分母。</param>
        /// <returns>曲线上的点（四舍五入）。</returns>
        [[nodiscard]] static Point2I EvaluateQuadratic(Point2I p0, Point2I p1, Point2I p2,
                                                       Int32 tNumerator, Int32 tDenominator) noexcept
        {
            if (tDenominator == 0)
            {
                return p0;
            }
            const double t = static_cast<double>(tNumerator) / static_cast<double>(tDenominator);
            const double u = 1.0 - t;
            const double x = u * u * p0.X + 2.0 * u * t * p1.X + t * t * p2.X;
            const double y = u * u * p0.Y + 2.0 * u * t * p1.Y + t * t * p2.Y;
            return Point2I{static_cast<Int32>(std::llround(x)), static_cast<Int32>(std::llround(y))};
        }

        /// <summary>三次 Bezier 求值。</summary>
        /// <param name="p0">起点。</param>
        /// <param name="p1">控制点 1。</param>
        /// <param name="p2">控制点 2。</param>
        /// <param name="p3">终点。</param>
        /// <param name="tNumerator">t 的分子。</param>
        /// <param name="tDenominator">t 的分母。</param>
        /// <returns>曲线上的点（四舍五入）。</returns>
        [[nodiscard]] static Point2I EvaluateCubic(Point2I p0, Point2I p1, Point2I p2, Point2I p3,
                                                   Int32 tNumerator, Int32 tDenominator) noexcept
        {
            if (tDenominator == 0)
            {
                return p0;
            }
            const double t = static_cast<double>(tNumerator) / static_cast<double>(tDenominator);
            const double u = 1.0 - t;
            const double x = u * u * u * p0.X + 3.0 * u * u * t * p1.X
                + 3.0 * u * t * t * p2.X + t * t * t * p3.X;
            const double y = u * u * u * p0.Y + 3.0 * u * u * t * p1.Y
                + 3.0 * u * t * t * p2.Y + t * t * t * p3.Y;
            return Point2I{static_cast<Int32>(std::llround(x)), static_cast<Int32>(std::llround(y))};
        }

        /// <summary>二次 Bezier 的切向量（导数，未归一化）。</summary>
        /// <param name="p0">起点。</param>
        /// <param name="p1">控制点。</param>
        /// <param name="p2">终点。</param>
        /// <param name="tNumerator">t 的分子。</param>
        /// <param name="tDenominator">t 的分母。</param>
        /// <returns>切向量（整数截断）。</returns>
        [[nodiscard]] static Point2I TangentQuadratic(Point2I p0, Point2I p1, Point2I p2,
                                                      Int32 tNumerator, Int32 tDenominator) noexcept
        {
            if (tDenominator == 0)
            {
                return Point2I{p1.X - p0.X, p1.Y - p0.Y};
            }
            const double t = static_cast<double>(tNumerator) / static_cast<double>(tDenominator);
            const double dx = 2.0 * (1.0 - t) * (p1.X - p0.X) + 2.0 * t * (p2.X - p1.X);
            const double dy = 2.0 * (1.0 - t) * (p1.Y - p0.Y) + 2.0 * t * (p2.Y - p1.Y);
            return Point2I{static_cast<Int32>(std::llround(dx)), static_cast<Int32>(std::llround(dy))};
        }
    };
}  // namespace ASL::Geometry
