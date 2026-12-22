// ASL/Cryptography/XorBytesFast.h
// 字宽 XOR 缓冲
#ifndef ASL_CRYPTOGRAPHY_XORBYTESFAST_H
#define ASL_CRYPTOGRAPHY_XORBYTESFAST_H
#include "../Core/Types.h"
namespace ASL::Cryptography
{
    /// <summary>字节缓冲异或（8 字节字批处理）。</summary>
    /// <remarks>
    /// 掩码/密钥长度远小于数据时，异或本身是带宽瓶颈；
    /// 按 8 字节字写比逐字节写减少约 7/8 的存储指令。
    /// </remarks>
    class XorBytesFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XorBytesFast() = delete;
        /// <summary>就地异或掩码（掩码循环复用）。</summary>
        /// <param name="data">待处理缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <param name="mask">掩码。</param>
        /// <param name="maskLength">掩码长度（可为 0，此时直接返回）。</param>
        /// <returns>处理的字节数。</returns>
        static SizeType ApplyInPlace(Byte* data, SizeType count, const Byte* mask,
                                     SizeType maskLength) noexcept
        {
            if (data == nullptr || mask == nullptr || maskLength == 0) { return 0; }
            SizeType index = 0;
            while (index + 8 <= count)
            {
                UInt64 word = Read64(data + index);
                for (SizeType i = 0; i < 8; ++i)
                {
                    const SizeType maskIndex = (index + i) % maskLength;
                    word ^= static_cast<UInt64>(mask[maskIndex]) << (i * 8);
                }
                Write64(data + index, word);
                index += 8;
            }
            for (; index < count; ++index)
            {
                data[index] = static_cast<Byte>(data[index] ^ mask[index % maskLength]);
            }
            return count;
        }
        /// <summary>异或结果写入目标缓冲。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <param name="count">字节数。</param>
        /// <returns>写入的字节数。</returns>
        static SizeType Combine(Byte* destination, const Byte* left, const Byte* right,
                                SizeType count) noexcept
        {
            if (destination == nullptr || left == nullptr || right == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                destination[i] = static_cast<Byte>(left[i] ^ right[i]);
            }
            return count;
        }
        /// <summary>把固定单字节掩码应用到缓冲。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <param name="value">掩码字节。</param>
        /// <returns>处理的字节数。</returns>
        static SizeType ApplyByte(Byte* data, SizeType count, Byte value) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                data[i] = static_cast<Byte>(data[i] ^ value);
            }
            return count;
        }
        /// <summary>统计异或结果中非零字节个数。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>不同字节的个数。</returns>
        [[nodiscard]] static SizeType DifferenceCount(const Byte* left, const Byte* right,
                                                      SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += left[i] != right[i] ? 1u : 0u;
            }
            return total;
        }
    private:
        /// <summary>按小端读 8 字节。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt64 Read64(const Byte* source) noexcept
        {
            UInt64 value = 0;
            for (int i = 7; i >= 0; --i) { value = (value << 8) | source[i]; }
            return value;
        }
        /// <summary>按小端写 8 字节。</summary>
        /// <param name="destination">目标指针。</param>
        /// <param name="value">写入值。</param>
        static void Write64(Byte* destination, UInt64 value) noexcept
        {
            for (int i = 0; i < 8; ++i)
            {
                destination[i] = static_cast<Byte>((value >> (i * 8)) & 0xFFull);
            }
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_XORBYTESFAST_H
