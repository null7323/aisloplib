// ASL/Algorithms/ReverseBitsFast.h
// 位反转，按字节查表
#ifndef ASL_ALGORITHMS_REVERSEBITSFAST_H
#define ASL_ALGORITHMS_REVERSEBITSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把整数的最高位与最低位对调（位反转）。</summary>
    /// <remarks>
    /// 256 项字节反转表在编译期就填好，运行时只剩查表与拼接；
    /// 反转两次必然还原，这条性质可以直接用来校验表本身是否正确。
    /// </remarks>
    class ReverseBitsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReverseBitsFast() = delete;
        /// <summary>反转 32 位整数的位序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位序颠倒后的值。</returns>
        [[nodiscard]] static UInt32 U32(UInt32 value) noexcept
        {
            const ReverseTable& table = GetTable();
            const UInt32 reversed =
                (static_cast<UInt32>(table.entries[value & 0xFFu]) << 24) |
                (static_cast<UInt32>(table.entries[(value >> 8) & 0xFFu]) << 16) |
                (static_cast<UInt32>(table.entries[(value >> 16) & 0xFFu]) << 8) |
                static_cast<UInt32>(table.entries[(value >> 24) & 0xFFu]);
            return reversed;
        }
        /// <summary>反转 64 位整数的位序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位序颠倒后的值。</returns>
        [[nodiscard]] static UInt64 U64(UInt64 value) noexcept
        {
            const UInt64 high = static_cast<UInt64>(U32(static_cast<UInt32>(value)));
            const UInt64 low = static_cast<UInt64>(U32(static_cast<UInt32>(value >> 32)));
            return (high << 32) | low;
        }
        /// <summary>反转字节数组中每个字节的位序。</summary>
        /// <param name="destination">目标数组，可与源相同。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">字节数。</param>
        /// <returns>写入的字节数；指针为空时返回 0。</returns>
        static SizeType Bytes(Byte* destination, const Byte* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            const ReverseTable& table = GetTable();
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = table.entries[source[index]];
            }
            return count;
        }
    private:
        struct ReverseTable
        {
            Byte entries[256];
            constexpr ReverseTable() noexcept : entries{}
            {
                for (int index = 0; index < 256; ++index)
                {
                    Byte reversed = 0;
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        if ((static_cast<Byte>(index) & (1u << bit)) != 0)
                        {
                            reversed = static_cast<Byte>(reversed | (1u << (7 - bit)));
                        }
                    }
                    entries[index] = reversed;
                }
            }
        };
        static const ReverseTable& GetTable() noexcept
        {
            static constexpr ReverseTable table{};
            return table;
        }
    };
}
#endif  // ASL_ALGORITHMS_REVERSEBITSFAST_H
