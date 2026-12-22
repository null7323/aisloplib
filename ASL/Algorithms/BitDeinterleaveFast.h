// ASL/Algorithms/BitDeinterleaveFast.h
// 交错位拆分
#ifndef ASL_ALGORITHMS_BITDEINTERLEAVEFAST_H
#define ASL_ALGORITHMS_BITDEINTERLEAVEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把一路交错位拆回两路 16 位整数。</summary>
    /// <remarks>
    /// 与 BitInterleaveFast 互为逆变换：偶数位聚成第一路、奇数位聚成第二路，
    /// 先按掩码保留目标位，再逐级用"或 + 移位"把空洞填平。
    /// </remarks>
    class BitDeinterleaveFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitDeinterleaveFast() = delete;
        /// <summary>取出偶数位组成的一路。</summary>
        /// <param name="value">交错后的 32 位数据。</param>
        /// <returns>低 16 位有效的偶数位数据。</returns>
        [[nodiscard]] static UInt32 ExtractEven(UInt32 value) noexcept
        {
            return Compact16(value & 0x55555555u);
        }
        /// <summary>取出奇数位组成的一路。</summary>
        /// <param name="value">交错后的 32 位数据。</param>
        /// <returns>低 16 位有效的奇数位数据。</returns>
        [[nodiscard]] static UInt32 ExtractOdd(UInt32 value) noexcept
        {
            return Compact16((value >> 1) & 0x55555555u);
        }
        /// <summary>把交错数据拆成两路。</summary>
        /// <param name="value">交错后的 32 位数据。</param>
        /// <param name="even">输出偶数位组成的一路。</param>
        /// <param name="odd">输出奇数位组成的一路。</param>
        static void Deinterleave(UInt32 value, UInt32& even, UInt32& odd) noexcept
        {
            even = ExtractEven(value);
            odd = ExtractOdd(value);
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
    };
}
#endif  // ASL_ALGORITHMS_BITDEINTERLEAVEFAST_H
