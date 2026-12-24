// ASL/Serialization/HexStreamKernels.h
// 十六进制流式编解码内核
#ifndef ASL_SERIALIZATION_HEXSTREAMKERNELS_H
#define ASL_SERIALIZATION_HEXSTREAMKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>十六进制流式编解码内核内核。</summary>
    class HexStreamKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexStreamKernels() = delete;
        /// <summary>解析单个十六进制字符。</summary>
        /// <param name="ch">输入字符。</param>
        /// <param name="value">输出半字节值。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool DecodeNibble(char ch, UInt8& value) noexcept
        {
            if (ch >= '0' && ch <= '9') { value = static_cast<UInt8>(ch - '0'); return true; }
            if (ch >= 'a' && ch <= 'f') { value = static_cast<UInt8>(ch - 'a' + 10); return true; }
            if (ch >= 'A' && ch <= 'F') { value = static_cast<UInt8>(ch - 'A' + 10); return true; }
            return false;
        }
        /// <summary>编码为小写十六进制字符串。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符缓冲，长度至少 2*length。</param>
        /// <returns>输出字符数。</returns>
        static SizeType EncodeLower(const UInt8* data, SizeType length, char* output) noexcept
        {
            static const char digits[] = "0123456789abcdef";
            for (SizeType i = 0; i < length; ++i)
            {
                output[2 * i] = digits[(data[i] >> 4) & 0xFu];
                output[2 * i + 1] = digits[data[i] & 0xFu];
            }
            return 2 * length;
        }
        /// <summary>解码偶数长度十六进制字符串。</summary>
        /// <param name="text">输入字符。</param>
        /// <param name="length">字符数。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <returns>输出字节数，非法返回 0。</returns>
        static SizeType Decode(const char* text, SizeType length, UInt8* output) noexcept
        {
            if ((length & 1u) != 0u) { return 0; }
            for (SizeType i = 0; i < length; i += 2)
            {
                UInt8 hi = 0, lo = 0;
                if (!DecodeNibble(text[i], hi) || !DecodeNibble(text[i + 1], lo)) { return 0; }
                output[i / 2] = static_cast<UInt8>((hi << 4) | lo);
            }
            return length / 2;
        }
    };
}
#endif  // ASL_SERIALIZATION_HEXSTREAMKERNELS_H
