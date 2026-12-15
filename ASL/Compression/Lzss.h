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
    };
}  // namespace ASL::Compression
