#pragma once

// ============================================================================
//  ASL/IO/Compression/Snappy.h
//  Snappy 压缩
//
//    * Snappy      —— Snappy 块格式（google/snappy format_description.txt）：
//                     varint 原始长度 + literal / copy1 / copy2 / copy4 序列
//    * SnappyFrame —— Snappy 帧格式（framing_format.txt）：
//                     "sNaPpY" 流标识 + 65536 字节分片，每片带掩码 CRC32C
//
//  与 Lz4 / Deflate 同一套约定：
//    * Compress 返回新列表；Decompress 写入调用方列表并在失败时不动它；
//      处理不可信输入时务必传 maxOutputSize。
//  压缩器是格式正确的高性能实现：2^16 项哈希表、4 字节序列匹配、
//  匹配命中后整段跳过；匹配越长后续输出越省，压缩比与官方参考实现
//  同一量级（略低于带 skip 启发式的版本）。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../Hashing/Crc32C.h"

#include <cstring>
#include <utility>
#include <vector>

namespace ASL::IO::Compression
{
    // ========================================================================
    //  Snappy —— 块格式
    // ========================================================================
    /// <summary>类型 <c>Snappy</c>：职责与用法见下列公开成员。</summary>
    class Snappy final
    {
    public:
        /// <summary>最小匹配长度（4 字节序列）。</summary>
        static constexpr SizeType MinimumMatch = 4;
        /// <summary>copy1 的最大偏移（11 位）。</summary>
        static constexpr SizeType Copy1MaxOffset = 2048;
        /// <summary>copy1 的最大长度（4..11）。</summary>
        static constexpr SizeType Copy1MaxMatch = 11;
        /// <summary>copy2 的最大偏移（16 位）。</summary>
        static constexpr SizeType Copy2MaxOffset = 65536;
        /// <summary>单个 copy 操作的最大长度（copy2/4 用 6 位编码 len-1）。</summary>
        static constexpr SizeType CopyMaxMatch = 64;

    private:
        /// <summary>hash 表位数（2^16 项）。</summary>
        static constexpr int HashLog = 16;
        /// <summary>hash 表项数。</summary>
        static constexpr SizeType HashSize = static_cast<SizeType>(1) << HashLog;

        /// <summary>读 4 字节小端。</summary>
        /// <param name="data">数据起点。</param>
        /// <returns>32 位值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* data) noexcept
        {
            UInt32 value = 0;
            std::memcpy(&value, data, 4);
            return value;
        }

        /// <summary>4 字节序列的 hash（Snappy 常数 0x1e35a7bd）。</summary>
        /// <param name="sequence">4 字节小端值。</param>
        /// <returns>0 到 2^HashLog-1。</returns>
        [[nodiscard]] static UInt32 Hash(UInt32 sequence) noexcept
        {
            return (sequence * 0x1E35A7BDu) >> (32 - HashLog);
        }

        /// <summary>写 Snappy varint（每字节 7 位，最高位是继续位）。</summary>
        /// <param name="output">输出列表。</param>
        /// <param name="value">待写值（0 .. 2^32-1）。</param>
        static void WriteVarint(Collections::List<Byte>& output, UInt32 value)
        {
            while (value >= 0x80u)
            {
                output.PushBack(static_cast<Byte>((value & 0x7Fu) | 0x80u));
                value >>= 7;
            }
            output.PushBack(static_cast<Byte>(value));
        }

        /// <summary>读 Snappy varint；越界返回 false。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据总长。</param>
        /// <param name="position">读入位置；成功后前移。</param>
        /// <param name="value">输出值。</param>
        /// <returns>是否成功（最多 5 字节且不越界）。</returns>
        [[nodiscard]] static bool TryReadVarint(const Byte* data, SizeType length,
                                                SizeType& position, UInt32& value) noexcept
        {
            UInt32 result = 0;
            int shift = 0;
            while (position < length)
            {
                const Byte current = data[position++];
                result |= static_cast<UInt32>(current & 0x7Fu) << shift;
                if ((current & 0x80u) == 0u)
                {
                    value = result;
                    return true;
                }
                shift += 7;
                if (shift > 28)
                {
                    return false;   // varint 最多 5 字节
                }
            }
            return false;   // 数据在 varint 中途结束
        }

