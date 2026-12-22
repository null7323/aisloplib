// ASL/Formats/QuicVarintCodec.h
// QUIC 变长整数编解码
#ifndef ASL_FORMATS_QUICVARINTCODEC_H
#define ASL_FORMATS_QUICVARINTCODEC_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>QUIC 变长整数解码结果。</summary>
    struct QuicVarintCodecInfo
    {
        /// <summary>解码出的数值。</summary>
        UInt64 Value = 0;
        /// <summary>占用的字节数，取 1、2、4 或 8。</summary>
        SizeType EncodedSize = 0;
    };

    /// <summary>QUIC 变长整数编解码器。</summary>
    /// <remarks>
    /// 首字节高 2 位决定后续字节数：0 表示 1 字节、1 表示 2 字节、
    /// 2 表示 4 字节、3 表示 8 字节；首字节低 6 位始终是数值高位。
    /// </remarks>
    class QuicVarintCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QuicVarintCodec() = delete;
        /// <summary>解码变长整数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>缓冲长度足够时返回 true。</returns>
        static bool Decode(const Byte* data, SizeType length, QuicVarintCodecInfo& info)
        {
            if (data == nullptr || length == 0) { return false; }
            const SizeType size = SizeFromFirstByte(data[0]);
            if (length < size) { return false; }
            UInt64 value = static_cast<UInt64>(data[0] & 0x3F);
            for (SizeType index = 1; index < size; ++index)
            {
                value = (value << 8) | static_cast<UInt64>(data[index]);
            }
            QuicVarintCodecInfo result;
            result.Value = value;
            result.EncodedSize = size;
            info = result;
            return true;
        }
        /// <summary>编码变长整数。</summary>
        /// <param name="value">待编码数值。</param>
        /// <param name="buffer">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入的字节数；失败返回 0。</returns>
        static SizeType Encode(UInt64 value, Byte* buffer, SizeType capacity)
        {
            const SizeType size = EncodedSize(value);
            if (size == 0 || buffer == nullptr || capacity < size) { return 0; }
            const UInt8 prefix = static_cast<UInt8>(SizeToPrefix(size) << 6);
            const UInt8 high = static_cast<UInt8>((value >> (8 * (size - 1))) & 0x3F);
            buffer[0] = static_cast<Byte>(prefix | high);
            for (SizeType index = 1; index < size; ++index)
            {
                buffer[index] = static_cast<Byte>((value >> (8 * (size - 1 - index))) & 0xFF);
            }
            return size;
        }
        /// <summary>计算编码所需字节数。</summary>
        /// <param name="value">数值。</param>
        /// <returns>1、2、4、8；超出 62 位范围返回 0。</returns>
        static SizeType EncodedSize(UInt64 value) noexcept
        {
            if (value < (static_cast<UInt64>(1) << 6)) { return 1; }
            if (value < (static_cast<UInt64>(1) << 14)) { return 2; }
            if (value < (static_cast<UInt64>(1) << 30)) { return 4; }
            if (value < (static_cast<UInt64>(1) << 62)) { return 8; }
            return 0;
        }
    private:
        /// <summary>由首字节高 2 位算出编码长度。</summary>
        /// <param name="first">首字节。</param>
        /// <returns>1、2、4 或 8。</returns>
        [[nodiscard]] static SizeType SizeFromFirstByte(Byte first) noexcept
        {
            return static_cast<SizeType>(1) << (first >> 6);
        }
        /// <summary>把编码长度折成首字节高 2 位的值。</summary>
        /// <param name="size">编码长度。</param>
        /// <returns>0 到 3。</returns>
        [[nodiscard]] static UInt8 SizeToPrefix(SizeType size) noexcept
        {
            if (size == 1) { return 0; }
            if (size == 2) { return 1; }
            if (size == 4) { return 2; }
            return 3;
        }
    };
}
#endif  // ASL_FORMATS_QUICVARINTCODEC_H
