// ============================================================================
//  ASL/Algorithms/ConvexHullFast.h
//  二维凸包快速路径：Andrew 单调链 + 叉积包含判定与鞋带面积
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  几何裁剪、碰撞包围与点集分析常需先求凸包。暴力两两连线判定为 O(n³)；
//  本文件先按坐标排序，再用单调链上下两部分线性构造凸包，总 O(n log n)，
//  叉积统一使用 64 位整数避免坐标乘法溢出，并附带面积与点在包内判定。
// ============================================================================
#ifndef ASL_ALGORITHMS_CONVEXHULLFAST_H
#define ASL_ALGORITHMS_CONVEXHULLFAST_H

#include "../Core/Types.h"

#include <algorithm>

namespace ASL::Algorithms
{
    /// <summary>二维整数点。</summary>
    struct HullPoint
    {
        /// <summary>X 坐标。</summary>
        Int32 X = 0;
        /// <summary>Y 坐标。</summary>
        Int32 Y = 0;
    };

    /// <summary>Andrew 单调链凸包与几何查询工具。</summary>
    class ConvexHullFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ConvexHullFast() = delete;

        /// <summary>计算三点叉积 (b-a)×(c-a)。</summary>
        /// <param name="a">基点。</param>
        /// <param name="b">第二点。</param>
        /// <param name="c">第三点。</param>
        /// <returns>64 位有符号叉积；正数表示左转。</returns>
        [[nodiscard]] static Int64 Cross(const HullPoint& a,
                                           const HullPoint& b,
                                           const HullPoint& c) noexcept
        {
            const Int64 abx = static_cast<Int64>(b.X) - a.X;
            const Int64 aby = static_cast<Int64>(b.Y) - a.Y;
            const Int64 acx = static_cast<Int64>(c.X) - a.X;
            const Int64 acy = static_cast<Int64>(c.Y) - a.Y;
            return abx * acy - aby * acx;
        }

        /// <summary>构造逆时针凸包顶点（不含重复的首点）。</summary>
        /// <param name="points">输入点数组。</param>
        /// <param name="count">输入点数。</param>
        /// <param name="scratch">长度至少 count 的排序工作区。</param>
        /// <param name="output">输出凸包数组，容量至少 count。</param>
        /// <returns>凸包顶点数；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType Build(const HullPoint* points,
                                              SizeType count,
                                              HullPoint* scratch,
                                              HullPoint* output)
        {
            if (count == 0) { return 0; }
            if (points == nullptr || scratch == nullptr || output == nullptr)
            {
                return 0;
            }
            for (SizeType i = 0; i < count; ++i) { scratch[i] = points[i]; }
            std::sort(scratch, scratch + count,
                      [](const HullPoint& a, const HullPoint& b)
                      {
                          return a.X < b.X || (a.X == b.X && a.Y < b.Y);
                      });
            if (count <= 2)
            {
                for (SizeType i = 0; i < count; ++i) { output[i] = scratch[i]; }
                return count;
            }
            SizeType k = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                while (k >= 2 && Cross(output[k - 2], output[k - 1],
                                       scratch[i]) <= 0)
                {
                    --k;
                }
                output[k++] = scratch[i];
            }
            const SizeType lowerSize = k + 1;
            for (SizeType i = count - 1; i > 0; --i)
            {
                while (k >= lowerSize && Cross(output[k - 2], output[k - 1],
                                               scratch[i - 1]) <= 0)
                {
                    --k;
                }
                output[k++] = scratch[i - 1];
            }
            return k - 1;
        }

        /// <summary>用鞋带公式计算凸包面积的两倍。</summary>
        /// <param name="hull">逆时针凸包顶点。</param>
        /// <param name="count">顶点数。</param>
        /// <returns>面积绝对值 × 2；顶点不足 3 返回 0。</returns>
        [[nodiscard]] static UInt64 DoubleArea(const HullPoint* hull,
                                                 SizeType count) noexcept
        {
            if (hull == nullptr || count < 3) { return 0; }
            Int64 sum = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const HullPoint& a = hull[i];
                const HullPoint& b = hull[(i + 1) % count];
                sum += static_cast<Int64>(a.X) * b.Y -
                       static_cast<Int64>(a.Y) * b.X;
            }
            return sum < 0 ? static_cast<UInt64>(-sum) : static_cast<UInt64>(sum);
        }

        /// <summary>判断点是否位于逆时针凸包内或边上。</summary>
        /// <param name="hull">逆时针凸包顶点。</param>
        /// <param name="count">顶点数。</param>
        /// <param name="point">待检查点。</param>
        /// <returns>在包内或边上返回 true；参数非法返回 false。</returns>
        [[nodiscard]] static bool Contains(const HullPoint* hull,
                                             SizeType count,
                                             const HullPoint& point) noexcept
        {
            if (hull == nullptr || count < 3) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (Cross(hull[i], hull[(i + 1) % count], point) < 0)
                {
                    return false;
                }
            }
            return true;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_CONVEXHULLFAST_H