        /// <summary>输出一个 literal 段（tag 长度上限 60，超出走扩展长度字节）。</summary>
        /// <param name="output">输出列表。</param>
        /// <param name="literals">literal 起点。</param>
        /// <param name="literalLength">literal 字节数（>0）。</param>
        static void EmitLiteral(Collections::List<Byte>& output, const Byte* literals,
                                SizeType literalLength)
        {
            // tag = (type=00) | (长度字段 << 2)
            if (literalLength <= 60)
            {
                output.PushBack(static_cast<Byte>((literalLength - 1) << 2));
            }
            else if (literalLength <= 256)
            {
                output.PushBack(static_cast<Byte>(60u << 2));
                output.PushBack(static_cast<Byte>(literalLength - 1));
            }
            else if (literalLength <= 65536)
            {
                output.PushBack(static_cast<Byte>(61u << 2));
                const UInt32 value = static_cast<UInt32>(literalLength - 1);
                output.PushBack(static_cast<Byte>(value & 0xFFu));
                output.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
            }
            else if (literalLength <= 0x1000000u)
            {
                output.PushBack(static_cast<Byte>(62u << 2));
                const UInt32 value = static_cast<UInt32>(literalLength - 1);
                output.PushBack(static_cast<Byte>(value & 0xFFu));
                output.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
                output.PushBack(static_cast<Byte>((value >> 16) & 0xFFu));
            }
            else
            {
                output.PushBack(static_cast<Byte>(63u << 2));
                const UInt32 value = static_cast<UInt32>(literalLength - 1);
                output.PushBack(static_cast<Byte>(value & 0xFFu));
                output.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
                output.PushBack(static_cast<Byte>((value >> 16) & 0xFFu));
                output.PushBack(static_cast<Byte>((value >> 24) & 0xFFu));
            }
            for (SizeType index = 0; index < literalLength; ++index)
            {
                output.PushBack(literals[index]);
            }
        }

