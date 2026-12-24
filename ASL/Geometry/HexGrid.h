#pragma once

// ============================================================================
//  ASL/Geometry/HexGrid.h
//  六边形网格数学：轴向/立方坐标、距离、像素互转、环/螺旋/范围/连线
//
//  坐标约定
//  --------------------------------------------------------------------------
//  轴向坐标 (Q, R) 与立方坐标 (X, Y, Z) 满足 X = Q、Z = R、Y = -X-Z，
//  因此 X+Y+Z = 0。六个邻居方向按顺序为：
//      E(+1, 0)、NE(+1, -1)、NW(0, -1)、W(-1, 0)、SW(-1, +1)、SE(0, +1)。
//  像素布局为 pointy-top（尖顶朝上）：列间距 sqrt(3)*size，行间距 1.5*size。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 距离在立方坐标下为 (|dx| + |dy| + |dz|) / 2；
//  * 像素取整先对立方坐标逐轴四舍五入，再修正偏差最大的轴使其和为 0；
//  * Ring/Spiral/Range 的 radius 为负时返回空表；radius 为 0 时只含中心；
//  * FromPixel 的 size <= 0 返回 {0,0}；Area/Perimeter 对 size <= 0 返回 0；
//  * Line 由立方坐标线性插值 + 微小扰动后取整，端点精确且相邻步长恒为 1。
//
//  复杂度
//  --------------------------------------------------------------------------
//  Ring O(radius)、Spiral/Range O(radius²)、Line O(距离)；除返回的 vector
//  外不分配临时容器。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ASL::Geometry
{
    /// <summary>轴向坐标（Q 指向东，R 指向东南）。</summary>
    struct HexCoord final
    {
        /// <summary>字段 <c>Q</c>：保存所属类型的状态。</summary>
        Int32 Q = 0;
        /// <summary>字段 <c>R</c>：保存所属类型的状态。</summary>
        Int32 R = 0;

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const HexCoord& other) const noexcept
        {
            return Q == other.Q && R == other.R;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const HexCoord& other) const noexcept
        {
            return !(*this == other);
        }
    };

    /// <summary>立方坐标（X+Y+Z 必须为 0）。</summary>
    struct HexCube final
    {
        /// <summary>字段 <c>X</c>：保存所属类型的状态。</summary>
        Int32 X = 0;
        /// <summary>字段 <c>Y</c>：保存所属类型的状态。</summary>
        Int32 Y = 0;
        /// <summary>字段 <c>Z</c>：保存所属类型的状态。</summary>
        Int32 Z = 0;
    };

    /// <summary>六边形网格工具集。</summary>
    class HexGrid final
    {
    public:
        /// <summary>邻居方向数。</summary>
        static constexpr SizeType DirectionCount = 6;

        /// <summary>构造 <c>HexGrid</c>：按参数初始化实例。</summary>
        HexGrid() = delete;

        /// <summary>轴向坐标转立方坐标。</summary>
        [[nodiscard]] static HexCube ToCube(HexCoord coordinate) noexcept
        {
            return HexCube{coordinate.Q, -coordinate.Q - coordinate.R,
                           coordinate.R};
        }

        /// <summary>立方坐标转轴向坐标（不校验 X+Y+Z）。</summary>
        [[nodiscard]] static HexCoord FromCube(HexCube cube) noexcept
        {
            return HexCoord{cube.X, cube.Z};
        }

        /// <summary>立方坐标是否满足 X+Y+Z == 0。</summary>
        [[nodiscard]] static bool IsValid(HexCube cube) noexcept
        {
            return cube.X + cube.Y + cube.Z == 0;
        }

        /// <summary>两格之间的六边形距离（步数）。</summary>
        [[nodiscard]] static Int32 Distance(HexCoord left, HexCoord right) noexcept
        {
            const HexCube a = ToCube(left);
            const HexCube b = ToCube(right);
            return (Abs(a.X - b.X) + Abs(a.Y - b.Y) + Abs(a.Z - b.Z)) / 2;
        }

        /// <summary>按方向索引取邻居；索引按 6 取模。</summary>
        [[nodiscard]] static HexCoord Neighbor(HexCoord origin,
                                               SizeType direction) noexcept
        {
            const HexCoord step = Direction(direction % DirectionCount);
            return HexCoord{origin.Q + step.Q, origin.R + step.R};
        }

        /// <summary>按方向索引取单位步长；索引按 6 取模。</summary>
        [[nodiscard]] static HexCoord Direction(SizeType index) noexcept
        {
            static constexpr Int32 kQ[DirectionCount] = {1, 1, 0, -1, -1, 0};
            static constexpr Int32 kR[DirectionCount] = {0, -1, -1, 0, 1, 1};
            const SizeType slot = index % DirectionCount;
            return HexCoord{kQ[slot], kR[slot]};
        }

        /// <summary>坐标加法。</summary>
        [[nodiscard]] static HexCoord Add(HexCoord left, HexCoord right) noexcept
        {
            return HexCoord{left.Q + right.Q, left.R + right.R};
        }

        /// <summary>坐标缩放。</summary>
        [[nodiscard]] static HexCoord Scale(HexCoord coordinate,
                                            Int32 factor) noexcept
        {
            return HexCoord{coordinate.Q * factor, coordinate.R * factor};
        }

        /// <summary>把连续轴向坐标取整到最近的格。</summary>
        [[nodiscard]] static HexCoord Round(Float64 q, Float64 r) noexcept
        {
            const HexCube cube = RoundCube(q, -q - r, r);
            return HexCoord{cube.X, cube.Z};
        }

        /// <summary>把连续立方坐标取整到最近的合法格。</summary>
        [[nodiscard]] static HexCube RoundCube(Float64 x, Float64 y,
                                               Float64 z) noexcept
        {
            Int32 rx = static_cast<Int32>(std::round(x));
            Int32 ry = static_cast<Int32>(std::round(y));
            Int32 rz = static_cast<Int32>(std::round(z));
            const Float64 dx = std::fabs(static_cast<Float64>(rx) - x);
            const Float64 dy = std::fabs(static_cast<Float64>(ry) - y);
            const Float64 dz = std::fabs(static_cast<Float64>(rz) - z);
            if (dx > dy && dx > dz)
            {
                rx = -ry - rz;
            }
            else if (dy > dz)
            {
                ry = -rx - rz;
            }
            else
            {
                rz = -rx - ry;
            }
            return HexCube{rx, ry, rz};
        }

        /// <summary>格子中心 → 像素（pointy-top）。</summary>
        static void ToPixel(HexCoord coordinate, Float64 size,
                            Float64& x, Float64& y) noexcept
        {
            x = size * std::sqrt(3.0)
                * (static_cast<Float64>(coordinate.Q)
                   + static_cast<Float64>(coordinate.R) * 0.5);
            y = size * 1.5 * static_cast<Float64>(coordinate.R);
        }

        /// <summary>像素 → 最近的格子。size &lt;= 0 返回 {0,0}。</summary>
        [[nodiscard]] static HexCoord FromPixel(Float64 x, Float64 y,
                                                Float64 size) noexcept
        {
            if (!(size > 0.0))
            {
                return HexCoord{};
            }
            const Float64 q = (std::sqrt(3.0) / 3.0 * x - y / 3.0) / size;
            const Float64 r = (2.0 / 3.0 * y) / size;
            return Round(q, r);
        }

        /// <summary>以 center 为圆心、radius 为半径的一圈格子（按方向顺序返回）。</summary>
        [[nodiscard]] static std::vector<HexCoord> Ring(HexCoord center,
                                                        Int32 radius)
        {
            std::vector<HexCoord> result;
            if (radius < 0)
            {
                return result;
            }
            if (radius == 0)
            {
                result.push_back(center);
                return result;
            }
            result.reserve(static_cast<SizeType>(radius) * 6);
            // 从 center 向方向 4 走 radius 步作为起点，然后沿六个方向各走
            // radius 步；这是 redblobgames 的经典环遍历顺序。
            HexCube current = ToCube(Add(center,
                                         Scale(Direction(4), radius)));
            for (SizeType side = 0; side < DirectionCount; ++side)
            {
                const HexCoord step = Direction(side);
                for (Int32 count = 0; count < radius; ++count)
                {
                    result.push_back(FromCube(current));
                    current.X += step.Q;
                    current.Y -= step.Q + step.R;
                    current.Z += step.R;
                }
            }
            return result;
        }

        /// <summary>从中心向外到 radius 的螺旋（按环、环内方向顺序）。</summary>
        [[nodiscard]] static std::vector<HexCoord> Spiral(HexCoord center,
                                                          Int32 radius)
        {
            std::vector<HexCoord> result;
            if (radius < 0)
            {
                return result;
            }
            // 总数 1 + 3r(r+1)。
            result.reserve(static_cast<SizeType>(1 + 3 * radius * (radius + 1)));
            std::vector<HexCoord> layer;
            for (Int32 ring = 0; ring <= radius; ++ring)
            {
                layer = Ring(center, ring);
                result.insert(result.end(), layer.begin(), layer.end());
            }
            return result;
        }

        /// <summary>半径 radius 内的全部格子（实心六边形）。</summary>
        [[nodiscard]] static std::vector<HexCoord> Range(HexCoord center,
                                                         Int32 radius)
        {
            std::vector<HexCoord> result;
            if (radius < 0)
            {
                return result;
            }
            result.reserve(static_cast<SizeType>(1 + 3 * radius * (radius + 1)));
            const HexCube origin = ToCube(center);
            for (Int32 x = -radius; x <= radius; ++x)
            {
                const Int32 yLow = std::max(-radius, -x - radius);
                const Int32 yHigh = std::min(radius, -x + radius);
                for (Int32 y = yLow; y <= yHigh; ++y)
                {
                    const Int32 z = -x - y;
                    result.push_back(HexCoord{origin.X + x, origin.Z + z});
                }
            }
            return result;
        }

        /// <summary>两格之间的直线（包含端点，长度 = 距离 + 1）。</summary>
        [[nodiscard]] static std::vector<HexCoord> Line(HexCoord from,
                                                        HexCoord to)
        {
            const Int32 steps = Distance(from, to);
            std::vector<HexCoord> result;
            result.reserve(static_cast<SizeType>(steps) + 1);
            if (steps == 0)
            {
                result.push_back(from);
                return result;
            }
            const HexCube a = ToCube(from);
            const HexCube b = ToCube(to);
            for (Int32 index = 0; index <= steps; ++index)
            {
                const Float64 t = static_cast<Float64>(index)
                                  / static_cast<Float64>(steps);
                // 三轴扰动量之和为 0，避免插值恰好落在两个格子的边界上。
                const Float64 x = a.X + (b.X - a.X) * t + 1e-6;
                const Float64 y = a.Y + (b.Y - a.Y) * t + 2e-6;
                const Float64 z = a.Z + (b.Z - a.Z) * t - 3e-6;
                result.push_back(FromCube(RoundCube(x, y, z)));
            }
            return result;
        }

        /// <summary>外接圆半径为 size 的正六边形面积：3√3/2 · size²。</summary>
        [[nodiscard]] static Float64 Area(Float64 size) noexcept
        {
            if (!(size > 0.0))
            {
                return 0.0;
            }
            return 1.5 * std::sqrt(3.0) * size * size;
        }

        /// <summary>外接圆半径为 size 的正六边形周长：6 · size。</summary>
        [[nodiscard]] static Float64 Perimeter(Float64 size) noexcept
        {
            return (size > 0.0) ? 6.0 * size : 0.0;
        }

    private:
        /// <summary>整数绝对值（避免 &lt;cstdlib&gt; 的 abs 重载歧义）。</summary>
        [[nodiscard]] static Int32 Abs(Int32 value) noexcept
        {
            return (value < 0) ? -value : value;
        }
    };
}  // namespace ASL::Geometry
