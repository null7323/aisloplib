#pragma once

// ============================================================================
//  Extension/Algorithms/PolylineSimplification.h
//  折线简化：Ramer–Douglas–Peucker（迭代显式栈，无递归）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  几何模块有距离、交点与凸包，但没有"在误差内减少折线顶点"的算法。
//  RDP 是地图/轨迹压缩的基线算法：递归地把离首尾线段最远的点保留下来，
//  直到所有被丢弃的点都在 `tolerance` 之内。本实现用显式栈，避免长折线
//  递归过深。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 输入是 `(x, y)` 点序列，首尾点**永远保留**；
//  * 距离是点到线段的垂直距离（线段退化为点时取点距）；
//  * `tolerance < 0` 按 0 处理（保留所有不在直线上的点）；
//  * 容量/指针：`keep` 至少 `count` 个元素；空指针或 `count == 0` 返回 0。
//
//  复杂度
//  --------------------------------------------------------------------------
//  最坏 O(n²)（每次线性扫描子区间），典型 O(n log n)；额外空间 O(n)。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>二维点。</summary>
    struct SimplificationPoint final
    {
        /// <summary>横坐标。</summary>
        double X = 0.0;
        /// <summary>纵坐标。</summary>
        double Y = 0.0;
    };

    /// <summary>折线简化。</summary>
    class PolylineSimplification final
    {
    public:
        /// <summary>Ramer–Douglas–Peucker 简化。</summary>
        /// <param name="points">折线点序列。</param>
        /// <param name="count">点数。</param>
        /// <param name="tolerance">最大允许偏差。</param>
        /// <param name="keep">输出保留标记，长度至少 `count`。</param>
        /// <returns>保留点数。</returns>
        [[nodiscard]] static SizeType RamerDouglasPeucker(const SimplificationPoint* points,
                                                          SizeType count, double tolerance,
                                                          bool* keep)
        {
            if (points == nullptr || keep == nullptr || count == 0)
            {
                return 0;
            }
            const double limit = (tolerance > 0.0) ? tolerance * tolerance : 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                keep[i] = false;
            }
            keep[0] = true;
            keep[count - 1] = true;
            if (count <= 2)
            {
                return count;
            }

            std::vector<UInt32> stack;
            stack.reserve(2 * count);
            stack.push_back(0);
            stack.push_back(static_cast<UInt32>(count - 1));
            while (!stack.empty())
            {
                const UInt32 end = stack.back();
                stack.pop_back();
                const UInt32 start = stack.back();
                stack.pop_back();
                if (end <= start + 1)
                {
                    continue;
                }
                double worst = -1.0;
                UInt32 worstIndex = start;
                for (UInt32 i = start + 1; i < end; ++i)
                {
                    const double distance = SquaredDistanceToSegment(points[i], points[start], points[end]);
                    if (distance > worst)
                    {
                        worst = distance;
                        worstIndex = i;
                    }
                }
                if (worst > limit)
                {
                    keep[worstIndex] = true;
                    if (worstIndex > start + 1)
                    {
                        stack.push_back(start);
                        stack.push_back(worstIndex);
                    }
                    if (end > worstIndex + 1)
                    {
                        stack.push_back(worstIndex);
                        stack.push_back(end);
                    }
                }
            }

            SizeType kept = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (keep[i])
                {
                    ++kept;
                }
            }
            return kept;
        }

    private:
        /// <summary>点到线段的距离平方。</summary>
        [[nodiscard]] static double SquaredDistanceToSegment(const SimplificationPoint& point,
                                                             const SimplificationPoint& start,
                                                             const SimplificationPoint& end) noexcept
        {
            const double dx = end.X - start.X;
            const double dy = end.Y - start.Y;
            const double lengthSquared = dx * dx + dy * dy;
            double parameter = 0.0;
            if (lengthSquared > 0.0)
            {
                parameter = ((point.X - start.X) * dx + (point.Y - start.Y) * dy) / lengthSquared;
                if (parameter < 0.0)
                {
                    parameter = 0.0;
                }
                else if (parameter > 1.0)
                {
                    parameter = 1.0;
                }
            }
            const double nearestX = start.X + parameter * dx;
            const double nearestY = start.Y + parameter * dy;
            const double offsetX = point.X - nearestX;
            const double offsetY = point.Y - nearestY;
            return offsetX * offsetX + offsetY * offsetY;
        }
    };
}  // namespace ASL::Algorithms
