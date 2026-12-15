#pragma once

// ============================================================================
//  ASL/Geometry/MinimumEnclosingBall.h
//  最小包围圆 / 最小包围球（Welzl 随机增量）
//
//  背景
//  --------------------------------------------------------------------------
//  点云包围体、碰撞宽相位、UI 命中圈都需要「包含全部点的最小圆/球」。
//  最优解由 2 或 3 个点（圆）、2/3/4 个点（球）决定。Welzl 算法先随机打乱，
//  再递归：若当前点已在包围体内则跳过，否则把它加入边界并重算。
//  期望复杂度 O(n)（随机顺序），实现上是「固定种子的确定性打乱」，
//  因此同一输入总得到同一结果。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 空点集返回 Valid=false；单点返回半径 0 的圆/球；
//  * 共线三点的圆取最远两点为直径；共面四点的球回退到 2/3 点子集；
//  * 包含判定使用相对容差 1e-9（按半径缩放），退化输入不会因浮点噪声
//    被误判为“不包含”；
//  * 输入点为拷贝，调用方的顺序不被修改。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace ASL::Geometry
{
    /// <summary>二维点。</summary>
    struct EnclosingPoint2 final
    {
        /// <summary>字段 <c>X</c>：保存所属类型的状态。</summary>
        Float64 X = 0.0;
        /// <summary>字段 <c>Y</c>：保存所属类型的状态。</summary>
        Float64 Y = 0.0;
    };

    /// <summary>二维包围圆。</summary>
    struct EnclosingCircle final
    {
        /// <summary>字段 <c>Center</c>：保存所属类型的状态。</summary>
        EnclosingPoint2 Center;
        /// <summary>字段 <c>Radius</c>：保存所属类型的状态。</summary>
        Float64 Radius = 0.0;
        /// <summary>字段 <c>Valid</c>：保存所属类型的状态。</summary>
        bool Valid = false;
    };

    /// <summary>三维点。</summary>
    struct EnclosingPoint3 final
    {
        /// <summary>字段 <c>X</c>：保存所属类型的状态。</summary>
        Float64 X = 0.0;
        /// <summary>字段 <c>Y</c>：保存所属类型的状态。</summary>
        Float64 Y = 0.0;
        /// <summary>字段 <c>Z</c>：保存所属类型的状态。</summary>
        Float64 Z = 0.0;
    };

    /// <summary>三维包围球。</summary>
    struct EnclosingSphere final
    {
        /// <summary>字段 <c>Center</c>：保存所属类型的状态。</summary>
        EnclosingPoint3 Center;
        /// <summary>字段 <c>Radius</c>：保存所属类型的状态。</summary>
        Float64 Radius = 0.0;
        /// <summary>字段 <c>Valid</c>：保存所属类型的状态。</summary>
        bool Valid = false;
    };

    /// <summary>最小包围体。</summary>
    class MinimumEnclosingBall final
    {
    public:
        /// <summary>构造 <c>MinimumEnclosingBall</c>：按参数初始化实例。</summary>
        MinimumEnclosingBall() = delete;

        /// <summary>最小包围圆。</summary>
        [[nodiscard]] static EnclosingCircle MinimumCircle(
            std::vector<EnclosingPoint2> points)
        {
            if (points.empty())
            {
                return EnclosingCircle{};
            }
            Shuffle(points);
            std::vector<EnclosingPoint2> boundary;
            boundary.reserve(3);
            return Mec2(points, points.size(), boundary);
        }

        /// <summary>最小包围球。</summary>
        [[nodiscard]] static EnclosingSphere MinimumSphere(
            std::vector<EnclosingPoint3> points)
        {
            if (points.empty())
            {
                return EnclosingSphere{};
            }
            Shuffle(points);
            std::vector<EnclosingPoint3> boundary;
            boundary.reserve(4);
            return Mec3(points, points.size(), boundary);
        }

    private:
        /// <summary>确定性 SplitMix64。</summary>
        static UInt64 NextRandom(UInt64& state) noexcept
        {
            state += 0x9E3779B97F4A7C15ull;
            UInt64 value = state;
            value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
            value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
            return value ^ (value >> 31);
        }

        /// <summary>原地打乱。</summary>
        template <typename Point>
        static void Shuffle(std::vector<Point>& points) noexcept
        {
            UInt64 state = 0x5EEDBEC5ull;
            for (SizeType index = points.size(); index > 1; --index)
            {
                const SizeType other =
                    static_cast<SizeType>(NextRandom(state) % index);
                std::swap(points[index - 1], points[other]);
            }
        }

        /// <summary>二维距离平方。</summary>
        [[nodiscard]] static Float64 DistanceSquared(const EnclosingPoint2& left,
                                                      const EnclosingPoint2& right) noexcept
        {
            const Float64 dx = left.X - right.X;
            const Float64 dy = left.Y - right.Y;
            return dx * dx + dy * dy;
        }

        /// <summary>点是否在圆内（含容差）。</summary>
        [[nodiscard]] static bool Contains(const EnclosingCircle& circle,
                                           const EnclosingPoint2& point) noexcept
        {
            if (!circle.Valid)
            {
                return false;
            }
            const Float64 tolerance = 1e-9 * std::max(1.0, circle.Radius);
            const Float64 allowed = circle.Radius + tolerance;
            return DistanceSquared(circle.Center, point) <= allowed * allowed;
        }

        /// <summary>两点直径圆。</summary>
        [[nodiscard]] static EnclosingCircle CircleFrom2(
            const EnclosingPoint2& a, const EnclosingPoint2& b) noexcept
        {
            EnclosingCircle circle;
            circle.Center.X = 0.5 * (a.X + b.X);
            circle.Center.Y = 0.5 * (a.Y + b.Y);
            circle.Radius = 0.5 * std::sqrt(DistanceSquared(a, b));
            circle.Valid = true;
            return circle;
        }

        /// <summary>三点外接圆；共线时退化为最远两点。</summary>
        [[nodiscard]] static EnclosingCircle CircleFrom3(
            const EnclosingPoint2& a, const EnclosingPoint2& b,
            const EnclosingPoint2& c) noexcept
        {
            const Float64 bx = b.X - a.X;
            const Float64 by = b.Y - a.Y;
            const Float64 cx = c.X - a.X;
            const Float64 cy = c.Y - a.Y;
            const Float64 determinant = 2.0 * (bx * cy - by * cx);
            const Float64 scale = std::max({1.0, std::fabs(bx), std::fabs(by),
                                            std::fabs(cx), std::fabs(cy)});
            if (std::fabs(determinant) > 1e-12 * scale * scale)
            {
                const Float64 bLength = bx * bx + by * by;
                const Float64 cLength = cx * cx + cy * cy;
                const Float64 ux = (cy * bLength - by * cLength) / determinant;
                const Float64 uy = (bx * cLength - cx * bLength) / determinant;
                EnclosingCircle circle;
                circle.Center.X = a.X + ux;
                circle.Center.Y = a.Y + uy;
                circle.Radius = std::sqrt(ux * ux + uy * uy);
                circle.Valid = true;
                return circle;
            }
            const Float64 ab = DistanceSquared(a, b);
            const Float64 ac = DistanceSquared(a, c);
            const Float64 bc = DistanceSquared(b, c);
            if (ab >= ac && ab >= bc)
            {
                return CircleFrom2(a, b);
            }
            if (ac >= ab && ac >= bc)
            {
                return CircleFrom2(a, c);
            }
            return CircleFrom2(b, c);
        }

        /// <summary>边界点（0..3 个）对应的最小圆。</summary>
        [[nodiscard]] static EnclosingCircle TrivialCircle(
            const std::vector<EnclosingPoint2>& boundary) noexcept
        {
            switch (boundary.size())
            {
            case 0:
                return EnclosingCircle{};
            case 1:
            {
                EnclosingCircle circle;
                circle.Center = boundary[0];
                circle.Radius = 0.0;
                circle.Valid = true;
                return circle;
            }
            case 2:
                return CircleFrom2(boundary[0], boundary[1]);
            default:
                return CircleFrom3(boundary[0], boundary[1], boundary[2]);
            }
        }

        /// <summary>Welzl 递归（二维）。</summary>
        [[nodiscard]] static EnclosingCircle Mec2(
            std::vector<EnclosingPoint2>& points, SizeType count,
            std::vector<EnclosingPoint2>& boundary)
        {
            if (count == 0 || boundary.size() == 3)
            {
                return TrivialCircle(boundary);
            }
            const EnclosingPoint2 point = points[count - 1];
            EnclosingCircle circle = Mec2(points, count - 1, boundary);
            if (Contains(circle, point))
            {
                return circle;
            }
            boundary.push_back(point);
            circle = Mec2(points, count - 1, boundary);
            boundary.pop_back();
            return circle;
        }

        /// <summary>三维距离平方。</summary>
        [[nodiscard]] static Float64 DistanceSquared(const EnclosingPoint3& left,
                                                      const EnclosingPoint3& right) noexcept
        {
            const Float64 dx = left.X - right.X;
            const Float64 dy = left.Y - right.Y;
            const Float64 dz = left.Z - right.Z;
            return dx * dx + dy * dy + dz * dz;
        }

        /// <summary>点是否在球内（含容差）。</summary>
        [[nodiscard]] static bool Contains(const EnclosingSphere& sphere,
                                           const EnclosingPoint3& point) noexcept
        {
            if (!sphere.Valid)
            {
                return false;
            }
            const Float64 tolerance = 1e-9 * std::max(1.0, sphere.Radius);
            const Float64 allowed = sphere.Radius + tolerance;
            return DistanceSquared(sphere.Center, point) <= allowed * allowed;
        }

        /// <summary>两点直径球。</summary>
        [[nodiscard]] static EnclosingSphere SphereFrom2(
            const EnclosingPoint3& a, const EnclosingPoint3& b) noexcept
        {
            EnclosingSphere sphere;
            sphere.Center.X = 0.5 * (a.X + b.X);
            sphere.Center.Y = 0.5 * (a.Y + b.Y);
            sphere.Center.Z = 0.5 * (a.Z + b.Z);
            sphere.Radius = 0.5 * std::sqrt(DistanceSquared(a, b));
            sphere.Valid = true;
            return sphere;
        }

        /// <summary>三点外接球（在三点确定的平面内）；共线时取最远两点。</summary>
        [[nodiscard]] static EnclosingSphere SphereFrom3(
            const EnclosingPoint3& a, const EnclosingPoint3& b,
            const EnclosingPoint3& c) noexcept
        {
            const Float64 ax = b.X - a.X;
            const Float64 ay = b.Y - a.Y;
            const Float64 az = b.Z - a.Z;
            const Float64 bx = c.X - a.X;
            const Float64 by = c.Y - a.Y;
            const Float64 bz = c.Z - a.Z;
            const Float64 aa = ax * ax + ay * ay + az * az;
            const Float64 bb = bx * bx + by * by + bz * bz;
            const Float64 ab = ax * bx + ay * by + az * bz;
            const Float64 determinant = aa * bb - ab * ab;
            const Float64 scale = std::max({1.0, aa, bb});
            if (std::fabs(determinant) > 1e-12 * scale * scale)
            {
                const Float64 rhsA = 0.5 * aa;
                const Float64 rhsB = 0.5 * bb;
                const Float64 s = (rhsA * bb - ab * rhsB) / determinant;
                const Float64 t = (aa * rhsB - ab * rhsA) / determinant;
                EnclosingSphere sphere;
                sphere.Center.X = a.X + s * ax + t * bx;
                sphere.Center.Y = a.Y + s * ay + t * by;
                sphere.Center.Z = a.Z + s * az + t * bz;
                sphere.Radius = std::sqrt(DistanceSquared(sphere.Center, a));
                sphere.Valid = true;
                return sphere;
            }
            const Float64 ab2 = DistanceSquared(a, b);
            const Float64 ac2 = DistanceSquared(a, c);
            const Float64 bc2 = DistanceSquared(b, c);
            if (ab2 >= ac2 && ab2 >= bc2)
            {
                return SphereFrom2(a, b);
            }
            if (ac2 >= ab2 && ac2 >= bc2)
            {
                return SphereFrom2(a, c);
            }
            return SphereFrom2(b, c);
        }

        /// <summary>四点外接球（Cramer 法则）；共面时返回无效。</summary>
        [[nodiscard]] static EnclosingSphere SphereFrom4(
            const EnclosingPoint3& a, const EnclosingPoint3& b,
            const EnclosingPoint3& c, const EnclosingPoint3& d) noexcept
        {
            const Float64 ax = b.X - a.X;
            const Float64 ay = b.Y - a.Y;
            const Float64 az = b.Z - a.Z;
            const Float64 bx = c.X - a.X;
            const Float64 by = c.Y - a.Y;
            const Float64 bz = c.Z - a.Z;
            const Float64 cx = d.X - a.X;
            const Float64 cy = d.Y - a.Y;
            const Float64 cz = d.Z - a.Z;
            const Float64 determinant =
                ax * (by * cz - bz * cy)
                - ay * (bx * cz - bz * cx)
                + az * (bx * cy - by * cx);
            const Float64 scale = std::max({1.0, std::fabs(ax), std::fabs(ay),
                                            std::fabs(az), std::fabs(bx),
                                            std::fabs(by), std::fabs(bz),
                                            std::fabs(cx), std::fabs(cy),
                                            std::fabs(cz)});
            if (std::fabs(determinant) <= 1e-12 * scale * scale * scale)
            {
                return EnclosingSphere{};
            }
            const Float64 rhsA = 0.5 * (ax * ax + ay * ay + az * az);
            const Float64 rhsB = 0.5 * (bx * bx + by * by + bz * bz);
            const Float64 rhsC = 0.5 * (cx * cx + cy * cy + cz * cz);
            // v = (rhsA·(b×c) + rhsB·(c×a) + rhsC·(a×b)) / det
            const Float64 bcx = by * cz - bz * cy;
            const Float64 bcy = bz * cx - bx * cz;
            const Float64 bcz = bx * cy - by * cx;
            const Float64 cax = cy * az - cz * ay;
            const Float64 cay = cz * ax - cx * az;
            const Float64 caz = cx * ay - cy * ax;
            const Float64 abx = ay * bz - az * by;
            const Float64 aby = az * bx - ax * bz;
            const Float64 abz = ax * by - ay * bx;
            EnclosingSphere sphere;
            sphere.Center.X = a.X
                              + (rhsA * bcx + rhsB * cax + rhsC * abx) / determinant;
            sphere.Center.Y = a.Y
                              + (rhsA * bcy + rhsB * cay + rhsC * aby) / determinant;
            sphere.Center.Z = a.Z
                              + (rhsA * bcz + rhsB * caz + rhsC * abz) / determinant;
            sphere.Radius = std::sqrt(DistanceSquared(sphere.Center, a));
            sphere.Valid = true;
            return sphere;
        }

        /// <summary>边界点（0..4 个）对应的最小球。</summary>
        [[nodiscard]] static EnclosingSphere TrivialSphere(
            const std::vector<EnclosingPoint3>& boundary) noexcept
        {
            switch (boundary.size())
            {
            case 0:
                return EnclosingSphere{};
            case 1:
            {
                EnclosingSphere sphere;
                sphere.Center = boundary[0];
                sphere.Radius = 0.0;
                sphere.Valid = true;
                return sphere;
            }
            case 2:
                return SphereFrom2(boundary[0], boundary[1]);
            case 3:
                return SphereFrom3(boundary[0], boundary[1], boundary[2]);
            default:
                break;
            }
            EnclosingSphere direct = SphereFrom4(boundary[0], boundary[1],
                                                 boundary[2], boundary[3]);
            if (direct.Valid)
            {
                return direct;
            }
            // 共面：尝试所有 2/3 点子集，取半径最小且包含全部边界点者。
            EnclosingSphere best;
            const auto consider = [&](const EnclosingSphere& candidate)
            {
                if (!candidate.Valid)
                {
                    return;
                }
                for (const EnclosingPoint3& point : boundary)
                {
                    if (!Contains(candidate, point))
                    {
                        return;
                    }
                }
                if (!best.Valid || candidate.Radius < best.Radius)
                {
                    best = candidate;
                }
            };
            for (SizeType first = 0; first < 4; ++first)
            {
                for (SizeType second = first + 1; second < 4; ++second)
                {
                    consider(SphereFrom2(boundary[first], boundary[second]));
                }
            }
            for (SizeType first = 0; first < 4; ++first)
            {
                for (SizeType second = first + 1; second < 4; ++second)
                {
                    for (SizeType third = second + 1; third < 4; ++third)
                    {
                        consider(SphereFrom3(boundary[first], boundary[second],
                                             boundary[third]));
                    }
                }
            }
            return best;
        }

        /// <summary>Welzl 递归（三维）。</summary>
        [[nodiscard]] static EnclosingSphere Mec3(
            std::vector<EnclosingPoint3>& points, SizeType count,
            std::vector<EnclosingPoint3>& boundary)
        {
            if (count == 0 || boundary.size() == 4)
            {
                return TrivialSphere(boundary);
            }
            const EnclosingPoint3 point = points[count - 1];
            EnclosingSphere sphere = Mec3(points, count - 1, boundary);
            if (Contains(sphere, point))
            {
                return sphere;
            }
            boundary.push_back(point);
            sphere = Mec3(points, count - 1, boundary);
            boundary.pop_back();
            return sphere;
        }
    };
}  // namespace ASL::Geometry
