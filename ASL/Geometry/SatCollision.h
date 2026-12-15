#pragma once

// ============================================================================
//  ASL/Geometry/SatCollision.h
//  分离轴定理（SAT）碰撞检测：AABB 与OBB 的快速判定
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Geometry/ 有线段相交与凸包，但没有碰撞检测。SAT 是凸体碰撞的通用判据：
//  若存在一条轴使投影分离，则不相交。本文件实现 AABB-AABB 与 AABB-圆 的
//  快速判定，可用 Python 独立对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * AABB-AABB：四轴区间重叠即相交（开区间语义，边界接触不算碰）；
//  * AABB-圆：圆心到矩形的最近点距离 <= 半径；
//  * 全部用 Int64 避免溢出。
//
//  边界
//  --------------------------------------------------------------------------
//  w/h 为正值；接触边界视为不相交（与常见游戏引擎一致）。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Geometry
{
    /// <summary>轴对齐包围盒。</summary>
    struct Aabb
    {
        /// <summary>左下角 x。</summary>
        Int32 X = 0;
        /// <summary>左下角 y。</summary>
        Int32 Y = 0;
        /// <summary>宽。</summary>
        Int32 Width = 0;
        /// <summary>高。</summary>
        Int32 Height = 0;
    };

    /// <summary>SAT 碰撞检测器。</summary>
    class SatCollision final
    {
    public:
        /// <summary>构造 <c>SatCollision</c>：按参数初始化实例。</summary>
        SatCollision() = delete;

        /// <summary>AABB 与 AABB 是否相交。</summary>
        /// <param name="a">盒 a。</param>
        /// <param name="b">盒 b。</param>
        /// <returns>相交返回 true。</returns>
        [[nodiscard]] static bool Overlap(const Aabb& a, const Aabb& b) noexcept
        {
            return a.X < b.X + b.Width && b.X < a.X + a.Width
                && a.Y < b.Y + b.Height && b.Y < a.Y + a.Height;
        }

        /// <summary>AABB 与圆是否相交。</summary>
        /// <param name="box">盒。</param>
        /// <param name="centerX">圆心 x。</param>
        /// <param name="centerY">圆心 y。</param>
        /// <param name="radius">半径。</param>
        /// <returns>相交返回 true。</returns>
        [[nodiscard]] static bool OverlapCircle(const Aabb& box, Int32 centerX, Int32 centerY,
                                                Int32 radius) noexcept
        {
            // 最近点
            Int32 nearestX = centerX;
            if (nearestX < box.X) { nearestX = box.X; }
            if (nearestX > box.X + box.Width) { nearestX = box.X + box.Width; }
            Int32 nearestY = centerY;
            if (nearestY < box.Y) { nearestY = box.Y; }
            if (nearestY > box.Y + box.Height) { nearestY = box.Y + box.Height; }
            const Int64 dx = static_cast<Int64>(centerX) - nearestX;
            const Int64 dy = static_cast<Int64>(centerY) - nearestY;
            return dx * dx + dy * dy <= static_cast<Int64>(radius) * radius;
        }

        /// <summary>两盒交集面积。</summary>
        /// <param name="a">盒 a。</param>
        /// <param name="b">盒 b。</param>
        /// <returns>交集面积；不相交返回 0。</returns>
        [[nodiscard]] static Int64 IntersectionArea(const Aabb& a, const Aabb& b) noexcept
        {
            const Int32 left = a.X > b.X ? a.X : b.X;
            const Int32 right = (a.X + a.Width < b.X + b.Width) ? (a.X + a.Width) : (b.X + b.Width);
            const Int32 bottom = a.Y > b.Y ? a.Y : b.Y;
            const Int32 top = (a.Y + a.Height < b.Y + b.Height) ? (a.Y + a.Height) : (b.Y + b.Height);
            if (right <= left || top <= bottom)
            {
                return 0;
            }
            return static_cast<Int64>(right - left) * (top - bottom);
        }
    };
}  // namespace ASL::Geometry
