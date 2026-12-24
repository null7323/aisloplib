// ASL/Serialization/TlvLengthCodec.h
// BER/DER 长度字段编解码工具
#ifndef ASL_SERIALIZATION_TLVLENGTHCODEC_H
#define ASL_SERIALIZATION_TLVLENGTHCODEC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>BER/DER 长度字段编解码工具内核。</summary>
    class TlvLengthCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TlvLengthCodec() = delete;
        /// <summary>计算 DER 长度字段字节数。</summary>
        /// <param name="length">内容长度。</param>
        /// <returns>长度字段字节数。</returns>
        [[nodiscard]] static SizeType EncodedSize(SizeType length) noexcept
        {
            if (length < 0x80u) { return 1; }
            SizeType bytes = 0;
            SizeType v = length;
            while (v > 0) { ++bytes; v >>= 8; }
            return 1 + bytes;
        }
        /// <summary>编码 DER 长度字段。</summary>
        /// <param name="length">内容长度。</param>
        /// <param name="output">输出缓冲（至少 9 字节）。</param>
        /// <returns>写入字节数，不支持返回 0。</returns>
        static SizeType Encode(SizeType length, UInt8* output) noexcept
        {
            const SizeType size = EncodedSize(length);
            if (size > 9) { return 0; }
            if (length < 0x80u) { output[0] = static_cast<UInt8>(length); return 1; }
            output[0] = static_cast<UInt8>(0x80u | (size - 1));
            for (SizeType i = 1; i < size; ++i)
            {
                output[size - i] = static_cast<UInt8>((length >> (8 * (i - 1))) & 0xFFu);
            }
            return size;
        }
        /// <summary>解码 DER 长度字段（拒绝非最短编码）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">输出内容长度。</param>
        /// <param name="consumed">输出消耗字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType length, SizeType& value, SizeType& consumed) noexcept
        {
            value = 0; consumed = 0;
            if (data == nullptr || length == 0) { return false; }
            const UInt8 first = data[0];
            if (first < 0x80u) { value = first; consumed = 1; return true; }
            if (first == 0x80u || first == 0xFFu) { return false; }
            const SizeType count = first & 0x7Fu;
            if (count > 8 || length < 1 + count) { return false; }
            if (data[1] == 0) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                value = (value << 8) | data[1 + i];
            }
            consumed = 1 + count;
            return value >= 0x80u;
        }
    };
}
#endif  // ASL_SERIALIZATION_TLVLENGTHCODEC_H
