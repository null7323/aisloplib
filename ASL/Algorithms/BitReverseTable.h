// ASL/Algorithms/BitReverseTable.h
// 查表法位反转
#ifndef ASL_ALGORITHMS_BITREVERSETABLE_H
#define ASL_ALGORITHMS_BITREVERSETABLE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按字节查表的位反转。</summary>
    /// <remarks>
    /// 256 项表把 8 位反转摊到编译期常量里；32/64 位反转按字节重排，
    /// 比逐位移位少约 8 倍的循环开销，常用于 FFT 位序重排。
    /// </remarks>
    class BitReverseTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitReverseTable() = delete;
        /// <summary>反转单字节的 8 位。</summary>
        /// <param name="value">输入字节。</param>
        /// <returns>反转结果。</returns>
        [[nodiscard]] static Byte Reverse8(Byte value) noexcept
        {
            return Table()[value];
        }
        /// <summary>反转 16 位。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>反转结果。</returns>
        [[nodiscard]] static UInt16 Reverse16(UInt16 value) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(Reverse8(static_cast<Byte>(value & 0xFF))) << 8)
                                       | Reverse8(static_cast<Byte>(value >> 8)));
        }
        /// <summary>反转 32 位。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>反转结果。</returns>
        [[nodiscard]] static UInt32 Reverse32(UInt32 value) noexcept
        {
            return (static_cast<UInt32>(Reverse8(static_cast<Byte>(value & 0xFF))) << 24)
                | (static_cast<UInt32>(Reverse8(static_cast<Byte>((value >> 8) & 0xFF))) << 16)
                | (static_cast<UInt32>(Reverse8(static_cast<Byte>((value >> 16) & 0xFF))) << 8)
                | static_cast<UInt32>(Reverse8(static_cast<Byte>(value >> 24)));
        }
        /// <summary>反转 64 位。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>反转结果。</returns>
        [[nodiscard]] static UInt64 Reverse64(UInt64 value) noexcept
        {
            return (static_cast<UInt64>(Reverse32(static_cast<UInt32>(value & 0xFFFFFFFFu))) << 32)
                | Reverse32(static_cast<UInt32>(value >> 32));
        }
        /// <summary>就地反转字节序列中每个字节的位。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>处理的字节数。</returns>
        static SizeType ReverseBytesInPlace(Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { data[i] = Reverse8(data[i]); }
            return count;
        }
    private:
        /// <summary>取反转表。</summary>
        /// <returns>表首指针。</returns>
        [[nodiscard]] static const Byte* Table() noexcept
        {
            static Byte table[256];
            static bool ready = false;
            if (!ready)
            {
                for (UInt32 value = 0; value < 256; ++value)
                {
                    Byte reversed = 0;
                    for (UInt32 bit = 0; bit < 8; ++bit)
                    {
                        if (((value >> bit) & 1u) != 0) { reversed = static_cast<Byte>(reversed | (0x80u >> bit)); }
                    }
                    table[value] = reversed;
                }
                ready = true;
            }
            return table;
        }
    };
}
#endif  // ASL_ALGORITHMS_BITREVERSETABLE_H