        /// <summary>输出一个单条 copy（长度 1..64，按 offset 选 copy1/copy2/copy4）。</summary>
        /// <param name="output">输出列表。</param>
        /// <param name="offset">回溯距离（>=1）。</param>
        /// <param name="matchLength">匹配长度（1..64；>=4 才能用 copy1）。</param>
        static void EmitCopyOne(Collections::List<Byte>& output, SizeType offset,
                                SizeType matchLength)
        {
            if (matchLength >= MinimumMatch && matchLength <= Copy1MaxMatch &&
                offset < Copy1MaxOffset)
            {
                // copy1：tag 01 | (len-4)<<2 | (offset 高 3 位)<<5，再跟 1 字节低位
                const Byte tag = static_cast<Byte>(0x01u |
                                                   ((matchLength - MinimumMatch) << 2) |
                                                   ((offset >> 8) << 5));
                output.PushBack(tag);
                output.PushBack(static_cast<Byte>(offset & 0xFFu));
                return;
            }
            if (offset < Copy2MaxOffset)
            {
                // copy2：tag 10 | (len-1)<<2，再跟 2 字节小端 offset
                const Byte tag = static_cast<Byte>(0x02u | ((matchLength - 1) << 2));
                output.PushBack(tag);
                output.PushBack(static_cast<Byte>(offset & 0xFFu));
                output.PushBack(static_cast<Byte>((offset >> 8) & 0xFFu));
                return;
            }
            // copy4：tag 11 | (len-1)<<2，再跟 4 字节小端 offset
            const Byte tag = static_cast<Byte>(0x03u | ((matchLength - 1) << 2));
            output.PushBack(tag);
            output.PushBack(static_cast<Byte>(offset & 0xFFu));
            output.PushBack(static_cast<Byte>((offset >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>((offset >> 16) & 0xFFu));
            output.PushBack(static_cast<Byte>((offset >> 24) & 0xFFu));
        }

        /// <summary>输出一条任意长度 copy（按 64 切片）。</summary>
        /// <param name="output">输出列表。</param>
        /// <param name="offset">回溯距离（>=1）。</param>
        /// <param name="matchLength">匹配总长（>=4）。</param>
        static void EmitCopy(Collections::List<Byte>& output, SizeType offset,
                             SizeType matchLength)
        {
            // 先把超过 64 的部分按 64/60 切掉，剩余落入 4..12 的 copy1 友好区间
            while (matchLength > CopyMaxMatch)
            {
                EmitCopyOne(output, offset, CopyMaxMatch);
                matchLength -= CopyMaxMatch;
            }
            if (matchLength > 60)
            {
                EmitCopyOne(output, offset, 60);
                matchLength -= 60;
            }
            EmitCopyOne(output, offset, matchLength);
        }

    public:
        /// <summary>压缩长度上限（官方公式：32 + n + n/6）。</summary>
        /// <param name="length">原始字节数。</param>
        /// <returns>压缩输出的保证上限。</returns>
        [[nodiscard]] static SizeType MaxCompressedLength(SizeType length) noexcept
        {
            return 32u + length + length / 6u + 1u;
        }

        /// <summary>读取块头的 varint 原始长度。</summary>
        /// <param name="data">压缩数据起点。</param>
        /// <param name="length">压缩字节数。</param>
        /// <param name="uncompressedLength">输出原始长度。</param>
        /// <returns>头部是否完整合法。</returns>
        [[nodiscard]] static bool TryGetUncompressedLength(const void* data, SizeType length,
                                                           SizeType& uncompressedLength) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            SizeType position = 0;
            UInt32 value = 0;
            if (!TryReadVarint(bytes, length, position, value))
            {
                return false;
            }
            uncompressedLength = value;
            return true;
        }

        /// <summary>压缩（Snappy 块格式）。</summary>
        /// <param name="data">原始数据起点（可为 nullptr，此时 length 必须为 0）。</param>
        /// <param name="length">原始字节数。</param>
        /// <returns>压缩后的字节序列。</returns>
        [[nodiscard]] static Collections::List<Byte> Compress(const void* data, SizeType length)
        {
            const Byte* input = static_cast<const Byte*>(data);
            Collections::List<Byte> output;
            output.Reserve(length / 2u + 64u);

            // 块头：原始长度 varint
            WriteVarint(output, static_cast<UInt32>(length));
            if (length == 0)
            {
                return output;
            }

            std::vector<UInt32> table(HashSize, 0u);
            SizeType position = 0;
            SizeType nextEmit = 0;
            // limit 是「还能放下完整 4 字节匹配」的第一个不可达位置；
            // length &lt; 4 时必须直接为 0，无符号减法会下溢成巨大值并导致
            // 循环进入后 Read32 越界读（ASAN 在 1 字节输入上可稳定复现）。
            const SizeType limit = (length >= MinimumMatch)
                                       ? (length - MinimumMatch + 1u)
                                       : 0u;
            // 官方 skip 启发式：连续失配时逐步加大查找间距（miss 越多跳得越远），
            // 命中后重置为 32（间距恢复 1）。压缩比略降、不可压数据速度倍增。
            UInt32 skip = 32;

            while (position < limit)
            {
                const UInt32 sequence = Read32(input + position);
                const UInt32 hash = Hash(sequence);
                const UInt32 entry = table[hash];
                table[hash] = static_cast<UInt32>(position) + 1u;

                // 候选必须在本块内且 4 字节相等；偏移限制在 64KB 内（copy2 覆盖）
                if (entry != 0u)
                {
                    const SizeType candidate = static_cast<SizeType>(entry) - 1u;
                    if (candidate < position && position - candidate < Copy2MaxOffset &&
                        Read32(input + candidate) == sequence)
                    {
                        // 向后扩展匹配长度（允许重叠：解压按字节复制）
                        SizeType matchLength = MinimumMatch;
                        while (position + matchLength < length &&
                               input[candidate + matchLength] == input[position + matchLength])
                        {
                            ++matchLength;
                        }
                        if (position > nextEmit)
                        {
                            EmitLiteral(output, input + nextEmit, position - nextEmit);
                        }
                        EmitCopy(output, position - candidate, matchLength);
                        position += matchLength;
                        nextEmit = position;
                        skip = 32;   // 命中重置查找密度
                        continue;
                    }
                }
                // 未命中：按 skip 启发式前进（1..∞ 渐增），避免不可压数据的逐字节哈希
                const UInt32 advance = skip >> 5;
                position += (advance != 0u) ? advance : 1u;
                ++skip;
            }
            // 尾部 literal（匹配恰好到末尾时长度为 0，不输出）
            if (length > nextEmit)
            {
                EmitLiteral(output, input + nextEmit, length - nextEmit);
            }
            return output;
        }

        /// <summary>解压（Snappy 块格式）。</summary>
        /// <param name="data">压缩数据起点。</param>
        /// <param name="length">压缩字节数。</param>
        /// <param name="output">输出列表；失败时不修改。</param>
        /// <param name="maxOutputSize">允许的最大解压字节数，0 表示不限制。</param>
        /// <returns>格式非法或超出上限时 false。</returns>
        [[nodiscard]] static bool Decompress(const void* data, SizeType length,
                                             Collections::List<Byte>& output,
                                             SizeType maxOutputSize = 0)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            SizeType position = 0;
            UInt32 uncompressedLength = 0;
            if (!TryReadVarint(bytes, length, position, uncompressedLength))
            {
                return false;
            }
            const SizeType target = uncompressedLength;
            if (maxOutputSize != 0 && target > maxOutputSize)
            {
                return false;
            }

            Collections::List<Byte> restored;
            restored.Resize(target);
            SizeType written = 0;

            while (position < length && written < target)
            {
                const Byte tag = bytes[position++];
                switch (tag & 0x03u)
                {
                case 0x00u:
                {
                    // literal：低 6 位是长度字段（存的是 len-1；>=60 表示后面跟扩展字节）
                    const SizeType lengthField = tag >> 2;
                    SizeType literalLength = lengthField + 1;
                    if (lengthField >= 60)
                    {
                        const SizeType extraBytes = lengthField - 59u;   // 60..63 → 1..4 字节
                        if (extraBytes > 4 || position + extraBytes > length)
                        {
                            return false;
                        }
                        SizeType value = 0;
                        for (SizeType index = 0; index < extraBytes; ++index)
                        {
                            value |= static_cast<SizeType>(bytes[position++]) << (8 * index);
                        }
                        literalLength = value + 1;
                    }
                    if (literalLength > target - written || position + literalLength > length)
                    {
                        return false;
                    }
                    std::memcpy(restored.Data() + written, bytes + position, literalLength);
                    position += literalLength;
                    written += literalLength;
                    break;
                }
                case 0x01u:
                {
                    // copy1：3 位长度 + 3 位 offset 高位 + 1 字节 offset 低位
                    if (position >= length)
                    {
                        return false;
                    }
                    const SizeType matchLength = ((tag >> 2) & 0x07u) + 4u;
                    const SizeType offset = ((static_cast<SizeType>(tag) >> 5) << 8) | bytes[position++];
                    if (offset == 0 || offset > written || matchLength > target - written)
                    {
                        return false;
                    }
                    Byte* destination = restored.Data() + written;
                    const Byte* source = destination - offset;
                    for (SizeType index = 0; index < matchLength; ++index)
                    {
                        destination[index] = source[index];   // 按字节复制以支持重叠
                    }
                    written += matchLength;
                    break;
                }
                case 0x02u:
                {
                    // copy2：6 位长度 + 2 字节小端 offset
                    if (position + 2 > length)
                    {
                        return false;
                    }
                    const SizeType matchLength = (tag >> 2) + 1u;
                    const SizeType offset = static_cast<SizeType>(bytes[position]) |
                                            (static_cast<SizeType>(bytes[position + 1]) << 8);
                    position += 2;
                    if (offset == 0 || offset > written || matchLength > target - written)
                    {
                        return false;
                    }
                    Byte* destination = restored.Data() + written;
                    const Byte* source = destination - offset;
                    for (SizeType index = 0; index < matchLength; ++index)
                    {
                        destination[index] = source[index];
                    }
                    written += matchLength;
                    break;
                }
                case 0x03u:
                default:
                {
                    // copy4：6 位长度 + 4 字节小端 offset
                    if (position + 4 > length)
                    {
                        return false;
                    }
                    const SizeType matchLength = (tag >> 2) + 1u;
                    SizeType offset = 0;
                    for (int index = 0; index < 4; ++index)
                    {
                        offset |= static_cast<SizeType>(bytes[position + index]) << (8 * index);
                    }
                    position += 4;
                    if (offset == 0 || offset > written || matchLength > target - written)
                    {
                        return false;
                    }
                    Byte* destination = restored.Data() + written;
                    const Byte* source = destination - offset;
                    for (SizeType index = 0; index < matchLength; ++index)
                    {
                        destination[index] = source[index];
                    }
                    written += matchLength;
                    break;
                }
                }
            }

            // 必须恰好写满目标长度且输入恰好耗尽
            if (written != target || position != length)
            {
                return false;
            }
            output = std::move(restored);
            return true;
        }

