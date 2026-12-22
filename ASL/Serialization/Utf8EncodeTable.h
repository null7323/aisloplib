// ASL/Serialization/Utf8EncodeTable.h
// UTF-8 编解码（表驱动首字节）
#ifndef ASL_SERIALIZATION_UTF8ENCODETABLE_H
#define ASL_SERIALIZATION_UTF8ENCODETABLE_H
#include "../Core/Types.h"
namespace ASL::Serialization
{
    /// <summary>码点与 UTF-8 之间的紧凑编解码。</summary>
    /// <remarks>
    /// 编码按码点区间选择字节数与位掩码；解码按首字节的高位模式定长，
    /// 越界与代理区一律拒绝，输出缓冲由调用方提供以避免分配。
    /// </remarks>
    class Utf8EncodeTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8EncodeTable() = delete;
        /// <summary>编码单个码点。</summary>
        /// <param name="codePoint">码点（0-0x10FFFF）。</param>
        /// <param name="output">输出缓冲（至少 4 字节）。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>写入字节数；非法码点或容量不足返回 0。</returns>
        static SizeType Encode(UInt32 codePoint, char* output, SizeType capacity) noexcept
        {
            if (output == nullptr) { return 0; }
            if (codePoint > 0x10FFFFu || (codePoint >= 0xD800u && codePoint <= 0xDFFFu)) { return 0; }
            if (codePoint < 0x80u)
            {
                if (capacity < 1) { return 0; }
                output[0] = static_cast<char>(codePoint);
                return 1;
            }
            if (codePoint < 0x800u)
            {
                if (capacity < 2) { return 0; }
                output[0] = static_cast<char>(0xC0u | (codePoint >> 6));
                output[1] = static_cast<char>(0x80u | (codePoint & 0x3Fu));
                return 2;
            }
            if (codePoint < 0x10000u)
            {
                if (capacity < 3) { return 0; }
                output[0] = static_cast<char>(0xE0u | (codePoint >> 12));
                output[1] = static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu));
                output[2] = static_cast<char>(0x80u | (codePoint & 0x3Fu));
                return 3;
            }
            if (capacity < 4) { return 0; }
            output[0] = static_cast<char>(0xF0u | (codePoint >> 18));
            output[1] = static_cast<char>(0x80u | ((codePoint >> 12) & 0x3Fu));
            output[2] = static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu));
            output[3] = static_cast<char>(0x80u | (codePoint & 0x3Fu));
            return 4;
        }
        /// <summary>解码一个码点。</summary>
        /// <param name="input">输入缓冲。</param>
        /// <param name="count">可用字节数。</param>
        /// <param name="codePoint">输出码点。</param>
        /// <returns>消耗字节数；非法返回 0。</returns>
        static SizeType Decode(const char* input, SizeType count, UInt32& codePoint) noexcept
        {
            codePoint = 0;
            if (input == nullptr || count == 0) { return 0; }
            const Byte lead = static_cast<Byte>(input[0]);
            SizeType length = 0;
            UInt32 value = 0;
            if (lead < 0x80u) { codePoint = lead; return 1; }
            if ((lead & 0xE0u) == 0xC0u) { length = 2; value = lead & 0x1Fu; }
            else if ((lead & 0xF0u) == 0xE0u) { length = 3; value = lead & 0x0Fu; }
            else if ((lead & 0xF8u) == 0xF0u) { length = 4; value = lead & 0x07u; }
            else { return 0; }
            if (length > count) { return 0; }
            for (SizeType i = 1; i < length; ++i)
            {
                const Byte byte = static_cast<Byte>(input[i]);
                if ((byte & 0xC0u) != 0x80u) { return 0; }
                value = (value << 6) | (byte & 0x3Fu);
            }
            if (value > 0x10FFFFu || (value >= 0xD800u && value <= 0xDFFFu)) { return 0; }
            codePoint = value;
            return length;
        }
        /// <summary>取编码后的字节数。</summary>
        /// <param name="codePoint">码点。</param>
        /// <returns>1-4；非法返回 0。</returns>
        [[nodiscard]] static SizeType SizeOf(UInt32 codePoint) noexcept
        {
            if (codePoint < 0x80u) { return 1; }
            if (codePoint < 0x800u) { return 2; }
            if (codePoint < 0x10000u) { return 3; }
            if (codePoint <= 0x10FFFFu) { return 4; }
            return 0;
        }
    };
}
#endif  // ASL_SERIALIZATION_UTF8ENCODETABLE_H
