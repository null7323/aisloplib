// ASL/Algorithms/MortonDecodeFast.h
// Morton 解码
#ifndef ASL_ALGORITHMS_MORTONDECODEFAST_H
#define ASL_ALGORITHMS_MORTONDECODEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把 Morton（Z 序）码拆回各维坐标。</summary>
    /// <remarks>
    /// 与 MortonEncodeFast 互为逆变换：先按维序掩出属于本维的位，
    /// 再用异或折叠把间隔的零位压掉，最后得到原始坐标。
    /// </remarks>
    class MortonDecodeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MortonDecodeFast() = delete;
        /// <summary>把二维 Morton 码解码成坐标。</summary>
        /// <param name="code">32 位 Morton 码。</param>
        /// <param name="x">输出横坐标。</param>
        /// <param name="y">输出纵坐标。</param>
        static void Decode(UInt32 code, UInt32& x, UInt32& y) noexcept
        {
            x = Compact16(code & 0x55555555u);
            y = Compact16((code >> 1) & 0x55555555u);
        }
        /// <summary>把三维 Morton 码解码成坐标。</summary>
        /// <param name="code">64 位 Morton 码。</param>
        /// <param name="x">输出第一维坐标。</param>
        /// <param name="y">输出第二维坐标。</param>
        /// <param name="z">输出第三维坐标。</param>
        static void Decode3D(UInt64 code, UInt32& x, UInt32& y, UInt32& z) noexcept
        {
            constexpr UInt64 mask = 0x1249249249249249ull;
            x = static_cast<UInt32>(Compact21(code & mask));
            y = static_cast<UInt32>(Compact21((code >> 1) & mask));
            z = static_cast<UInt32>(Compact21((code >> 2) & mask));
        }
    private:
        static UInt32 Compact16(UInt32 value) noexcept
        {
            UInt32 packed = value & 0x55555555u;
            packed = (packed | (packed >> 1)) & 0x33333333u;
            packed = (packed | (packed >> 2)) & 0x0F0F0F0Fu;
            packed = (packed | (packed >> 4)) & 0x00FF00FFu;
            return (packed | (packed >> 8)) & 0x0000FFFFu;
        }
        static UInt64 Compact21(UInt64 value) noexcept
        {
            UInt64 packed = value & 0x1249249249249249ull;
            packed = (packed | (packed >> 2)) & 0x10C30C30C30C30C3ull;
            packed = (packed | (packed >> 4)) & 0x100F00F00F00F00Full;
            packed = (packed | (packed >> 8)) & 0x1F0000FF0000FFull;
            packed = (packed | (packed >> 16)) & 0x1F00000000FFFFull;
            return (packed | (packed >> 32)) & 0x1FFFFFull;
        }
    };
}
#endif  // ASL_ALGORITHMS_MORTONDECODEFAST_H
