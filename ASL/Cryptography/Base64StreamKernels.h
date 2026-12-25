// ASL/Cryptography/Base64StreamKernels.h
// 分块 Base64 流式编解码内核
#ifndef ASL_CRYPTOGRAPHY_BASE64STREAMKERNELS_H
#define ASL_CRYPTOGRAPHY_BASE64STREAMKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>分块 Base64 流式编解码内核内核。</summary>
    class Base64StreamKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base64StreamKernels() = delete;
        /// <summary>计算编码后字符数（含填充）。</summary>
        /// <param name="byteCount">输入字节数。</param>
        /// <returns>输出字符数。</returns>
        [[nodiscard]] static SizeType EncodedSize(SizeType byteCount) noexcept
        {
            return ((byteCount + 2) / 3) * 4;
        }
        /// <summary>按 3 字节分组编码为标准 Base64。</summary>
        /// <param name="input">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <returns>输出字符数。</returns>
        static SizeType Encode(const UInt8* input, SizeType length, char* output) noexcept
        {
            static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            SizeType written = 0;
            for (SizeType i = 0; i < length; i += 3)
            {
                const UInt32 b0 = input[i];
                const UInt32 b1 = (i + 1 < length) ? input[i + 1] : 0u;
                const UInt32 b2 = (i + 2 < length) ? input[i + 2] : 0u;
                const UInt32 triple = (b0 << 16) | (b1 << 8) | b2;
                output[written++] = alphabet[(triple >> 18) & 0x3Fu];
                output[written++] = alphabet[(triple >> 12) & 0x3Fu];
                output[written++] = (i + 1 < length) ? alphabet[(triple >> 6) & 0x3Fu] : '=';
                output[written++] = (i + 2 < length) ? alphabet[triple & 0x3Fu] : '=';
            }
            return written;
        }
        /// <summary>将 Base64 字符映射到 0..63。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>映射值，非法返回 -1。</returns>
        [[nodiscard]] static int DecodeChar(char ch) noexcept
        {
            if (ch >= 'A' && ch <= 'Z') { return ch - 'A'; }
            if (ch >= 'a' && ch <= 'z') { return ch - 'a' + 26; }
            if (ch >= '0' && ch <= '9') { return ch - '0' + 52; }
            if (ch == '+') { return 62; }
            if (ch == '/') { return 63; }
            return -1;
        }
        /// <summary>解码标准 Base64 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="length">字符数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="written">输出字节数。</param>
        /// <returns>消耗字符数，非法返回 0。</returns>
        static SizeType Decode(const char* text, SizeType length, UInt8* output, SizeType& written) noexcept
        {
            written = 0;
            if ((length % 4) != 0) { return 0; }
            for (SizeType i = 0; i < length; i += 4)
            {
                const int a = DecodeChar(text[i]);
                const int b = DecodeChar(text[i + 1]);
                if (a < 0 || b < 0) { return 0; }
                const bool pad2 = (text[i + 2] == '=');
                const bool pad3 = (text[i + 3] == '=');
                if (pad2 && !pad3) { return 0; }
                const int c = pad2 ? 0 : DecodeChar(text[i + 2]);
                const int d = pad3 ? 0 : DecodeChar(text[i + 3]);
                if (c < 0 || d < 0) { return 0; }
                const UInt32 triple = (static_cast<UInt32>(a) << 18) |
                                      (static_cast<UInt32>(b) << 12) |
                                      (static_cast<UInt32>(c) << 6) |
                                      static_cast<UInt32>(d);
                output[written++] = static_cast<UInt8>((triple >> 16) & 0xFFu);
                if (!pad2) { output[written++] = static_cast<UInt8>((triple >> 8) & 0xFFu); }
                if (!pad3) { output[written++] = static_cast<UInt8>(triple & 0xFFu); }
            }
            return length;
        }

        public:
        /// <summary>从 64 位字中提取任意位段；width 为 0 返回 0。</summary>
        /// <param name="value">源字。</param>
        /// <param name="offset">起始位。</param>
        /// <param name="width">位宽。</param>
        /// <returns>提取的位段值。</returns>
        [[nodiscard]] static UInt64 ExtractBits(UInt64 value, SizeType offset, SizeType width) noexcept
        {
            if (width == 0 || offset >= 64) { return 0; }
            const UInt64 shifted = value >> offset;
            const UInt64 mask = width >= 64 - offset ? (~0ull << (64 - offset)) : ((1ull << width) - 1ull);
            return shifted & mask;
        }

        /// <summary>把位段写入目标字的指定位置（先清零再写入）。</summary>
        /// <param name="target">目标字。</param>
        /// <param name="field">待写入位段。</param>
        /// <param name="offset">起始位。</param>
        /// <param name="width">位宽。</param>
        /// <returns>更新后的字。</returns>
        [[nodiscard]] static UInt64 InsertBits(UInt64 target, UInt64 field, SizeType offset, SizeType width) noexcept
        {
            if (width == 0 || offset >= 64) { return target; }
            const UInt64 mask = width >= 64 - offset ? (~0ull << (64 - offset)) : ((1ull << width) - 1ull);
            return (target & ~(mask << offset)) | ((field & mask) << offset);
        }

        /// <summary>整数最高置位位置加一（0 返回 0）。</summary>
        /// <param name="value">输入无符号整数。</param>
        /// <returns>有效二进制位数。</returns>
        [[nodiscard]] static SizeType BitLength(UInt64 value) noexcept
        {
            SizeType bits = 0;
            while (value != 0) { ++bits; value >>= 1; }
            return bits;
        }

        /// <summary>向上取整到 2 的幂（不超过 2 的 63 次方）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>不小于输入的最小 2 的幂。</returns>
        [[nodiscard]] static UInt64 RoundUpPow2(UInt64 value) noexcept
        {
            if (value <= 1) { return 1; }
            if (value > (1ull << 63)) { return 1ull << 63; }
            UInt64 result = 1;
            while (result < value) { result <<= 1; }
            return result;
        }

        /// <summary>按 2 的幂对齐向下取整；alignment 非 2 的幂时退化为加法取模。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="alignment">对齐粒度。</param>
        /// <returns>对齐后的值。</returns>
        [[nodiscard]] static UInt64 AlignDown(UInt64 value, UInt64 alignment) noexcept
        {
            if (alignment == 0) { return value; }
            if ((alignment & (alignment - 1)) == 0) { return value & ~(alignment - 1); }
            return value - (value % alignment);
        }

    };
}
#endif  // ASL_CRYPTOGRAPHY_BASE64STREAMKERNELS_H
