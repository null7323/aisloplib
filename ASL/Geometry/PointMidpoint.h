// ASL/Geometry/PointMidpoint.h
// 二维中点工具
#ifndef ASL_GEOMETRY_POINTMIDPOINT_H
#define ASL_GEOMETRY_POINTMIDPOINT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Geometry
{
    /// <summary>二维中点工具。</summary>
    class PointMidpoint final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PointMidpoint() = delete;
        /// <summary>求两点中点（整数除法向零截断）。</summary>
        /// <param name="x0">第一点横坐标。</param>
        /// <param name="y0">第一点纵坐标。</param>
        /// <param name="x1">第二点横坐标。</param>
        /// <param name="y1">第二点纵坐标。</param>
        /// <param name="mx">输出中点横坐标。</param>
        /// <param name="my">输出中点纵坐标。</param>
        /// <returns>无返回值。</returns>
        static void Of(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Int32& mx, Int32& my) noexcept
        {
            mx = (x0 + x1) / 2; my = (y0 + y1) / 2;
        }
        /// <summary>两点间欧氏距离平方（64 位防溢出后截断）。</summary>
        /// <param name="x0">第一点横坐标。</param>
        /// <param name="y0">第一点纵坐标。</param>
        /// <param name="x1">第二点横坐标。</param>
        /// <param name="y1">第二点纵坐标。</param>
        /// <returns>距离平方。</returns>
        [[nodiscard]] static Int32 SquaredDistance(Int32 x0, Int32 y0, Int32 x1, Int32 y1) noexcept
        {
            const Int64 dx = static_cast<Int64>(x1) - x0; const Int64 dy = static_cast<Int64>(y1) - y0; return static_cast<Int32>(dx * dx + dy * dy);
        }
        /// <summary>判定两点是否共竖线。</summary>
        /// <param name="x0">第一点横坐标。</param>
        /// <param name="y0">第一点纵坐标。</param>
        /// <param name="x1">第二点横坐标。</param>
        /// <param name="y1">第二点纵坐标。</param>
        /// <returns>横坐标相等返回 true。</returns>
        [[nodiscard]] static bool SameX(Int32 x0, Int32 y0, Int32 x1, Int32 y1) noexcept
        {
            (void)y0; (void)y1; return x0 == x1;
        }
        /// <summary>判定两点是否共横线。</summary>
        /// <param name="x0">第一点横坐标。</param>
        /// <param name="y0">第一点纵坐标。</param>
        /// <param name="x1">第二点横坐标。</param>
        /// <param name="y1">第二点纵坐标。</param>
        /// <returns>纵坐标相等返回 true。</returns>
        [[nodiscard]] static bool SameY(Int32 x0, Int32 y0, Int32 x1, Int32 y1) noexcept
        {
            (void)x0; (void)x1; return y0 == y1;
        }
    };
}
#endif  // ASL_GEOMETRY_POINTMIDPOINT_H
