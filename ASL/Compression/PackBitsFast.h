// ============================================================================
//  ASL/Compression/PackBitsFast.h
//  PackBits RLE 快速编解码：安全区段批量拷贝 + 单次容量预留
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  PackBits（0x00..0x7F 字面长度 n+1，0x81..0xFF 重复 257-n，0x80 空操作）
//  在扫描线、图标和 Sun Raster 中大量使用。逐字节 PushBack 会带来反复扩容；
//  本文件先线性扫描出字面段与重复段，一次 Reserve 后用 Append(StringView)
//  批量搬运，并提供零分配 DecodeInto 与编码上界估算。
// ============================================================================
#ifndef ASL_COMPRESSION_PACKBITSFAST_H
#define ASL_COMPRESSION_PACKBITSFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Compression
{
    /// <summary>Apple PackBits 行程编码快速路径。</summary>
    class PackBitsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PackBitsFast() = delete;

        /// <summary>估算编码后最大字节数（不含安全余量之外的额外头）。</summary>
        /// <param name="inputLength">原始字节数。</param>
        /// <returns>Encode 输出长度的上界。</returns>
        [[nodiscard]] static SizeType EncodedBound(SizeType inputLength) noexcept
        {
            if (inputLength == 0) { return 0; }
            return inputLength + (inputLength + 127u) / 128u;
        }

        /// <summary>编码到目标字符串末尾（一次预留精确上界）。</summary>
        /// <param name="input">原始字节。</param>
        /// <param name="output">追加目标；失败时保持不变（空输入时不追加）。</param>
        /// <returns>成功返回 true；输入为空返回 false。</returns>
        static bool EncodeInto(StringView input, String& output)
        {
            const SizeType length = input.Length();
            if (length == 0) { return false; }
            output.Reserve(output.Length() + EncodedBound(length));
            SizeType i = 0;
            while (i < length)
            {
                // 先探测连续 3 个及以上相同字节
                SizeType run = 1;
                while (i + run < length && input[i + run] == input[i] && run < 128)
                {
                    ++run;
                }
                if (run >= 3)
                {
                    output.PushBack(static_cast<char>(257u - run));
                    output.PushBack(input[i]);
                    i += run;
                    continue;
                }
                // 否则收集字面段（最多 128 字节，若末尾只有 1~2 字节也按字面写出）
                const SizeType start = i;
                ++i;
                while (i < length && i - start < 128)
                {
                    SizeType probe = 1;
                    while (i + probe < length && input[i + probe] == input[i] &&
                           probe < 3)
                    {
                        ++probe;
                    }
                    if (probe >= 3) { break; }
                    ++i;
                }
                const SizeType literalLength = i - start;
                output.PushBack(static_cast<char>(literalLength - 1));
                output.Append(StringView(input.Data() + start, literalLength));
            }
            return true;
        }

        /// <summary>编码为 PackBits 字节串。</summary>
        /// <param name="input">原始字节。</param>
        /// <returns>编码结果；空输入返回空串。</returns>
        [[nodiscard]] static String Encode(StringView input)
        {
            String output;
            (void)EncodeInto(input, output);
            return output;
        }

        /// <summary>解码到目标字符串末尾（一次预留容量）。</summary>
        /// <param name="input">PackBits 编码字节。</param>
        /// <param name="output">追加目标；解码失败时保持不变。</param>
        /// <returns>成功返回 true；控制码越界或负载截断返回 false。</returns>
        static bool DecodeInto(StringView input, String& output)
        {
            if (input.IsEmpty()) { return false; }
            SizeType bound = 0;
            if (!DecodedLength(input, bound)) { return false; }
            const SizeType previous = output.Length();
            output.Reserve(previous + bound);
            SizeType i = 0;
            while (i < input.Length())
            {
                const signed char code = static_cast<signed char>(input[i++]);
                if (code >= 0)
                {
                    const SizeType count = static_cast<SizeType>(code) + 1;
                    if (i + count > input.Length())
                    {
                        output.Resize(previous);
                        return false;
                    }
                    output.Append(StringView(input.Data() + i, count));
                    i += count;
                }
                else if (code != -128)
                {
                    if (i >= input.Length())
                    {
                        output.Resize(previous);
                        return false;
                    }
                    const SizeType count = 257u - static_cast<unsigned char>(code);
                    for (SizeType k = 0; k < count; ++k)
                    {
                        output.PushBack(input[i]);
                    }
                    ++i;
                }
            }
            return true;
        }

        /// <summary>解码为原始字节串。</summary>
        /// <param name="input">PackBits 编码字节。</param>
        /// <returns>解码结果；失败返回空串。</returns>
        [[nodiscard]] static String Decode(StringView input)
        {
            String output;
            return DecodeInto(input, output) ? output : String();
        }

        /// <summary>预计算 PackBits 解码后的字节数（不解压）。</summary>
        /// <param name="input">PackBits 编码字节。</param>
        /// <param name="length">输出解码字节数（失败时保持不变）。</param>
        /// <returns>码流合法返回 true，控制码或截断错误返回 false。</returns>
        [[nodiscard]] static bool DecodedLength(StringView input,
                                                SizeType& length) noexcept
        {
            SizeType total = 0;
            SizeType i = 0;
            while (i < input.Length())
            {
                const signed char code = static_cast<signed char>(input[i++]);
                if (code >= 0)
                {
                    const SizeType count = static_cast<SizeType>(code) + 1;
                    if (i + count > input.Length()) { return false; }
                    total += count;
                    i += count;
                }
                else if (code != -128)
                {
                    if (i >= input.Length()) { return false; }
                    total += 257u - static_cast<unsigned char>(code);
                    ++i;
                }
            }
            length = total;
            return true;
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_PACKBITSFAST_H
