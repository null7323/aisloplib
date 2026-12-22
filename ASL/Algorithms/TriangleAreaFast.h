// ASL/Algorithms/TriangleAreaFast.h
// 三角形面积
#ifndef ASL_ALGORITHMS_TRIANGLEAREAFAST_H
#define ASL_ALGORITHMS_TRIANGLEAREAFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>二维与三维三角形面积计算。</summary>
    /// <remarks>
    /// 二维用叉积的绝对值的一半，三维用两条边向量叉积的模长的一半；
    /// 二者都不需要先求边长，少一次开方，退化三角形自然得到 0 面积。
    /// </remarks>
    class TriangleAreaFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TriangleAreaFast() = delete;
        /// <summary>求二维三角形面积。</summary>
        /// <param name="ax">顶点 A 的 x 坐标。</param>
        /// <param name="ay">顶点 A 的 y 坐标。</param>
        /// <param name="bx">顶点 B 的 x 坐标。</param>
        /// <param name="by">顶点 B 的 y 坐标。</param>
        /// <param name="cx">顶点 C 的 x 坐标。</param>
        /// <param name="cy">顶点 C 的 y 坐标。</param>
        /// <returns>面积（非负）。</returns>
        [[nodiscard]] static Float32 Area(Float32 ax, Float32 ay, Float32 bx, Float32 by,
                                          Float32 cx, Float32 cy) noexcept
        {
            const Float32 cross = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
            const Float32 magnitude = cross < 0.0f ? -cross : cross;
            return magnitude * 0.5f;
        }
        /// <summary>求三维三角形面积。</summary>
        /// <param name="a">顶点 A 的三维坐标。</param>
        /// <param name="b">顶点 B 的三维坐标。</param>
        /// <param name="c">顶点 C 的三维坐标。</param>
        /// <returns>面积（非负）；任一指针为空返回 0。</returns>
        [[nodiscard]] static Float32 Area3D(const Float32* a, const Float32* b,
                                            const Float32* c) noexcept
        {
            if (a == nullptr || b == nullptr || c == nullptr) { return 0.0f; }
            const Float64 abX = static_cast<Float64>(b[0]) - a[0];
            const Float64 abY = static_cast<Float64>(b[1]) - a[1];
            const Float64 abZ = static_cast<Float64>(b[2]) - a[2];
            const Float64 acX = static_cast<Float64>(c[0]) - a[0];
            const Float64 acY = static_cast<Float64>(c[1]) - a[1];
            const Float64 acZ = static_cast<Float64>(c[2]) - a[2];
            const Float64 crossX = abY * acZ - abZ * acY;
            const Float64 crossY = abZ * acX - abX * acZ;
            const Float64 crossZ = abX * acY - abY * acX;
            const Float64 squared = crossX * crossX + crossY * crossY + crossZ * crossZ;
            return static_cast<Float32>(std::sqrt(squared) * 0.5);
        }
        /// <summary>判断三角形是否退化。</summary>
        /// <param name="ax">顶点 A 的 x 坐标。</param>
        /// <param name="ay">顶点 A 的 y 坐标。</param>
        /// <param name="bx">顶点 B 的 x 坐标。</param>
        /// <param name="by">顶点 B 的 y 坐标。</param>
        /// <param name="cx">顶点 C 的 x 坐标。</param>
        /// <param name="cy">顶点 C 的 y 坐标。</param>
        /// <param name="epsilon">面积阈值。</param>
        /// <returns>面积不大于 epsilon 时返回 true。</returns>
        [[nodiscard]] static bool IsDegenerate(Float32 ax, Float32 ay, Float32 bx, Float32 by,
                                               Float32 cx, Float32 cy,
                                               Float32 epsilon) noexcept
        {
            return Area(ax, ay, bx, by, cx, cy) <= epsilon;
        }
    };
}
#endif  // ASL_ALGORITHMS_TRIANGLEAREAFAST_H