        /// <summary>解压到新列表。</summary>
        /// <param name="data">压缩数据起点。</param>
        /// <param name="length">压缩字节数。</param>
        /// <param name="restored">输出；失败时不修改。</param>
        /// <param name="maxOutputSize">允许的最大解压字节数，0 表示不限制。</param>
        /// <returns>格式非法或超出上限时 false。</returns>
        [[nodiscard]] static bool TryDecompress(const void* data, SizeType length,
                                                Collections::List<Byte>& restored,
                                                SizeType maxOutputSize = 0)
        {
            Collections::List<Byte> result;
            if (!Decompress(data, length, result, maxOutputSize))
            {
                return false;
            }
            restored = std::move(result);
            return true;
        }
    };

    // ========================================================================
    //  SnappyFrame —— 帧格式（framing_format.txt）
    // ========================================================================
    /// <summary>类型 <c>SnappyFrame</c>：职责与用法见下列公开成员。</summary>
    class SnappyFrame final
    {
    public:
        /// <summary>每帧压缩的最大原始字节数（帧格式推荐值）。</summary>
        static constexpr SizeType ChunkSize = 65536;
        /// <summary>帧头魔数 "sNaPpY" 的 chunk 类型。</summary>
        static constexpr Byte StreamIdentifierType = 0xFFu;
        /// <summary>压缩数据 chunk 类型。</summary>
        static constexpr Byte CompressedDataType = 0x00u;
        /// <summary>未压缩数据 chunk 类型。</summary>
        static constexpr Byte UncompressedDataType = 0x01u;
        /// <summary>填充 chunk 类型。</summary>
        static constexpr Byte PaddingType = 0xFEu;

