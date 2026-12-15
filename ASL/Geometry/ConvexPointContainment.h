#pragma once

// ============================================================================
//  ASL/Geometry/ConvexPointContainment.h
//  凸多边形点包含判定：叉积同号法（O(n)，无需除法）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  射线法（ray casting）对凹多边形通用但要处理边界与浮点；凸多边形有更简单
//  的判据：点对所有边的叉积同号即在内。GJK/碰撞预筛选、凸包查询都会用到。
//  本文件实现该判据，可用 Python 独立对拍。
//
//  实现要点
//  * 顶点按一致方向（顺时针或逆时针）给出；
//  * 对每条边计算 (b-a)×(p-a)，若出现与首个非零叉积相反符号即在外；
//  * 叉积为 0 视为在边上（返回 true）。
//
//  边界
//  --------------------------------------------------------------------------
//  顶点数 <3 返回 false；不检查顶点顺序一致性（乱序结果未定义）。
// ============================================================================

#include "../Core/Types.h"
#include "PolygonClipping.h"

namespace ASL::Geometry
{
    /// <summary>凸多边形点包含判定。</summary>
    class ConvexPointContainment final
    {
    public:
        /// <summary>构造 <c>ConvexPointContainment</c>：按参数初始化实例。</summary>
        ConvexPointContainment() = delete;

        /// <summary>判断点是否在凸多边形内（含边界）。</summary>
        /// <param name="vertices">顶点（一致方向）。</param>
        /// <param name="count">顶点数。</param>
        /// <param name="point">查询点。</param>
        /// <returns>在内返回 true。</returns>
        [[nodiscard]] static bool Contains(const Point2I* vertices, SizeType count,
                                           Point2I point) noexcept
        {
            if (vertices == nullptr || count < 3)
            {
                return false;
            }
            Int32 sign = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Point2I a = vertices[i];
                const Point2I b = vertices[(i + 1) % count];
                const Int64 cross = static_cast<Int64>(b.X - a.X) * (point.Y - a.Y)
                    - static_cast<Int64>(b.Y - a.Y) * (point.X - a.X);
                if (cross != 0)
                {
                    const Int32 current = (cross > 0) ? 1 : -1;
                    if (sign == 0)
                    {
                        sign = current;
                    }
                    else if (sign != current)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>多边形有向面积的两倍（正为逆时针）。</summary>
        /// <param name="vertices">顶点。</param>
        /// <param name="count">顶点数。</param>
        /// <returns>两倍有向面积。</returns>
        [[nodiscard]] static Int64 SignedArea2(const Point2I* vertices, SizeType count) noexcept
        {
            if (vertices == nullptr || count < 3)
            {
                return 0;
            }
            Int64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Point2I a = vertices[i];
                const Point2I b = vertices[(i + 1) % count];
                total += static_cast<Int64>(a.X) * b.Y - static_cast<Int64>(b.X) * a.Y;
            }
            return total;
        }
    };
}  // namespace ASL::Geometry
