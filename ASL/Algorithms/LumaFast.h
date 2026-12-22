// ASL/Algorithms/LumaFast.h
// 亮度计算（BT.601 / BT.709 / 等权平均）
#ifndef ASL_ALGORITHMS_LUMAFAST_H
#define ASL_ALGORITHMS_LUMAFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>由红绿蓝三分量求亮度。</summary>
    /// <remarks>
    /// 系数保证三通道取同一值时输出不变，因此灰度图（含 0.5 的中性灰）
    /// 经过本类不会发生偏色；批量版本按调用方缓冲逐元素写出，不做分配。
    /// </remarks>
    class LumaFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LumaFast() = delete;
        /// <summary>BT.601 亮度。</summary>
        /// <param name="red">红色分量。</param>
        /// <param name="green">绿色分量。</param>
        /// <param name="blue">蓝色分量。</param>
        /// <returns>亮度值。</returns>
        [[nodiscard]] static Float32 Luma601(Float32 red, Float32 green, Float32 blue) noexcept
        {
            return static_cast<Float32>(0.299 * red + 0.587 * green + 0.114 * blue);
        }
        /// <summary>BT.709 亮度。</summary>
        /// <param name="red">红色分量。</param>
        /// <param name="green">绿色分量。</param>
        /// <param name="blue">蓝色分量。</param>
        /// <returns>亮度值。</returns>
        [[nodiscard]] static Float32 Luma709(Float32 red, Float32 green, Float32 blue) noexcept
        {
            return static_cast<Float32>(0.2126 * red + 0.7152 * green + 0.0722 * blue);
        }
        /// <summary>等权平均（不做感知加权）。</summary>
        /// <param name="red">红色分量。</param>
        /// <param name="green">绿色分量。</param>
        /// <param name="blue">蓝色分量。</param>
        /// <returns>三通道算术平均。</returns>
        [[nodiscard]] static Float32 Average(Float32 red, Float32 green, Float32 blue) noexcept
        {
            return static_cast<Float32>((static_cast<Float64>(red) + green + blue) / 3.0);
        }
        /// <summary>批量 BT.601 亮度。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="red">红色平面。</param>
        /// <param name="green">绿色平面。</param>
        /// <param name="blue">蓝色平面。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Luma601Array(Float32* destination, const Float32* red,
                                     const Float32* green, const Float32* blue,
                                     SizeType count) noexcept
        {
            if (destination == nullptr || red == nullptr || green == nullptr || blue == nullptr)
            {
                return 0;
            }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Luma601(red[index], green[index], blue[index]);
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_LUMAFAST_H
