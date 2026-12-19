// ============================================================================
//  ASL/Compression/LzssFast.h
//  LZSS 滑动窗口压缩：4 KB 窗口 + 3 字节哈希链 + 字节对齐令牌流
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置、日志与固件分区常见大量局部重复文本，需要一个实现简短、无外部
//  依赖的 LZ 压缩器。本文件使用 3 字节哈希索引最近位置（4096 项表），在
//  最近 4096 字节窗口中寻找 3..18 字节匹配，输出自描述的字节对齐令牌：
//  控制字节 0..127 表示随后 h+1 个原始字节，128..255 表示长度 h-128+3 的
//  匹配并跟随 2 字节小端偏移。解压单遍完成并在损坏输入时保持输出不变。
// ============================================================================
#ifndef ASL_COMPRESSION_LZSSFAST_H
#define ASL_COMPRESSION_LZSSFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Compression
{
    /// <summary>字节对齐令牌的 LZSS 压缩/解压器。</summary>
    class LzssFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LzssFast() = delete;

        /// <summary>滑动窗口最大回溯距离。</summary>
        static constexpr SizeType WindowSize = 4096;
        /// <summary>最短匹配长度。</summary>
        static constexpr SizeType MinMatch = 3;
        /// <summary>最长匹配长度。</summary>
        static constexpr SizeType MaxMatch = 18;

        /// <summary>压缩字节串；空输入返回空串。</summary>
        /// <param name="input">原始字节。</param>
        /// <returns>压缩令牌流。</returns>
        [[nodiscard]] static String Compress(StringView input)
        {
            String output;
            const SizeType length = input.Length();
            if (length == 0) { return output; }
            output.Reserve(length + length / 128 + 4);
            Collections::List<Int32> head;
            head.Resize(4096);
            for (SizeType i = 0; i < 4096; ++i) { head[i] = -1; }
            SizeType literalStart = 0;
            SizeType pos = 0;
            while (pos < length)
            {
                SizeType bestLength = 0;
                SizeType bestOffset = 0;
                if (pos + MinMatch <= length)
                {
                    const UInt32 hash = Hash3(input, pos);
                    const Int32 candidate = head[static_cast<SizeType>(hash)];
                    head[static_cast<SizeType>(hash)] = static_cast<Int32>(pos);
                    if (candidate >= 0 &&
                        pos - static_cast<SizeType>(candidate) <= WindowSize)
                    {
                        const SizeType start = static_cast<SizeType>(candidate);
                        SizeType matched = 0;
                        while (matched < MaxMatch && pos + matched < length &&
                               input[start + matched] == input[pos + matched])
                        {
                            ++matched;
                        }
                        if (matched >= MinMatch)
                        {
                            bestLength = matched;
                            bestOffset = pos - start;
                        }
                    }
                }
                if (bestLength >= MinMatch)
                {
                    FlushLiterals(input, literalStart, pos - literalStart, output);
                    output.PushBack(static_cast<char>(128 + (bestLength - MinMatch)));
                    output.PushBack(static_cast<char>(bestOffset & 0xFFu));
                    output.PushBack(static_cast<char>((bestOffset >> 8) & 0xFFu));
                    for (SizeType k = 1; k < bestLength && pos + k + MinMatch <= length; ++k)
                    {
                        const UInt32 hash = Hash3(input, pos + k);
                        head[static_cast<SizeType>(hash)] = static_cast<Int32>(pos + k);
                    }
                    pos += bestLength;
                    literalStart = pos;
                }
                else
                {
                    ++pos;
                }
            }
            FlushLiterals(input, literalStart, length - literalStart, output);
            return output;
        }

        /// <summary>解压令牌流到目标字符串（失败时保持目标不变）。</summary>
        /// <param name="input">压缩令牌流。</param>
        /// <param name="output">追加目标；损坏输入返回 false 且不追加任何字节。</param>
        /// <returns>解压成功返回 true；截断、非法长度或偏移越界返回 false。</returns>
        static bool DecompressInto(StringView input, String& output)
        {
            String decoded;
            SizeType pos = 0;
            while (pos < input.Length())
            {
                const unsigned char control = static_cast<unsigned char>(input[pos++]);
                if (control < 128)
                {
                    const SizeType count = static_cast<SizeType>(control) + 1;
                    if (pos + count > input.Length()) { return false; }
                    decoded.Append(input.SubView(pos, count));
                    pos += count;
                }
                else
                {
                    const SizeType count = static_cast<SizeType>(control - 128) + MinMatch;
                    if (pos + 2 > input.Length()) { return false; }
                    const SizeType offset = static_cast<SizeType>(
                        static_cast<unsigned char>(input[pos])) |
                        (static_cast<SizeType>(static_cast<unsigned char>(input[pos + 1])) << 8);
                    pos += 2;
                    if (offset == 0 || offset > decoded.Length()) { return false; }
                    for (SizeType k = 0; k < count; ++k)
                    {
                        decoded.PushBack(decoded[decoded.Length() - offset]);
                    }
                }
            }
            output.Append(StringView(decoded));
            return true;
        }

        /// <summary>解压为独立字符串；失败返回空串。</summary>
        /// <param name="input">压缩令牌流。</param>
        /// <returns>解压结果。</returns>
        [[nodiscard]] static String Decompress(StringView input)
        {
            String output;
            return DecompressInto(input, output) ? output : String();
        }

    private:
        static UInt32 Hash3(StringView data, SizeType pos) noexcept
        {
            const UInt32 a = static_cast<unsigned char>(data[pos]);
            const UInt32 b = static_cast<unsigned char>(data[pos + 1]);
            const UInt32 c = static_cast<unsigned char>(data[pos + 2]);
            return ((a * 31u + b) * 31u + c) & 4095u;
        }

        static void FlushLiterals(StringView input, SizeType start, SizeType count,
                                   String& output)
        {
            while (count > 0)
            {
                const SizeType chunk = count > 128 ? 128 : count;
                output.PushBack(static_cast<char>(chunk - 1));
                output.Append(input.SubView(start, chunk));
                start += chunk;
                count -= chunk;
            }
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_LZSSFAST_H
