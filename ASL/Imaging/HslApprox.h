// ASL/Imaging/HslApprox.h
// 近似色相饱和度计算
#ifndef ASL_IMAGING_HSLAPPROX_H
#define ASL_IMAGING_HSLAPPROX_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Imaging
{
    /// <summary>近似色相饱和度计算。</summary>
    class HslApprox final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HslApprox() = delete;
        /// <summary>粗略色相角映射到 0 到 255（允许色相量化误差）。</summary>
        /// <param name="r">红通道。</param>
        /// <param name="g">绿通道。</param>
        /// <param name="b">蓝通道。</param>
        /// <returns>量化色相值。</returns>
        [[nodiscard]] static UInt8 HueApprox(UInt8 r, UInt8 g, UInt8 b) noexcept
        {
                const Int32 max = r > g ? (r > b ? r : b) : (g > b ? g : b);
                const Int32 min = r < g ? (r < b ? r : b) : (g < b ? g : b);
                const Int32 d = max - min;
                if (d == 0) { return 0; }
                Int32 hue = 0;
                if (max == r) { hue = ((g - b) * 60) / d; }
                else if (max == g) { hue = 120 + ((b - r) * 60) / d; }
                else { hue = 240 + ((r - g) * 60) / d; }
                if (hue < 0) { hue += 360; }
                return static_cast<UInt8>((hue * 255) / 360);
        }
        /// <summary>粗略饱和度（最大值与最小值之差）。</summary>
        /// <param name="r">红通道。</param>
        /// <param name="g">绿通道。</param>
        /// <param name="b">蓝通道。</param>
        /// <returns>0 到 255 的饱和度。</returns>
        [[nodiscard]] static UInt8 SaturationApprox(UInt8 r, UInt8 g, UInt8 b) noexcept
        {
                const UInt8 max = r > g ? (r > b ? r : b) : (g > b ? g : b);
                const UInt8 min = r < g ? (r < b ? r : b) : (g < b ? g : b);
                return static_cast<UInt8>(max - min);
        }
        /// <summary>近似明度（三通道最大值）。</summary>
        /// <param name="r">红通道。</param>
        /// <param name="g">绿通道。</param>
        /// <param name="b">蓝通道。</param>
        /// <returns>明度。</returns>
        [[nodiscard]] static UInt8 ValueApprox(UInt8 r, UInt8 g, UInt8 b) noexcept
        {
            return r > g ? (r > b ? r : b) : (g > b ? g : b);
        }
        /// <summary>判定三通道是否相等。</summary>
        /// <param name="r">红通道。</param>
        /// <param name="g">绿通道。</param>
        /// <param name="b">蓝通道。</param>
        /// <returns>灰度返回 true。</returns>
        [[nodiscard]] static bool IsGray(UInt8 r, UInt8 g, UInt8 b) noexcept
        {
            return r == g && g == b;
        }
    };
}
#endif  // ASL_IMAGING_HSLAPPROX_H
