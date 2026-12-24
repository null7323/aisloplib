// ASL/Serialization/MsgPackHeadDecode.h
// MessagePack 头字节解码工具
#ifndef ASL_SERIALIZATION_MSGPACKHEADDECODE_H
#define ASL_SERIALIZATION_MSGPACKHEADDECODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>MessagePack 头字节解码工具内核。</summary>
    class MsgPackHeadDecode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MsgPackHeadDecode() = delete;
        /// <summary>提取 MessagePack 格式族高 3 位。</summary>
        /// <param name="head">首字节。</param>
        /// <returns>格式族编号 0..7。</returns>
        [[nodiscard]] static UInt8 FormatFamily(UInt8 head) noexcept
        {
            return static_cast<UInt8>(head >> 5);
        }
        /// <summary>解码首字节及随附整数/长度。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="family">输出格式族。</param>
        /// <param name="value">输出负载值。</param>
        /// <param name="consumed">输出消耗字节数。</param>
        /// <returns>数据完整返回 true。</returns>
        [[nodiscard]] static bool DecodeHead(const UInt8* data, SizeType length, UInt8& family, UInt64& value, SizeType& consumed) noexcept
        {
            if (data == nullptr || length == 0) { return false; }
            const UInt8 head = data[0];
            family = FormatFamily(head);
            value = 0; consumed = 1;
            const UInt8 low = head & 0x1Fu;
            if ((family <= 3 && head <= 0x7Fu) || family == 7) { value = head; return true; }
            if (family == 4) { value = (head >= 0x90u) ? (low - 16u) : low; return true; }
            if (family == 5) { value = low; return true; }
            SizeType bytes = 0;
            if (family == 6)
            {
                if (low >= 12u) { bytes = 1u << (low & 3u); }
                else if (low >= 4u && low <= 6u) { bytes = 1u << (low - 4u); }
            }
            if (bytes == 0) { value = low; return true; }
            if (length < 1 + bytes) { return false; }
            value = 0;
            for (SizeType i = 0; i < bytes; ++i) { value = (value << 8) | data[1 + i]; }
            consumed = 1 + bytes;
            return true;
        }
    };
}
#endif  // ASL_SERIALIZATION_MSGPACKHEADDECODE_H
