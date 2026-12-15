#pragma once

// ============================================================================
//  ASL/Mathematics/ComputationalGeometry.h
//  二维计算几何（Numerics::Vector2 之外的算法层）
//
//  内容
//  --------------------------------------------------------------------------
//    Point2<T> / Circle2<T> / PointOrientation / ClosestPairResultT<T>
//    ComputationalGeometry —— 叉积与方位、线段相交、点到线段距离、
//                             多边形面积 / 质心 / 凸性 / 点包含、
//                             Andrew 单调链凸包、最近点对、三点外接圆
//
//  约定
//  --------------------------------------------------------------------------
//    * 点类型为 Point2<T>（Point2<T> 是 T=T 的别名），避免与
//      ASL::Numerics::Vector2 同名；T 可以是 float/double/BigFloat/Rational，
//      整数坐标下叉积与面积判定全程精确；
//    * 判共线 / 判相交使用 1e-12 的绝对容差（坐标量级请自行归一化）；
//    * 凸包按逆时针返回，不含重复的首尾闭合点，默认剔除共线中间点；
//    * 最近点对用「按 x 排序 + 剪枝」实现，最坏 O(n²)、随机数据远快于此；
//      如需要严格的 O(n log n) 可换扫描线，接口保持不变。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "ScalarTraits.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>平面点（坐标类型可参数化）。</summary>
    /// <typeparam name="T">坐标类型。</typeparam>
    template <typename T = Float64>
    struct Point2
    {
        /// <summary>横坐标。</summary>
        T X = ScalarTraits<T>::Zero();
        /// <summary>纵坐标。</summary>
        T Y = ScalarTraits<T>::Zero();
    };

    /// <summary>Float64 平面点（最常用实例的短别名）。</summary>
    using PlanarPoint = Point2<Float64>;

    /// <summary>平面圆。</summary>
    /// <typeparam name="T">坐标类型。</typeparam>
    template <typename T = Float64>
    struct Circle2
    {
        /// <summary>圆心。</summary>
        Point2<T> Center;
        /// <summary>半径。</summary>
        T Radius = ScalarTraits<T>::Zero();
    };

    /// <summary>Float64 平面圆（最常用实例的短别名）。</summary>
    using PlanarCircle = Circle2<Float64>;

    /// <summary>三点的方位关系。</summary>
    enum class PointOrientation : UInt8
    {
        /// <summary>共线。</summary>
        Collinear,
        /// <summary>顺时针。</summary>
        Clockwise,
        /// <summary>逆时针。</summary>
        CounterClockwise
    };

    /// <summary>最近点对结果。</summary>
    /// <typeparam name="T">坐标类型。</typeparam>
    template <typename T = Float64>
    struct ClosestPairResultT
    {
        /// <summary>第一个点。</summary>
        Point2<T> First;
        /// <summary>第二个点。</summary>
        Point2<T> Second;
        /// <summary>两点距离。</summary>
        T Distance = ScalarTraits<T>::Zero();
        /// <summary>点数不足 2 时为 false。</summary>
        bool Found = false;
    };

    /// <summary>Float64 最近点对结果（短别名）。</summary>
    using ClosestPairResult = ClosestPairResultT<Float64>;

    /// <summary>二维计算几何静态门面。</summary>
    /// <typeparam name="T">坐标类型。</typeparam>
    template <typename T = Float64>
    class ComputationalGeometry final
    {
    private:
        /// <summary>几何容差。</summary>
        /// <returns>容差值。</returns>
        [[nodiscard]] static T Epsilon() noexcept { return ScalarTraits<T>::FromDouble(1e-12); }

        /// <summary>按 x、再按 y 的字典序。</summary>
        /// <param name="a">点 A。</param>
        /// <param name="b">点 B。</param>
        /// <returns>a 在 b 之前时 true。</returns>
        [[nodiscard]] static bool LexicographicLess(const Point2<T>& a,
                                                    const Point2<T>& b) noexcept
        {
            if (a.X != b.X) { return a.X < b.X; }
            return a.Y < b.Y;
        }

    public:
        /// <summary>叉积 (b−a)×(c−a)（等于三角形有向面积的两倍）。</summary>
        /// <param name="a">点 A。</param>
        /// <param name="b">点 B。</param>
        /// <param name="c">点 C。</param>
        /// <returns>叉积。</returns>
        [[nodiscard]] static T Cross(const Point2<T>& a, const Point2<T>& b,
                                           const Point2<T>& c) noexcept
        {
            return (b.X - a.X) * (c.Y - a.Y) - (b.Y - a.Y) * (c.X - a.X);
        }

        /// <summary>三点方位。</summary>
        /// <param name="a">点 A。</param>
        /// <param name="b">点 B。</param>
        /// <param name="c">点 C。</param>
        /// <returns>方位枚举。</returns>
        [[nodiscard]] static PointOrientation Orient(const Point2<T>& a,
                                                     const Point2<T>& b,
                                                     const Point2<T>& c) noexcept
        {
            const T value = Cross(a, b, c);
            if (value > Epsilon()) { return PointOrientation::CounterClockwise; }
            if (value < -Epsilon()) { return PointOrientation::Clockwise; }
            return PointOrientation::Collinear;
        }

        /// <summary>平方欧氏距离。</summary>
        /// <param name="a">点 A。</param>
        /// <param name="b">点 B。</param>
        /// <returns>距离平方。</returns>
        [[nodiscard]] static T SquaredDistance(const Point2<T>& a,
                                                     const Point2<T>& b) noexcept
        {
            const T dx = a.X - b.X;
            const T dy = a.Y - b.Y;
            return dx * dx + dy * dy;
        }

        /// <summary>欧氏距离。</summary>
        /// <param name="a">点 A。</param>
        /// <param name="b">点 B。</param>
        /// <returns>距离。</returns>
        [[nodiscard]] static T Distance(const Point2<T>& a,
                                              const Point2<T>& b) noexcept
        {
            return ScalarTraits<T>::Sqrt(SquaredDistance(a, b));
        }

        /// <summary>点是否落在闭线段 ab 上（要求先判共线）。</summary>
        /// <param name="point">待判点。</param>
        /// <param name="a">端点 A。</param>
        /// <param name="b">端点 B。</param>
        /// <returns>在线段上时 true。</returns>
        [[nodiscard]] static bool IsOnSegment(const Point2<T>& point,
                                              const Point2<T>& a,
                                              const Point2<T>& b) noexcept
        {
            if (ScalarTraits<T>::Abs(Cross(a, b, point)) > Epsilon()) { return false; }
            return point.X >= std::min(a.X, b.X) - Epsilon() &&
                   point.X <= std::max(a.X, b.X) + Epsilon() &&
                   point.Y >= std::min(a.Y, b.Y) - Epsilon() &&
                   point.Y <= std::max(a.Y, b.Y) + Epsilon();
        }

        /// <summary>线段 ab 与 cd 是否相交（含端点接触）。</summary>
        /// <param name="a">线段 1 端点 A。</param>
        /// <param name="b">线段 1 端点 B。</param>
        /// <param name="c">线段 2 端点 C。</param>
        /// <param name="d">线段 2 端点 D。</param>
        /// <returns>相交时 true。</returns>
        [[nodiscard]] static bool SegmentsIntersect(const Point2<T>& a,
                                                    const Point2<T>& b,
                                                    const Point2<T>& c,
                                                    const Point2<T>& d) noexcept
        {
            const PointOrientation o1 = Orient(a, b, c);
            const PointOrientation o2 = Orient(a, b, d);
            const PointOrientation o3 = Orient(c, d, a);
            const PointOrientation o4 = Orient(c, d, b);
            if (o1 != o2 && o3 != o4 &&
                o1 != PointOrientation::Collinear &&
                o2 != PointOrientation::Collinear &&
                o3 != PointOrientation::Collinear &&
                o4 != PointOrientation::Collinear)
            {
                return true;
            }
            return IsOnSegment(c, a, b) || IsOnSegment(d, a, b) ||
                   IsOnSegment(a, c, d) || IsOnSegment(b, c, d);
        }

        /// <summary>点到线段的最短距离。</summary>
        /// <param name="point">查询点。</param>
        /// <param name="a">端点 A。</param>
        /// <param name="b">端点 B。</param>
        /// <returns>最短距离。</returns>
        [[nodiscard]] static T PointToSegmentDistance(
            const Point2<T>& point, const Point2<T>& a,
            const Point2<T>& b) noexcept
        {
            const T dx = b.X - a.X;
            const T dy = b.Y - a.Y;
            const T lengthSquare = dx * dx + dy * dy;
            if (lengthSquare <= Epsilon()) { return Distance(point, a); }
            T t = ((point.X - a.X) * dx + (point.Y - a.Y) * dy) / lengthSquare;
            if (t < ScalarTraits<T>::Zero()) { t = ScalarTraits<T>::Zero(); }
            if (t > ScalarTraits<T>::One()) { t = ScalarTraits<T>::One(); }
            const Point2<T> projection{a.X + t * dx, a.Y + t * dy};
            return Distance(point, projection);
        }

        /// <summary>多边形有向面积（鞋带公式，逆时针为正）。</summary>
        /// <param name="polygon">按顺序给出的顶点。</param>
        /// <returns>有向面积。</returns>
        [[nodiscard]] static T SignedPolygonArea(
            const Collections::List<Point2<T>>& polygon) noexcept
        {
            const SizeType n = polygon.Count();
            if (n < 3) { return ScalarTraits<T>::Zero(); }
            T doubled = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < n; ++i)
            {
                const Point2<T>& current = polygon[i];
                const Point2<T>& next = polygon[(i + 1) % n];
                doubled += current.X * next.Y - next.X * current.Y;
            }
            // 用除法而不是乘 0.5：整数坐标下 FromDouble(0.5) 会截断成 0
            return doubled / ScalarTraits<T>::FromSize(2);
        }

        /// <summary>多边形面积（绝对值）。</summary>
        /// <param name="polygon">顶点序列。</param>
        /// <returns>面积。</returns>
        [[nodiscard]] static T PolygonArea(
            const Collections::List<Point2<T>>& polygon) noexcept
        {
            return ScalarTraits<T>::Abs(SignedPolygonArea(polygon));
        }

        /// <summary>多边形面积加权重心；退化时返回顶点算术平均。</summary>
        /// <param name="polygon">顶点序列。</param>
        /// <returns>重心。</returns>
        [[nodiscard]] static Point2<T> Centroid(
            const Collections::List<Point2<T>>& polygon) noexcept
        {
            const SizeType n = polygon.Count();
            Point2<T> result;
            if (n == 0) { return result; }
            T doubled = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < n; ++i)
            {
                const Point2<T>& current = polygon[i];
                const Point2<T>& next = polygon[(i + 1) % n];
                const T cross = current.X * next.Y - next.X * current.Y;
                doubled += cross;
                result.X += (current.X + next.X) * cross;
                result.Y += (current.Y + next.Y) * cross;
            }
            if (ScalarTraits<T>::Abs(doubled) < Epsilon())
            {
                result = Point2<T>();
                for (SizeType i = 0; i < n; ++i)
                {
                    result.X += polygon[i].X;
                    result.Y += polygon[i].Y;
                }
                result.X /= ScalarTraits<T>::FromSize(n);
                result.Y /= ScalarTraits<T>::FromSize(n);
                return result;
            }
            const T divisor = ScalarTraits<T>::FromSize(3) * doubled;
            result.X /= divisor;
            result.Y /= divisor;
            return result;
        }

        /// <summary>多边形是否为严格凸（所有相邻叉积同号且无共线）。</summary>
        /// <param name="polygon">顶点序列。</param>
        /// <returns>凸且顶点数 ≥3 时 true。</returns>
        [[nodiscard]] static bool IsConvex(
            const Collections::List<Point2<T>>& polygon) noexcept
        {
            const SizeType n = polygon.Count();
            if (n < 3) { return false; }
            bool positive = false;
            bool negative = false;
            for (SizeType i = 0; i < n; ++i)
            {
                const PointOrientation orientation = Orient(
                    polygon[i], polygon[(i + 1) % n], polygon[(i + 2) % n]);
                if (orientation == PointOrientation::Collinear) { return false; }
                if (orientation == PointOrientation::CounterClockwise) { positive = true; }
                else { negative = true; }
                if (positive && negative) { return false; }
            }
            return true;
        }

        /// <summary>点是否在多边形内（射线法，可选是否算边界）。</summary>
        /// <param name="polygon">顶点序列。</param>
        /// <param name="point">查询点。</param>
        /// <param name="includeBoundary">边界算作内部时 true。</param>
        /// <returns>在内部时 true。</returns>
        [[nodiscard]] static bool Contains(
            const Collections::List<Point2<T>>& polygon,
            const Point2<T>& point, bool includeBoundary = true)
        {
            const SizeType n = polygon.Count();
            if (n < 3) { return false; }
            bool inside = false;
            for (SizeType i = 0, j = n - 1; i < n; j = i++)
            {
                const Point2<T>& a = polygon[i];
                const Point2<T>& b = polygon[j];
                if (IsOnSegment(point, a, b)) { return includeBoundary; }
                const bool straddles = (a.Y > point.Y) != (b.Y > point.Y);
                if (straddles)
                {
                    const T crossing = a.X + (point.Y - a.Y) *
                        (b.X - a.X) / (b.Y - a.Y);
                    if (point.X < crossing) { inside = !inside; }
                }
            }
            return inside;
        }

        /// <summary>Andrew 单调链凸包（逆时针，不含闭合重复点）。</summary>
        /// <param name="points">输入点集（可含重复点）。</param>
        /// <param name="keepCollinear">是否保留边上的共线点。</param>
        /// <returns>凸包顶点。</returns>
        [[nodiscard]] static Collections::List<Point2<T>> ConvexHull(
            const Collections::List<Point2<T>>& points,
            bool keepCollinear = false)
        {
            std::vector<Point2<T>> sorted;
            sorted.reserve(points.Count());
            for (SizeType i = 0; i < points.Count(); ++i) { sorted.push_back(points[i]); }
            std::sort(sorted.begin(), sorted.end(), LexicographicLess);
            sorted.erase(std::unique(sorted.begin(), sorted.end(),
                                     [](const Point2<T>& a, const Point2<T>& b)
                                     { return a.X == b.X && a.Y == b.Y; }),
                         sorted.end());
            Collections::List<Point2<T>> result;
            if (sorted.size() < 3)
            {
                for (const Point2<T>& point : sorted) { result.Add(point); }
                return result;
            }
            std::vector<Point2<T>> hull;
            hull.reserve(sorted.size() * 2);
            const auto unwanted = [keepCollinear](const std::vector<Point2<T>>& chain,
                                                  const Point2<T>& candidate)
            {
                if (chain.size() < 2) { return false; }
                const T value = Cross(chain[chain.size() - 2],
                                            chain[chain.size() - 1], candidate);
                return keepCollinear ? value < (ScalarTraits<T>::Zero() - ScalarTraits<T>::FromDouble(1e-12)) : value <= ScalarTraits<T>::FromDouble(1e-12);
            };
            for (const Point2<T>& point : sorted)
            {
                while (unwanted(hull, point)) { hull.pop_back(); }
                hull.push_back(point);
            }
            const SizeType lowerSize = hull.size();
            for (SizeType i = sorted.size() - 1; i > 0; --i)
            {
                const Point2<T>& point = sorted[i - 1];
                while (hull.size() > lowerSize && unwanted(hull, point)) { hull.pop_back(); }
                hull.push_back(point);
            }
            if (!hull.empty()) { hull.pop_back(); }
            for (const Point2<T>& point : hull) { result.Add(point); }
            return result;
        }

        /// <summary>最近点对（按 x 排序 + 剪枝）。</summary>
        /// <param name="points">输入点集。</param>
        /// <returns>最近点对与距离；点数不足 2 时 Found=false。</returns>
        [[nodiscard]] static ClosestPairResultT<T> ClosestPair(
            const Collections::List<Point2<T>>& points)
        {
            std::vector<Point2<T>> sorted;
            sorted.reserve(points.Count());
            for (SizeType i = 0; i < points.Count(); ++i) { sorted.push_back(points[i]); }
            std::sort(sorted.begin(), sorted.end(), LexicographicLess);
            ClosestPairResultT<T> result;
            if (sorted.size() < 2) { return result; }
            T best = std::numeric_limits<T>::infinity();
            for (SizeType i = 0; i < sorted.size(); ++i)
            {
                for (SizeType j = i + 1; j < sorted.size(); ++j)
                {
                    const T dx = sorted[j].X - sorted[i].X;
                    if (dx * dx >= best) { break; }
                    const T distance = SquaredDistance(sorted[i], sorted[j]);
                    if (distance < best)
                    {
                        best = distance;
                        result.First = sorted[i];
                        result.Second = sorted[j];
                    }
                }
            }
            result.Distance = ScalarTraits<T>::Sqrt(best);
            result.Found = true;
            return result;
        }

        /// <summary>三点外接圆；共线时返回 false。</summary>
        /// <param name="a">点 A。</param>
        /// <param name="b">点 B。</param>
        /// <param name="c">点 C。</param>
        /// <param name="circle">外接圆输出。</param>
        /// <returns>存在外接圆时 true。</returns>
        [[nodiscard]] static bool TryCircumcircle(const Point2<T>& a,
                                                  const Point2<T>& b,
                                                  const Point2<T>& c,
                                                  Circle2<T>& circle) noexcept
        {
            const T d = ScalarTraits<T>::FromDouble(2.0) * (a.X * (b.Y - c.Y) + b.X * (c.Y - a.Y) +
                                    c.X * (a.Y - b.Y));
            if (ScalarTraits<T>::Abs(d) < Epsilon()) { return false; }
            const T a2 = a.X * a.X + a.Y * a.Y;
            const T b2 = b.X * b.X + b.Y * b.Y;
            const T c2 = c.X * c.X + c.Y * c.Y;
            circle.Center.X = (a2 * (b.Y - c.Y) + b2 * (c.Y - a.Y) +
                               c2 * (a.Y - b.Y)) / d;
            circle.Center.Y = (a2 * (c.X - b.X) + b2 * (a.X - c.X) +
                               c2 * (b.X - a.X)) / d;
            circle.Radius = Distance(circle.Center, a);
            return true;
        }
    };
}