    private:
        /// <summary>CRC32C 的掩码变换：((crc &gt;&gt; 15) | (crc &lt;&lt; 17)) + 0xa282ead8。</summary>
        /// <param name="crc">原始 CRC32C。</param>
        /// <returns>掩码后的校验值。</returns>
        [[nodiscard]] static UInt32 MaskCrc(UInt32 crc) noexcept
        {
            return ((crc >> 15) | (crc << 17)) + 0xA282EAD8u;
        }

        /// <summary>写 3 字节小端长度（帧格式 chunk 头）。</summary>
        /// <param name="output">输出列表。</param>
        /// <param name="value">chunk 数据长度（&lt; 2^24）。</param>
        static void WriteChunkLength(Collections::List<Byte>& output, SizeType value)
        {
            output.PushBack(static_cast<Byte>(value & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFFu));
        }

    public:
        /// <summary>压缩为帧格式流。</summary>
        /// <param name="data">原始数据起点。</param>
        /// <param name="length">原始字节数。</param>
        /// <returns>帧格式字节序列（含流标识帧）。</returns>
        [[nodiscard]] static Collections::List<Byte> Compress(const void* data, SizeType length)
        {
            const Byte* input = static_cast<const Byte*>(data);
            Collections::List<Byte> output;

            // 流标识帧：chunk type 0xFF，长度 6，内容 "sNaPpY"
            output.PushBack(StreamIdentifierType);
            WriteChunkLength(output, 6);
            output.PushBack('s');
            output.PushBack('N');
            output.PushBack('a');
            output.PushBack('P');
            output.PushBack('p');
            output.PushBack('Y');

            SizeType offset = 0;
            while (offset < length)
            {
                const SizeType chunkLength = (length - offset < ChunkSize)
                                                 ? (length - offset)
                                                 : ChunkSize;
                const Collections::List<Byte> compressed =
                    Snappy::Compress(input + offset, chunkLength);
                const UInt32 crc =
                    MaskCrc(Hashing::Crc32C::Hash(input + offset, chunkLength));

                output.PushBack(CompressedDataType);
                WriteChunkLength(output, 4 + compressed.Count());
                output.PushBack(static_cast<Byte>(crc & 0xFFu));
                output.PushBack(static_cast<Byte>((crc >> 8) & 0xFFu));
                output.PushBack(static_cast<Byte>((crc >> 16) & 0xFFu));
                output.PushBack(static_cast<Byte>((crc >> 24) & 0xFFu));
                for (SizeType index = 0; index < compressed.Count(); ++index)
                {
                    output.PushBack(compressed[index]);
                }
                offset += chunkLength;
            }
            return output;
        }

        /// <summary>解压帧格式流。</summary>
        /// <param name="data">帧流起点。</param>
        /// <param name="length">帧流字节数。</param>
        /// <param name="output">输出列表；失败时不修改。</param>
        /// <param name="maxOutputSize">允许的最大解压总字节数，0 表示不限制。</param>
        /// <returns>格式非法、CRC 不符或超出上限时 false。</returns>
        [[nodiscard]] static bool Decompress(const void* data, SizeType length,
                                             Collections::List<Byte>& output,
                                             SizeType maxOutputSize = 0)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            Collections::List<Byte> restored;
            bool sawStreamIdentifier = false;
            SizeType position = 0;

