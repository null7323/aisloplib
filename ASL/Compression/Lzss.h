#pragma once

// ============================================================================
//  ASL/Compression/Lzss.h
//  LZSS 压缩：滑动窗口 + 贪心最长匹配，字面量/匹配双类型 token
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Compression/ 下有 Deflate/GZip（LZ77+Huffman）与简单编码，但没有独立的
//  LZSS 教学/嵌入式实现。LZSS 结构最小（窗口+最短匹配），便于理解与验证，
//  常用于固件差分包、日志压缩。本文件实现确定性贪心匹配，可逐字节对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * .token 为字面量（Literal）或匹配（Match：距离 + 长度）；
//  * 每个位置在窗口内找最长匹配，长度 >= MinMatch 才编码为匹配；
//  * 解压时按 token 顺序从已解码输出复制（支持重叠匹配）。
//
//  边界
//  --------------------------------------------------------------------------
//  窗口大小与最短匹配为模板参数（默认 64 / 3）；空输入返回空 token 列表。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <vector>

namespace ASL::Compression
{
    /// <summary>LZSS token。</summary>
    struct LzssToken
    {
        /// <summary>是否为匹配。</summary>
        bool IsMatch = false;
        /// <summary>字面量值（IsMatch=false 时有效）。</summary>
        UInt8 Literal = 0;
        /// <summary>匹配距离（IsMatch=true 时有效）。</summary>
        SizeType Distance = 0;
        /// <summary>匹配长度（IsMatch=true 时有效）。</summary>
        SizeType Length = 0;
    };

    /// <summary>LZSS 编解码器（模板化窗口与最短匹配）。</summary>
    /// <typeparam name="WindowSize">滑动窗口字节数。</typeparam>
    /// <typeparam name="MinMatch">触发匹配的最短长度。</typeparam>
    template <SizeType WindowSize = 64, SizeType MinMatch = 3>
    class Lzss final
    {
    public:
        /// <summary>构造 <c>Lzss</c>：按参数初始化实例。</summary>
        Lzss() = delete;

        /// <summary>压缩字节序列。</summary>
        /// <param name="data">输入。</param>
        /// <param name="size">字节数。</param>
        /// <returns>token 列表。</returns>
        [[nodiscard]] static std::vector<LzssToken> Compress(const UInt8* data, SizeType size)
        {
            std::vector<LzssToken> tokens;
            SizeType position = 0;
            while (position < size)
            {
                SizeType bestLength = 0;
                SizeType bestDistance = 0;
                const SizeType start = (position > WindowSize) ? (position - WindowSize) : 0;
                for (SizeType candidate = start; candidate < position; ++candidate)
                {
                    SizeType length = 0;
                    while (position + length < size
                           && candidate + length < position
                           && data[candidate + length] == data[position + length])
                    {
                        ++length;
                    }
                    if (length > bestLength)
                    {
                        bestLength = length;
                        bestDistance = position - candidate;
                    }
                }
                LzssToken token;
                if (bestLength >= MinMatch)
                {
                    token.IsMatch = true;
                    token.Distance = bestDistance;
                    token.Length = bestLength;
                    position += bestLength;
                }
                else
                {
                    token.IsMatch = false;
                    token.Literal = data[position];
                    ++position;
                }
                tokens.push_back(token);
            }
            return tokens;
        }

        /// <summary>解压 token 序列。</summary>
        /// <param name="tokens">token 列表。</param>
        /// <returns>恢复的字节序列。</returns>
        [[nodiscard]] static std::vector<UInt8> Decompress(const std::vector<LzssToken>& tokens)
        {
            std::vector<UInt8> output;
            for (const LzssToken& token : tokens)
            {
                if (!token.IsMatch)
                {
                    output.push_back(token.Literal);
                    continue;
                }
                if (token.Distance == 0 || token.Distance > output.size())
                {
                    continue;
                }
                for (SizeType k = 0; k < token.Length; ++k)
                {
                    output.push_back(output[output.size() - token.Distance]);
                }
            }
            return output;
        }
        public:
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
            const SizeType inputLength = input.Length();
            while (pos < inputLength)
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
        /// <summary>计算三字节滚动哈希。</summary>
        /// <param name="data">输入数据。</param>
        /// <param name="pos">起始下标。</param>
        /// <returns>哈希桶下标。</returns>
        static UInt32 Hash3(StringView data, SizeType pos) noexcept
        {
            const UInt32 a = static_cast<unsigned char>(data[pos]);
            const UInt32 b = static_cast<unsigned char>(data[pos + 1]);
            const UInt32 c = static_cast<unsigned char>(data[pos + 2]);
            return ((a * 31u + b) * 31u + c) & 4095u;
        }
        /// <summary>把一段字面量按块写出到压缩流。</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="start">起始下标。</param>
        /// <param name="count">字节数。</param>
        /// <param name="output">输出流。</param>
        /// <returns>无返回值。</returns>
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
