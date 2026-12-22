// ASL/Algorithms/BitInterleaveFast.h
// 双路位交错
#ifndef ASL_ALGORITHMS_BITINTERLEAVEFAST_H
#define ASL_ALGORITHMS_BITINTERLEAVEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把两路整数的低位按位交错成一路。</summary>
    /// <remarks>
    /// 结果中偶数位来自第一路、奇数位来自第二路（位序都从 0 开始），
    /// 与 Morton 编码的位序一致；内部用逐级掩码展开，全程无分支。
    /// </remarks>
    class BitInterleaveFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitInterleaveFast() = delete;
        /// <summary>交错两路 16 位整数。</summary>
        /// <param name="even">偶数位的来源，只使用低 16 位。</param>
        /// <param name="odd">奇数位的来源，只使用低 16 位。</param>
        /// <returns>交错后的 32 位结果。</returns>
        [[nodiscard]] static UInt32 Interleave(UInt32 even, UInt32 odd) noexcept
        {
            return Spread16(even) | (Spread16(odd) << 1);
        }
        /// <summary>把交错结果拆回两路 16 位整数。</summary>
        /// <param name="value">交错后的 32 位结果。</param>
        /// <param name="even">输出偶数位组成的整数。</param>
        /// <param name="odd">输出奇数位组成的整数。</param>
        static void Deinterleave(UInt32 value, UInt32& even, UInt32& odd) noexcept
        {
            even = Compact16(value & 0x55555555u);
            odd = Compact16((value >> 1) & 0x55555555u);
        }
        /// <summary>交错两路 32 位整数得到 64 位结果。</summary>
        /// <param name="even">偶数位的来源。</param>
        /// <param name="odd">奇数位的来源。</param>
        /// <returns>交错后的 64 位结果。</returns>
        [[nodiscard]] static UInt64 Interleave64(UInt32 even, UInt32 odd) noexcept
        {
            return Spread32(even) | (Spread32(odd) << 1);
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
        static UInt32 Compact16(UInt32 value) noexcept
        {
            UInt32 packed = value & 0x55555555u;
            packed = (packed | (packed >> 1)) & 0x33333333u;
            packed = (packed | (packed >> 2)) & 0x0F0F0F0Fu;
            packed = (packed | (packed >> 4)) & 0x00FF00FFu;
            return (packed | (packed >> 8)) & 0x0000FFFFu;
        }
        static UInt64 Spread32(UInt32 value) noexcept
        {
            UInt64 spread = value;
            spread = (spread | (spread << 16)) & 0x0000FFFF0000FFFFull;
            spread = (spread | (spread << 8)) & 0x00FF00FF00FF00FFull;
            spread = (spread | (spread << 4)) & 0x0F0F0F0F0F0F0F0Full;
            spread = (spread | (spread << 2)) & 0x3333333333333333ull;
            return (spread | (spread << 1)) & 0x5555555555555555ull;
        }
    };
}
#endif  // ASL_ALGORITHMS_BITINTERLEAVEFAST_H
