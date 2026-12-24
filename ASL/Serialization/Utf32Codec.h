// ASL/Serialization/Utf32Codec.h
// UTF-32 与 UTF-8 互转工具
#ifndef ASL_SERIALIZATION_UTF32CODEC_H
#define ASL_SERIALIZATION_UTF32CODEC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>UTF-32 与 UTF-8 互转工具内核。</summary>
    class Utf32Codec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf32Codec() = delete;
        /// <summary>将单个 Unicode 码点编码为 UTF-8。</summary>
        /// <param name="code">码点 0..0x10FFFF（不含代理区）。</param>
        /// <param name="output">输出缓冲（至少 4 字节）。</param>
        /// <returns>写入字节数，非法码点返回 0。</returns>
        static SizeType EncodeCodePoint(UInt32 code, UInt8* output) noexcept
        {
            if (code > 0x10FFFFu || (code >= 0xD800u && code <= 0xDFFFu)) { return 0; }
            if (code < 0x80u) { output[0] = static_cast<UInt8>(code); return 1; }
            if (code < 0x800u)
            {
                output[0] = static_cast<UInt8>(0xC0u | (code >> 6));
                output[1] = static_cast<UInt8>(0x80u | (code & 0x3Fu));
                return 2;
            }
            if (code < 0x10000u)
            {
                output[0] = static_cast<UInt8>(0xE0u | (code >> 12));
                output[1] = static_cast<UInt8>(0x80u | ((code >> 6) & 0x3Fu));
                output[2] = static_cast<UInt8>(0x80u | (code & 0x3Fu));
                return 3;
            }
            output[0] = static_cast<UInt8>(0xF0u | (code >> 18));
            output[1] = static_cast<UInt8>(0x80u | ((code >> 12) & 0x3Fu));
            output[2] = static_cast<UInt8>(0x80u | ((code >> 6) & 0x3Fu));
            output[3] = static_cast<UInt8>(0x80u | (code & 0x3Fu));
            return 4;
        }
        /// <summary>从 UTF-8 序列解码单个码点。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">可用字节数。</param>
        /// <param name="code">输出码点。</param>
        /// <returns>消耗字节数，非法返回 0。</returns>
        static SizeType DecodeCodePoint(const UInt8* data, SizeType length, UInt32& code) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            const UInt8 lead = data[0];
            if (lead < 0x80u) { code = lead; return 1; }
            SizeType extra = 0; UInt32 value = 0;
            if (lead >= 0xC2u && lead <= 0xDFu) { extra = 1; value = lead & 0x1Fu; }
            else if (lead >= 0xE0u && lead <= 0xEFu) { extra = 2; value = lead & 0x0Fu; }
            else if (lead >= 0xF0u && lead <= 0xF4u) { extra = 3; value = lead & 0x07u; }
            else { return 0; }
            if (length < 1 + extra) { return 0; }
            for (SizeType i = 1; i <= extra; ++i)
            {
                if ((data[i] & 0xC0u) != 0x80u) { return 0; }
                value = (value << 6) | (data[i] & 0x3Fu);
            }
            if ((extra == 2 && value < 0x800u) || (extra == 3 && value < 0x10000u) ||
                (value >= 0xD800u && value <= 0xDFFFu) || value > 0x10FFFFu) { return 0; }
            code = value;
            return 1 + extra;
        }
        /// <summary>把 UTF-8 文本转换为码点数组。</summary>
        /// <param name="text">输入 UTF-8 文本。</param>
        /// <param name="output">输出码点数组。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>转换成功返回 true。</returns>
        static bool FromUtf8(StringView text, UInt32* output, SizeType capacity)
        {
            SizeType count = 0, i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                if (count >= capacity) { return false; }
                UInt32 code = 0;
                const SizeType used = DecodeCodePoint(reinterpret_cast<const UInt8*>(text.Data() + i),
                                                      text.Length() - i, code);
                if (used == 0) { return false; }
                output[count++] = code;
                i += used;
            }
            return true;
        }
    };
}
#endif  // ASL_SERIALIZATION_UTF32CODEC_H
