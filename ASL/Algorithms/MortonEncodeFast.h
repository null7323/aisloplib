// ASL/Algorithms/MortonEncodeFast.h
// Morton 编码
#ifndef ASL_ALGORITHMS_MORTONENCODEFAST_H
#define ASL_ALGORITHMS_MORTONENCODEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>二维 / 三维坐标的 Morton（Z 序）编码。</summary>
    /// <remarks>
    /// 每一维的低位逐级展开到目标的偶数位位置，再按维序左移后合并；
    /// 二维支持 16 位坐标（结果 32 位），三维支持 21 位坐标（结果 64 位），
    /// 超出位宽的输入会被掩码截断而不是产生未定义行为。
    /// </remarks>
    class MortonEncodeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MortonEncodeFast() = delete;
        /// <summary>把二维坐标编码成 Morton 码。</summary>
        /// <param name="x">横坐标，只使用低 16 位。</param>
        /// <param name="y">纵坐标，只使用低 16 位。</param>
        /// <returns>32 位 Morton 码。</returns>
        [[nodiscard]] static UInt32 Encode(UInt32 x, UInt32 y) noexcept
        {
            return Spread16(x) | (Spread16(y) << 1);
        }
        /// <summary>把三维坐标编码成 Morton 码。</summary>
        /// <param name="x">第一维坐标，只使用低 21 位。</param>
        /// <param name="y">第二维坐标，只使用低 21 位。</param>
        /// <param name="z">第三维坐标，只使用低 21 位。</param>
        /// <returns>64 位 Morton 码。</returns>
        [[nodiscard]] static UInt64 Encode3D(UInt32 x, UInt32 y, UInt32 z) noexcept
        {
            return Spread21(x) | (Spread21(y) << 1) | (Spread21(z) << 2);
        }
    private:
        static UInt32 Spread16(UInt32 value) noexcept
        {
            UInt32 spread = value & 0xFFFFu;
            spread = (spread | (spread << 8)) & 0x00FF00FFu;
            spread = (spread | (spread << 4)) & 0x0F0F0F0Fu;
            spread = (spread | (spread << 2)) & 0x33333333u;
            return (spread | (spread << 1)) & 0x55555555u;
        }
        static UInt64 Spread21(UInt32 value) noexcept
        {
            UInt64 spread = value & 0x1FFFFFu;
            spread = (spread | (spread << 32)) & 0x1F00000000FFFFull;
            spread = (spread | (spread << 16)) & 0x1F0000FF0000FFull;
            spread = (spread | (spread << 8)) & 0x100F00F00F00F00Full;
            spread = (spread | (spread << 4)) & 0x10C30C30C30C30C3ull;
            return (spread | (spread << 2)) & 0x1249249249249249ull;
        }
    };
}
#endif  // ASL_ALGORITHMS_MORTONENCODEFAST_H
