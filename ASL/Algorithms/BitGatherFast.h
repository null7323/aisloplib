// ASL/Algorithms/BitGatherFast.h
// 位收集，按掩码压缩比特
#ifndef ASL_ALGORITHMS_BITGATHERFAST_H
#define ASL_ALGORITHMS_BITGATHERFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把掩码选中的比特压缩到低位（对应 PEXT 语义）。</summary>
    /// <remarks>
    /// 与 BitSpreadFast 互逆：先用掩码摊开再收集会还原出原始低位序列；
    /// 结果保证紧凑对齐在最低位，高位一律为 0。
    /// </remarks>
    class BitGatherFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitGatherFast() = delete;
        /// <summary>按掩码收集 32 位值的比特。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="mask">选择掩码。</param>
        /// <returns>压缩到低位的 32 位结果。</returns>
        [[nodiscard]] static UInt32 Gather32(UInt32 value, UInt32 mask) noexcept
        {
            return static_cast<UInt32>(Gather(static_cast<UInt64>(value),
                                              static_cast<UInt64>(mask)));
        }
        /// <summary>按掩码收集 64 位值的比特。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="mask">选择掩码。</param>
        /// <returns>压缩到低位的 64 位结果。</returns>
        [[nodiscard]] static UInt64 Gather64(UInt64 value, UInt64 mask) noexcept
        {
            return Gather(value, mask);
        }
        /// <summary>取出任意位置的一段连续比特。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="offset">起始位下标，0 表示最低位。</param>
        /// <param name="count">比特个数。</param>
        /// <returns>取出的比特段，右对齐；参数越界时返回 0。</returns>
        [[nodiscard]] static UInt64 ExtractBits(UInt64 value, int offset, int count) noexcept
        {
            if (offset < 0 || offset >= 64 || count <= 0) { return 0; }
            const int available = 64 - offset;
            const int width = count < available ? count : available;
            const UInt64 mask = width >= 64
                                    ? ~static_cast<UInt64>(0)
                                    : ((static_cast<UInt64>(1) << width) - 1);
            return (value >> offset) & mask;
        }
    private:
        static UInt64 Gather(UInt64 value, UInt64 mask) noexcept
        {
            UInt64 result = 0;
            UInt64 destination = 1;
            while (mask != 0)
            {
                const UInt64 lowest = mask & (0 - mask);
                if ((value & lowest) != 0) { result |= destination; }
                mask ^= lowest;
                destination <<= 1;
            }
            return result;
        }
    };
}
#endif  // ASL_ALGORITHMS_BITGATHERFAST_H
