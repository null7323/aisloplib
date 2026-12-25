// ASL/Geometry/BboxContains.h
// 矩形包含判定工具
#ifndef ASL_GEOMETRY_BBOXCONTAINS_H
#define ASL_GEOMETRY_BBOXCONTAINS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Geometry
{
    /// <summary>矩形包含判定工具。</summary>
    class BboxContains final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BboxContains() = delete;
        /// <summary>判定点是否在闭矩形内。</summary>
        /// <param name="minX">左边界。</param>
        /// <param name="minY">上边界。</param>
        /// <param name="maxX">右边界。</param>
        /// <param name="maxY">下边界。</param>
        /// <param name="x">点横坐标。</param>
        /// <param name="y">点纵坐标。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool Contains(Int32 minX, Int32 minY, Int32 maxX, Int32 maxY, Int32 x, Int32 y) noexcept
        {
            return x >= minX && x <= maxX && y >= minY && y <= maxY;
        }
        /// <summary>矩形面积（边界无效返回 0）。</summary>
        /// <param name="minX">左边界。</param>
        /// <param name="minY">上边界。</param>
        /// <param name="maxX">右边界。</param>
        /// <param name="maxY">下边界。</param>
        /// <returns>面积。</returns>
        [[nodiscard]] static Int32 Area(Int32 minX, Int32 minY, Int32 maxX, Int32 maxY) noexcept
        {
            if (maxX < minX || maxY < minY) { return 0; } return (maxX - minX) * (maxY - minY);
        }
        /// <summary>判定两个闭矩形是否重叠。</summary>
        /// <param name="ax0">A 左边界。</param>
        /// <param name="ay0">A 上边界。</param>
        /// <param name="ax1">A 右边界。</param>
        /// <param name="ay1">A 下边界。</param>
        /// <param name="bx0">B 左边界。</param>
        /// <param name="by0">B 上边界。</param>
        /// <param name="bx1">B 右边界。</param>
        /// <param name="by1">B 下边界。</param>
        /// <returns>重叠返回 true。</returns>
        [[nodiscard]] static bool Overlaps(Int32 ax0, Int32 ay0, Int32 ax1, Int32 ay1, Int32 bx0, Int32 by0, Int32 bx1, Int32 by1) noexcept
        {
            return ax0 <= bx1 && bx0 <= ax1 && ay0 <= by1 && by0 <= ay1;
        }
        /// <summary>求矩形中心（整数除法）。</summary>
        /// <param name="minX">左边界。</param>
        /// <param name="minY">上边界。</param>
        /// <param name="maxX">右边界。</param>
        /// <param name="maxY">下边界。</param>
        /// <param name="cx">输出中心横坐标。</param>
        /// <param name="cy">输出中心纵坐标。</param>
        /// <returns>无返回值。</returns>
        static void Center(Int32 minX, Int32 minY, Int32 maxX, Int32 maxY, Int32& cx, Int32& cy) noexcept
        {
            cx = (minX + maxX) / 2; cy = (minY + maxY) / 2;
        }
    };
}
#endif  // ASL_GEOMETRY_BBOXCONTAINS_H