            while (position < length)
            {
                if (position + 4 > length)
                {
                    return false;
                }
                const Byte chunkType = bytes[position];
                const SizeType chunkLength = static_cast<SizeType>(bytes[position + 1]) |
                                             (static_cast<SizeType>(bytes[position + 2]) << 8) |
                                             (static_cast<SizeType>(bytes[position + 3]) << 16);
                position += 4;
                if (position + chunkLength > length)
                {
                    return false;
                }
                const Byte* chunkData = bytes + position;
                position += chunkLength;

                if (chunkType == StreamIdentifierType)
                {
                    if (chunkLength != 6 || std::memcmp(chunkData, "sNaPpY", 6) != 0)
                    {
                        return false;
                    }
                    sawStreamIdentifier = true;
                    continue;
                }
                if (chunkType == PaddingType)
                {
                    continue;   // 0xFE 填充 chunk：规范明确不解释其内容
                }
                if (chunkType >= 0x80u && chunkType <= 0xFDu)
                {
                    continue;   // 0x80..0xFD 保留「可跳过」chunk：必须跳过并继续
                }
                if (chunkType >= 0x02u && chunkType <= 0x7Fu)
                {
                    // 0x02..0x7F 保留「不可跳过」chunk：解码器必须立即报错，
                    // 不能当作填充忽略（framing_format.txt 4.5 / 4.6 正好相反）。
                    return false;
                }
                if (chunkType == CompressedDataType || chunkType == UncompressedDataType)
                {
                    if (chunkLength < 4)
                    {
                        return false;
                    }
                    const UInt32 expectedCrc = static_cast<UInt32>(chunkData[0]) |
                                               (static_cast<UInt32>(chunkData[1]) << 8) |
                                               (static_cast<UInt32>(chunkData[2]) << 16) |
                                               (static_cast<UInt32>(chunkData[3]) << 24);
                    if (maxOutputSize != 0 &&
                        restored.Count() + (chunkLength - 4) > maxOutputSize)
                    {
                        return false;
                    }
                    if (chunkType == UncompressedDataType)
                    {
                        const UInt32 crc = MaskCrc(
                            Hashing::Crc32C::Hash(chunkData + 4, chunkLength - 4));
                        if (crc != expectedCrc)
                        {
                            return false;
                        }
                        for (SizeType index = 4; index < chunkLength; ++index)
                        {
                            restored.PushBack(chunkData[index]);
                        }
                    }
                    else
                    {
                        Collections::List<Byte> chunkOutput;
                        if (!Snappy::Decompress(chunkData + 4, chunkLength - 4,
                                                chunkOutput, maxOutputSize == 0
                                                                ? SizeType(0)
                                                                : maxOutputSize - restored.Count()))
                        {
                            return false;
                        }
                        const UInt32 crc = MaskCrc(
                            Hashing::Crc32C::Hash(chunkOutput.Data(), chunkOutput.Count()));
                        if (crc != expectedCrc)
                        {
                            return false;
                        }
                        for (SizeType index = 0; index < chunkOutput.Count(); ++index)
                        {
                            restored.PushBack(chunkOutput[index]);
                        }
                    }
                    continue;
                }
                // 0x00/0x01/0x02..0x7F/0x80..0xFD/0xFE/0xFF 均已在上面分流，
                // 此处仅作防御性兜底。
                return false;
            }

            if (!sawStreamIdentifier)
            {
                return false;
            }
            output = std::move(restored);
            return true;
        }

        /// <summary>解压帧格式流到新列表。</summary>
        /// <param name="data">帧流起点。</param>
        /// <param name="length">帧流字节数。</param>
        /// <param name="restored">输出；失败时不修改。</param>
        /// <param name="maxOutputSize">允许的最大解压总字节数，0 表示不限制。</param>
        /// <returns>格式非法、CRC 不符或超出上限时 false。</returns>
        [[nodiscard]] static bool TryDecompress(const void* data, SizeType length,
                                                Collections::List<Byte>& restored,
                                                SizeType maxOutputSize = 0)
        {
            Collections::List<Byte> result;
            if (!Decompress(data, length, result, maxOutputSize))
            {
                return false;
            }
            restored = std::move(result);
            return true;
        }
    };
}  // namespace ASL::IO::Compression
