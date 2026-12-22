// ASL/Algorithms/BoundingBoxScan.h
// 二维点集包围盒
#ifndef ASL_ALGORITHMS_BOUNDINGBOXSCAN_H
#define ASL_ALGORITHMS_BOUNDINGBOXSCAN_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>扫描二维点集求轴对齐包围盒。</summary>
    /// <remarks>
    /// 横纵坐标分开存放在两个数组里，一次遍历同时推进四条边界；
    /// 空点集时包围盒保持调用前的内容，只返回 false 由调用方决定如何处理。
    /// </remarks>
    class BoundingBoxScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BoundingBoxScan() = delete;
        /// <summary>轴对齐包围盒。</summary>
        struct Box
        {
            /// <summary>最小 x 坐标。</summary>
            Float32 MinX = 0.0f;
            /// <summary>最小 y 坐标。</summary>
            Float32 MinY = 0.0f;
            /// <summary>最大 x 坐标。</summary>
            Float32 MaxX = 0.0f;
            /// <summary>最大 y 坐标。</summary>
            Float32 MaxY = 0.0f;
        };
        /// <summary>扫描点集填充包围盒。</summary>
        /// <param name="box">输出包围盒。</param>
        /// <param name="xs">x 坐标数组。</param>
        /// <param name="ys">y 坐标数组。</param>
        /// <param name="count">点数。</param>
        /// <returns>至少有一个点并成功填充时返回 true。</returns>
        static bool Scan(Box& box, const Float32* xs, const Float32* ys, SizeType count) noexcept
        {
            if (xs == nullptr || ys == nullptr || count == 0) { return false; }
            box.MinX = xs[0];
            box.MaxX = xs[0];
            box.MinY = ys[0];
            box.MaxY = ys[0];
            for (SizeType index = 1; index < count; ++index)
            {
                const Float32 x = xs[index];
                const Float32 y = ys[index];
                if (x < box.MinX) { box.MinX = x; }
                if (x > box.MaxX) { box.MaxX = x; }
                if (y < box.MinY) { box.MinY = y; }
                if (y > box.MaxY) { box.MaxY = y; }
            }
            return true;
        }
        /// <summary>求包围盒面积。</summary>
        /// <param name="box">包围盒。</param>
        /// <returns>宽乘高；边界反转时返回 0。</returns>
        [[nodiscard]] static Float32 Area(const Box& box) noexcept
        {
            if (box.MaxX < box.MinX || box.MaxY < box.MinY) { return 0.0f; }
            return (box.MaxX - box.MinX) * (box.MaxY - box.MinY);
        }
        /// <summary>求包围盒中心。</summary>
        /// <param name="box">包围盒。</param>
        /// <param name="centerX">输出中心的 x 坐标。</param>
        /// <param name="centerY">输出中心的 y 坐标。</param>
        static void Center(const Box& box, Float32& centerX, Float32& centerY) noexcept
        {
            centerX = (box.MinX + box.MaxX) * 0.5f;
            centerY = (box.MinY + box.MaxY) * 0.5f;
        }
    };
}
#endif  // ASL_ALGORITHMS_BOUNDINGBOXSCAN_H
