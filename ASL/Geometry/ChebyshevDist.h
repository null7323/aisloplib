// ASL/Geometry/ChebyshevDist.h
// 切比雪夫距离工具
#ifndef ASL_GEOMETRY_CHEBYSHEVDIST_H
#define ASL_GEOMETRY_CHEBYSHEVDIST_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Geometry
{
    /// <summary>切比雪夫距离工具。</summary>
    class ChebyshevDist final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ChebyshevDist() = delete;
        /// <summary>切比雪夫距离。</summary>
        /// <param name="x0">第一点横坐标。</param>
        /// <param name="y0">第一点纵坐标。</param>
        /// <param name="x1">第二点横坐标。</param>
        /// <param name="y1">第二点纵坐标。</param>
        /// <returns>距离值。</returns>
        [[nodiscard]] static Int32 Compute(Int32 x0, Int32 y0, Int32 x1, Int32 y1) noexcept
        {
            const Int32 dx = x0 > x1 ? x0 - x1 : x1 - x0; const Int32 dy = y0 > y1 ? y0 - y1 : y1 - y0; return dx > dy ? dx : dy;
        }
        /// <summary>点到原点的距离。</summary>
        /// <param name="x">横坐标。</param>
        /// <param name="y">纵坐标。</param>
        /// <returns>距离值。</returns>
        [[nodiscard]] static Int32 FromOrigin(Int32 x, Int32 y) noexcept
        {
            return Compute(0, 0, x, y);
        }
        /// <summary>判定两点距离是否不超过半径。</summary>
        /// <param name="x0">第一点横坐标。</param>
        /// <param name="y0">第一点纵坐标。</param>
        /// <param name="x1">第二点横坐标。</param>
        /// <param name="y1">第二点纵坐标。</param>
        /// <param name="radius">半径。</param>
        /// <returns>不超过返回 true。</returns>
        [[nodiscard]] static bool Within(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Int32 radius) noexcept
        {
            return Compute(x0, y0, x1, y1) <= radius;
        }
        /// <summary>三角形两边距离之和（端点 0 到 1 加 1 到 2）。</summary>
        /// <param name="x0">起点横坐标。</param>
        /// <param name="y0">起点纵坐标。</param>
        /// <param name="x1">中点横坐标。</param>
        /// <param name="y1">中点纵坐标。</param>
        /// <param name="x2">终点横坐标。</param>
        /// <param name="y2">终点纵坐标。</param>
        /// <returns>距离之和。</returns>
        [[nodiscard]] static Int32 SumThree(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Int32 x2, Int32 y2) noexcept
        {
            return Compute(x0, y0, x1, y1) + Compute(x1, y1, x2, y2);
        }
    };
}
#endif  // ASL_GEOMETRY_CHEBYSHEVDIST_H
