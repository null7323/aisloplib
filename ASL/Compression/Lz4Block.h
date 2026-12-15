#pragma once

// ============================================================================
//  ASL/Compression/Lz4Block.h
//  LZ4 块格式编解码器：4 字节最小匹配、16 位偏移、贪心哈希链
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Deflate 的匹配搜索 + Huffman 适合“压缩率优先”的持久化数据，但游戏资源、
//  网络帧、缓存块更常见的要求是“解压极快、压缩比够用”。LZ4 块格式用一个
//  哈希表做一次贪心匹配，解压只需顺序拷贝，是这类场景的事实标准。本模块实现
//  标准块格式（token / literal runs / 2 字节 offset / 255 扩展长度），可用
//  官方 lz4 工具或独立 Python 实现对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 最小匹配 4 字节；offset 是 1..65535 的回溯距离；
//  * 每条序列：token（高 4 位 literal 长度、低 4 位 matchLength-4），长度达到
//    15 时后跟 255 累加字节；
//  * 编码贪心：读 4 字节做乘法哈希，命中即向后延伸，不插入匹配内部的哈希项
//    （速度优先，压缩率略低于官方实现）；
//  * 解码严格校验 literal/offset/match 不越界，并允许重叠拷贝（offset 小于
//    matchLength 时逐字节复制，等价于 LZ4 的语义）。
//
//  边界
//  --------------------------------------------------------------------------
//  * 空输入压缩为 0 字节，Decompress(空, 0) 成功；
//  * 解码需要原始长度 originalSize；输出超过该长度或最终不足都返回 false；
//  * 只处理单块，不实现 LZ4 frame（魔数、校验和、块索引）。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Compression
{
    /// <summary>LZ4 块编解码器。</summary>
    class Lz4Block final
    {
    private:
        /// <summary>哈希表大小（2^14）。</summary>
        static constexpr SizeType HashBits = 14;
        /// <summary>哈希表掩码。</summary>
        static constexpr SizeType HashSize = 1u << HashBits;
        /// <summary>无效位置。</summary>
        static constexpr SizeType Invalid = static_cast<SizeType>(-1);

        /// <summary>读 4 字节小端（调用方保证边界）。</summary>
        static UInt32 Read32(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0])
                | (static_cast<UInt32>(data[1]) << 8)
                | (static_cast<UInt32>(data[2]) << 16)
                | (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>4 字节序列哈希。</summary>
        static SizeType Hash(UInt32 sequence) noexcept
        {
            return static_cast<SizeType>((sequence * 2654435761u) >> (32 - HashBits));
        }

        /// <summary>写扩展长度（已扣掉 15）。</summary>
        static void WriteExtendedLength(std::vector<UInt8>& output, SizeType value)
        {
            while (value >= 255)
            {
                output.push_back(255);
                value -= 255;
            }
            output.push_back(static_cast<UInt8>(value));
        }

        /// <summary>输出一条序列。</summary>
        static void EmitSequence(std::vector<UInt8>& output, const UInt8* data,
                                 SizeType literalStart, SizeType literalLength,
                                 SizeType offset, SizeType matchLength)
        {
            const UInt8 literalNibble = static_cast<UInt8>(
                (literalLength < 15) ? literalLength : 15);
            const SizeType encodedMatch = (matchLength == 0) ? 0 : (matchLength - 4);
            const UInt8 matchNibble = static_cast<UInt8>(
                (encodedMatch < 15) ? encodedMatch : 15);
            output.push_back(static_cast<UInt8>((literalNibble << 4) | matchNibble));
            if (literalNibble == 15) { WriteExtendedLength(output, literalLength - 15); }
            for (SizeType i = 0; i < literalLength; ++i)
            {
                output.push_back(data[literalStart + i]);
            }
            if (matchLength == 0) { return; }
            output.push_back(static_cast<UInt8>(offset & 0xFFu));
            output.push_back(static_cast<UInt8>((offset >> 8) & 0xFFu));
            if (matchNibble == 15)
            {
                WriteExtendedLength(output, encodedMatch - 15);
            }
        }

    public:
        /// <summary>构造 <c>Lz4Block</c>：按参数初始化实例。</summary>
        Lz4Block() = delete;

        /// <summary>压缩一个块。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="size">字节数。</param>
        /// <returns>LZ4 块；空输入返回空。</returns>
        [[nodiscard]] static std::vector<UInt8> Compress(const UInt8* data, SizeType size)
        {
            std::vector<UInt8> output;
            if (data == nullptr || size == 0) { return output; }
            output.reserve(size + size / 255 + 16);

            SizeType table[HashSize];
            for (SizeType i = 0; i < HashSize; ++i) { table[i] = Invalid; }

            SizeType anchor = 0;
            SizeType cursor = 0;
            while (cursor + 4 <= size)
            {
                const UInt32 sequence = Read32(data + cursor);
                const SizeType slot = Hash(sequence);
                const SizeType reference = table[slot];
                table[slot] = cursor;
                if (reference == Invalid || cursor - reference > 65535
                    || Read32(data + reference) != sequence)
                {
                    ++cursor;
                    continue;
                }

                SizeType matchLength = 4;
                while (cursor + matchLength < size
                       && data[reference + matchLength] == data[cursor + matchLength])
                {
                    ++matchLength;
                }
                EmitSequence(output, data, anchor, cursor - anchor,
                             cursor - reference, matchLength);
                cursor += matchLength;
                anchor = cursor;
            }
            EmitSequence(output, data, anchor, size - anchor, 0, 0);
            return output;
        }

        /// <summary>解压一个块。</summary>
        /// <param name="data">LZ4 块。</param>
        /// <param name="size">块字节数。</param>
        /// <param name="originalSize">原始字节数。</param>
        /// <param name="output">输出（会清空并调整内容）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Decompress(const UInt8* data, SizeType size,
                                             SizeType originalSize,
                                             std::vector<UInt8>& output)
        {
            output.clear();
            if (originalSize == 0) { return size == 0; }
            if (data == nullptr || size == 0) { return false; }
            output.reserve(originalSize);

            SizeType cursor = 0;
            while (cursor < size)
            {
                const UInt8 token = data[cursor++];
                SizeType literalLength = token >> 4;
                if (literalLength == 15)
                {
                    UInt32 extra = 0;
                    do
                    {
                        if (cursor >= size) { return false; }
                        extra = data[cursor++];
                        literalLength += extra;
                    } while (extra == 255);
                }
                if (cursor + literalLength > size
                    || output.size() + literalLength > originalSize)
                {
                    return false;
                }
                for (SizeType i = 0; i < literalLength; ++i)
                {
                    output.push_back(data[cursor + i]);
                }
                cursor += literalLength;

                if (cursor == size)
                {
                    break;   // 最后一条序列只有 literal
                }
                if (cursor + 2 > size) { return false; }
                const SizeType offset = static_cast<SizeType>(data[cursor])
                    | (static_cast<SizeType>(data[cursor + 1]) << 8);
                cursor += 2;
                if (offset == 0 || offset > output.size()) { return false; }

                SizeType matchLength = token & 0x0Fu;
                if (matchLength == 15)
                {
                    UInt32 extra = 0;
                    do
                    {
                        if (cursor >= size) { return false; }
                        extra = data[cursor++];
                        matchLength += extra;
                    } while (extra == 255);
                }
                matchLength += 4;
                if (output.size() + matchLength > originalSize) { return false; }
                const SizeType source = output.size() - offset;
                for (SizeType i = 0; i < matchLength; ++i)
                {
                    output.push_back(output[source + i]);
                }
            }
            return output.size() == originalSize;
        }
    };
}  // namespace ASL::Compression
