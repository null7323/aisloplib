// ASL/Algorithms/PerpendicularDistance.h
// 点到直线与平面距离
#ifndef ASL_ALGORITHMS_PERPENDICULARDISTANCE_H
#define ASL_ALGORITHMS_PERPENDICULARDISTANCE_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>点到直线、线段与平面的距离。</summary>
    /// <remarks>
    /// 直线距离用叉积除以底边长；线段距离把投影参数夹到 [0, 1]，端点外区域
    /// 退化为到最近端点的距离；平面用点法式 |n · p + d| / |n|，法向量无需归一化。
    /// </remarks>
    class PerpendicularDistance final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PerpendicularDistance() = delete;
        /// <summary>点到无限长直线的距离。</summary>
        /// <param name="px">点 P 的 x 坐标。</param>
        /// <param name="py">点 P 的 y 坐标。</param>
        /// <param name="ax">直线经过点 A 的 x 坐标。</param>
        /// <param name="ay">直线经过点 A 的 y 坐标。</param>
        /// <param name="bx">直线经过点 B 的 x 坐标。</param>
        /// <param name="by">直线经过点 B 的 y 坐标。</param>
        /// <returns>垂距；A 与 B 重合时返回到 A 的距离。</returns>
        [[nodiscard]] static Float32 ToLine(Float32 px, Float32 py, Float32 ax, Float32 ay,
                                            Float32 bx, Float32 by) noexcept
        {
            const Float64 dx = static_cast<Float64>(bx) - ax;
            const Float64 dy = static_cast<Float64>(by) - ay;
            const Float64 lengthSquared = dx * dx + dy * dy;
            if (!(lengthSquared > 0.0)) { return ToSegment(px, py, ax, ay, bx, by); }
            const Float64 cross = dx * (static_cast<Float64>(py) - ay) -
                                  dy * (static_cast<Float64>(px) - ax);
            const Float64 magnitude = cross < 0.0 ? -cross : cross;
            return static_cast<Float32>(magnitude / std::sqrt(lengthSquared));
        }
        /// <summary>点到线段的距离。</summary>
        /// <param name="px">点 P 的 x 坐标。</param>
        /// <param name="py">点 P 的 y 坐标。</param>
        /// <param name="ax">线段端点 A 的 x 坐标。</param>
        /// <param name="ay">线段端点 A 的 y 坐标。</param>
        /// <param name="bx">线段端点 B 的 x 坐标。</param>
        /// <param name="by">线段端点 B 的 y 坐标。</param>
        /// <returns>最短距离；线段退化为点时返回到该点的距离。</returns>
        [[nodiscard]] static Float32 ToSegment(Float32 px, Float32 py, Float32 ax, Float32 ay,
                                               Float32 bx, Float32 by) noexcept
        {
            const Float64 dx = static_cast<Float64>(bx) - ax;
            const Float64 dy = static_cast<Float64>(by) - ay;
            const Float64 offsetX = static_cast<Float64>(px) - ax;
            const Float64 offsetY = static_cast<Float64>(py) - ay;
            const Float64 lengthSquared = dx * dx + dy * dy;
            Float64 t = 0.0;
            if (lengthSquared > 0.0)
            {
                t = (offsetX * dx + offsetY * dy) / lengthSquared;
                if (t < 0.0) { t = 0.0; }
                if (t > 1.0) { t = 1.0; }
            }
            const Float64 nearestX = t * dx - offsetX;
            const Float64 nearestY = t * dy - offsetY;
            return static_cast<Float32>(std::sqrt(nearestX * nearestX + nearestY * nearestY));
        }
        /// <summary>点到平面的距离。</summary>
        /// <param name="px">点 P 的 x 坐标。</param>
        /// <param name="py">点 P 的 y 坐标。</param>
        /// <param name="pz">点 P 的 z 坐标。</param>
        /// <param name="nx">平面法向量的 x 分量。</param>
        /// <param name="ny">平面法向量的 y 分量。</param>
        /// <param name="nz">平面法向量的 z 分量。</param>
        /// <param name="offset">平面方程 n · p + offset = 0 中的常数项。</param>
        /// <returns>距离（非负）；法向量为零返回 0。</returns>
        [[nodiscard]] static Float32 PointToPlane(Float32 px, Float32 py, Float32 pz, Float32 nx,
                                                  Float32 ny, Float32 nz,
                                                  Float32 offset) noexcept
        {
            const Float64 normalLength = std::sqrt(static_cast<Float64>(nx) * nx +
                                                   static_cast<Float64>(ny) * ny +
                                                   static_cast<Float64>(nz) * nz);
            if (!(normalLength > 0.0)) { return 0.0f; }
            const Float64 signedValue = static_cast<Float64>(nx) * px + static_cast<Float64>(ny) * py +
                                        static_cast<Float64>(nz) * pz + offset;
            const Float64 magnitude = signedValue < 0.0 ? -signedValue : signedValue;
            return static_cast<Float32>(magnitude / normalLength);
        }
    };
}
#endif  // ASL_ALGORITHMS_PERPENDICULARDISTANCE_H
