// ASL/Serialization/Base45Codec.h
// Base45 编解码工具（RFC 9285）
#ifndef ASL_SERIALIZATION_BASE45CODEC_H
#define ASL_SERIALIZATION_BASE45CODEC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>Base45 编解码工具（RFC 9285）内核。</summary>
    class Base45Codec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base45Codec() = delete;
        /// <summary>返回编码表第 index 个字符。</summary>
        /// <param name="index">下标 0..44。</param>
        /// <returns>字符值，越界返回 -1。</returns>
        [[nodiscard]] static int EncodeChar(SizeType index) noexcept
        {
            static const char alphabet[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:";
            if (index >= 45) { return -1; }
            return alphabet[index];
        }
        /// <summary>返回字符在 Base45 表中的下标。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>下标 0..44，非法返回 -1。</returns>
        [[nodiscard]] static int DecodeChar(char ch) noexcept
        {
            static const char alphabet[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:";
            for (SizeType i = 0; i < 45; ++i) { if (alphabet[i] == ch) { return static_cast<int>(i); } }
            return -1;
        }
        /// <summary>按 2 字节一组编码为 Base45。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符缓冲。</param>
        /// <returns>输出字符数。</returns>
        static SizeType Encode(const UInt8* data, SizeType length, char* output)
        {
            SizeType written = 0;
            for (SizeType i = 0; i < length; i += 2)
            {
                const UInt32 x = (i + 1 < length) ? ((static_cast<UInt32>(data[i]) << 8) | data[i + 1])
                                                  : static_cast<UInt32>(data[i]);
                const UInt32 q = x / 45u;
                const UInt32 r = x % 45u;
                output[written++] = static_cast<char>(EncodeChar(r));
                if (i + 1 < length)
                {
                    output[written++] = static_cast<char>(EncodeChar(q % 45u));
                    output[written++] = static_cast<char>(EncodeChar(q / 45u));
                }
                else { output[written++] = static_cast<char>(EncodeChar(q)); }
            }
            return written;
        }
        /// <summary>解码 Base45 文本。</summary>
        /// <param name="text">输入字符。</param>
        /// <param name="length">字符数。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <returns>输出字节数，非法返回 0。</returns>
        static SizeType Decode(const char* text, SizeType length, UInt8* output)
        {
            SizeType written = 0;
            for (SizeType i = 0; i < length;)
            {
                const SizeType group = (i + 2 < length) ? 3 : 2;
                if (group > length - i) { return 0; }
                const int c0 = DecodeChar(text[i]);
                const int c1 = DecodeChar(text[i + 1]);
                if (c0 < 0 || c1 < 0) { return 0; }
                UInt32 x = static_cast<UInt32>(c0) + 45u * static_cast<UInt32>(c1);
                if (group == 3)
                {
                    const int c2 = DecodeChar(text[i + 2]);
                    if (c2 < 0) { return 0; }
                    x += 2025u * static_cast<UInt32>(c2);
                    if (x > 0xFFFFu) { return 0; }
                    output[written++] = static_cast<UInt8>(x >> 8);
                    output[written++] = static_cast<UInt8>(x & 0xFFu);
                }
                else
                {
                    if (x > 0xFFu) { return 0; }
                    output[written++] = static_cast<UInt8>(x);
                }
                i += group;
            }
            return written;
        }
    };
}
#endif  // ASL_SERIALIZATION_BASE45CODEC_H
