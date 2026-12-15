#pragma once

// ============================================================================
//  ASL/IO/Compression/Lz4.h
//  LZ4 块格式（LZ4 block format）压缩与解压
//
//  与 Deflate 的取舍
//  --------------------------------------------------------------------------
//  * Deflate 追求压缩率，解码要建 Huffman 表；
//  * LZ4 追求**速度**：只有 4 字节 hash + 一个 2 字节 offset，解码是一个
//    复制循环，实测比 Deflate 解码快数倍，压缩率通常低 10%~20%；
//  * 两套格式互不兼容，按场景选：日志/缓存/内存快照用 LZ4，归档/传输用 Deflate。
//
//  格式（每个序列）
//  --------------------------------------------------------------------------
//      [token] [literal 长度扩展] [literals...] [offset 2B 小端] [match 长度扩展]
//
//    * token 高 4 位 = literal 长度，低 4 位 = match 长度 - 4（最小匹配 4 字节）；
//    * 某个 4 位字段等于 15 时，后面跟着若干个 0xFF 再加一个 < 0xFF 的字节，
//      累加得到超出部分；
//    * offset 是"从当前位置往回多少字节"的 1..65535；
//    * 最后一个序列只有 token + literals，没有 offset/match。
//
//  合规约束（本实现严格遵守，否则别的解码器会拒绝）
//  --------------------------------------------------------------------------
//  * 最后 5 个字节必须是 literals；
//  * 最后一个 match 必须在输入结束前 12 字节之前开始（MFLIMIT）。
//
//  设计
//  --------------------------------------------------------------------------
//  * 压缩用 16 位 hash 表（65536 项）做贪心匹配，不做惰性匹配与代价模型——
//    这是 LZ4 的设计哲学：用一点压缩率换数倍速度；
//  * 解压对每次长度读取都做边界检查，遇到非法 offset（0 或超过已输出长度）
//    返回 false，绝不越界读；
//  * 解压支持重叠复制（offset < matchLength 时等价于 RLE）；
//  * **解压有可选的输出上限**（maxOutputSize）。match 长度用 255 累加扩展，
//    一个 200KB 的构造流可以合法地解出 50MB 以上；处理不可信数据时必须传上限，
//    否则等于把内存大小交给输入控制；
//  * 不实现 LZ4 frame 格式（magic + 校验 + 块表），那是容器层的事。
//
//  用法
//  --------------------------------------------------------------------------
//      Collections::List<Byte> packed = IO::Compression::Lz4::Compress(data, length);
//      Collections::List<Byte> restored;
//      if (!IO::Compression::Lz4::TryDecompress(packed.Data(), packed.Count(), restored)) { ... }
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"

#include <limits>
#include <utility>
#include <vector>

namespace ASL::IO::Compression
{
    /// <summary>LZ4 块格式编解码。</summary>
    class Lz4 final
    {
    public:
        /// <summary>最小匹配长度。</summary>
        static constexpr SizeType MinimumMatch = 4;
        /// <summary>offset 字段能表达的最大回溯距离。</summary>
        static constexpr SizeType MaximumOffset = 65535;
        /// <summary>最后若干字节必须原样输出，不参与匹配。</summary>
        static constexpr SizeType LastLiterals = 5;
        /// <summary>最后一个 match 必须在这个距离之前开始。</summary>
        static constexpr SizeType MatchFindLimit = 12;

    private:
        /// <summary>hash 表位数（2^16 项）。</summary>
        static constexpr int HashLog = 16;

        /// <summary>读 4 字节小端。</summary>
        /// <param name="data">数据起点。</param>
        /// <returns>32 位值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) |
                   (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>4 字节序列的 hash。</summary>
        /// <param name="sequence">4 字节小端值。</param>
        /// <returns>0 到 65535。</returns>
        [[nodiscard]] static UInt32 Hash(UInt32 sequence) noexcept
        {
            return (sequence * 2654435761u) >> (32 - HashLog);
        }

        /// <summary>写长度扩展字节（value 已是"超出 15 的部分"）。</summary>
        /// <param name="output">输出列表。</param>
        /// <param name="value">超出量。</param>
        static void WriteLength(Collections::List<Byte>& output, SizeType value)
        {
            while (value >= 255)
            {
                output.PushBack(255);
                value -= 255;
            }
            output.PushBack(static_cast<Byte>(value));
        }

        /// <summary>输出一个完整序列（literal 段 + match 段）。</summary>
        /// <param name="output">输出列表。</param>
        /// <param name="literals">literal 起点。</param>
        /// <param name="literalLength">literal 字节数。</param>
        /// <param name="offset">回溯距离。</param>
        /// <param name="matchLength">匹配长度（含最小匹配）。</param>
        static void EmitSequence(Collections::List<Byte>& output, const Byte* literals,
                                 SizeType literalLength, SizeType offset, SizeType matchLength)
        {
            const SizeType matchCode = matchLength - MinimumMatch;
            Byte token = 0;
            if (literalLength >= 15)
            {
                token = static_cast<Byte>(0xF0u);
            }
            else
            {
                token = static_cast<Byte>(literalLength << 4);
            }
            if (matchCode >= 15)
            {
                token = static_cast<Byte>(token | 0x0Fu);
            }
            else
            {
                token = static_cast<Byte>(token | static_cast<Byte>(matchCode));
            }
            output.PushBack(token);

            if (literalLength >= 15)
            {
                WriteLength(output, literalLength - 15);
            }
            for (SizeType index = 0; index < literalLength; ++index)
            {
                output.PushBack(literals[index]);
            }

            output.PushBack(static_cast<Byte>(offset & 0xFFu));
            output.PushBack(static_cast<Byte>((offset >> 8) & 0xFFu));

            if (matchCode >= 15)
            {
                WriteLength(output, matchCode - 15);
            }
        }

    public:
        /// <summary>压缩后长度的上界。</summary>
        /// <param name="length">原始字节数。</param>
        /// <returns>最坏情况下的压缩长度。</returns>
        [[nodiscard]] static SizeType MaxCompressedLength(SizeType length) noexcept
        {
            return length + length / 255 + 16;
        }

        /// <summary>LZ4 块压缩。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>压缩结果（输入为空时为空）。</returns>
        [[nodiscard]] static Collections::List<Byte> Compress(const void* data, SizeType length)
        {
            Collections::List<Byte> output;
            if (data == nullptr || length == 0)
            {
                return output;
            }
            const Byte* bytes = static_cast<const Byte*>(data);
            output.Reserve(MaxCompressedLength(length));

            std::vector<Int32> table(static_cast<SizeType>(1) << HashLog, -1);
            SizeType anchor = 0;
            SizeType position = 0;

            while (position + MatchFindLimit <= length)
            {
                const UInt32 sequence = Read32(bytes + position);
                const UInt32 slot = Hash(sequence);
                const Int32 reference = table[slot];
                table[slot] = static_cast<Int32>(position);

                if (reference >= 0 && position - static_cast<SizeType>(reference) <= MaximumOffset &&
                    Read32(bytes + static_cast<SizeType>(reference)) == sequence)
                {
                    // 扩展匹配，但必须给最后 LastLiterals 个字节留出原样输出
                    const SizeType limit = length - LastLiterals;
                    SizeType matchLength = MinimumMatch;
                    while (position + matchLength < limit &&
                           bytes[static_cast<SizeType>(reference) + matchLength] ==
                               bytes[position + matchLength])
                    {
                        ++matchLength;
                    }
                    EmitSequence(output, bytes + anchor, position - anchor,
                                 position - static_cast<SizeType>(reference), matchLength);
                    position += matchLength;
                    anchor = position;
                    // 匹配末尾附近再填两个 hash，提升后续命中率（LZ4 参考实现的做法）
                    if (position + MatchFindLimit <= length)
                    {
                        if (position >= 2)
                        {
                            const SizeType probe = position - 2;
                            table[Hash(Read32(bytes + probe))] = static_cast<Int32>(probe);
                        }
                    }
                    continue;
                }
                ++position;
            }

            // 尾部 literal 段（可能为空）
            const SizeType tailLength = length - anchor;
            Byte token = 0;
            if (tailLength >= 15)
            {
                token = static_cast<Byte>(0xF0u);
            }
            else
            {
                token = static_cast<Byte>(tailLength << 4);
            }
            output.PushBack(token);
            if (tailLength >= 15)
            {
                WriteLength(output, tailLength - 15);
            }
            for (SizeType index = 0; index < tailLength; ++index)
            {
                output.PushBack(bytes[anchor + index]);
            }
            return output;
        }

        /// <summary>LZ4 块解压，输出追加到 <paramref name="output"/>。</summary>
        /// <param name="data">压缩数据起点。</param>
        /// <param name="length">压缩字节数。</param>
        /// <param name="output">输出列表；失败时不修改。</param>
        /// <param name="maxOutputSize">
        /// 允许的最大解压字节数，0 表示不限制。
        /// **处理不可信输入时务必传入上限**：一个 200KB 的构造流可以合法地解出 50MB 以上
        /// （match 长度用 255 累加扩展），不设上限等于把内存交给对方控制。
        /// </param>
        /// <returns>格式非法或超出上限时 false。</returns>
        [[nodiscard]] static bool Decompress(const void* data, SizeType length,
                                             Collections::List<Byte>& output,
                                             SizeType maxOutputSize = 0)
        {
            if (data == nullptr)
            {
                return length == 0;
            }
            const Byte* bytes = static_cast<const Byte*>(data);
            Collections::List<Byte> restored;

            // 每次追加前检查上限，避免构造流把内存撑爆
            auto wouldExceed = [&restored, maxOutputSize](SizeType additional) noexcept
            {
                if (maxOutputSize == 0)
                {
                    return false;
                }
                if (additional > maxOutputSize)
                {
                    return true;
                }
                return restored.Count() > maxOutputSize - additional;
            };

            SizeType index = 0;
            while (index < length)
            {
                const Byte token = bytes[index];
                ++index;

                SizeType literalLength = static_cast<SizeType>(token >> 4);
                if (literalLength == 15)
                {
                    for (;;)
                    {
                        if (index >= length)
                        {
                            return false;
                        }
                        const Byte extra = bytes[index];
                        ++index;
                        if (literalLength > (std::numeric_limits<SizeType>::max)() - extra)
                        {
                            return false;
                        }
                        literalLength += extra;
                        if (extra != 255)
                        {
                            break;
                        }
                    }
                }
                if (literalLength > length - index)
                {
                    return false;
                }
                if (wouldExceed(literalLength))
                {
                    return false;
                }
                for (SizeType offset = 0; offset < literalLength; ++offset)
                {
                    restored.PushBack(bytes[index + offset]);
                }
                index += literalLength;
                if (index >= length)
                {
                    break;  // 最后一个序列：只有 literals
                }

                if (length - index < 2)
                {
                    return false;
                }
                const SizeType matchOffset =
                    static_cast<SizeType>(bytes[index]) |
                    (static_cast<SizeType>(bytes[index + 1]) << 8);
                index += 2;
                if (matchOffset == 0 || matchOffset > restored.Count())
                {
                    return false;
                }

                SizeType matchLength = static_cast<SizeType>(token & 0x0Fu) + MinimumMatch;
                if ((token & 0x0Fu) == 15)
                {
                    for (;;)
                    {
                        if (index >= length)
                        {
                            return false;
                        }
                        const Byte extra = bytes[index];
                        ++index;
                        if (matchLength > (std::numeric_limits<SizeType>::max)() - extra)
                        {
                            return false;
                        }
                        matchLength += extra;
                        if (extra != 255)
                        {
                            break;
                        }
                    }
                }
                if (wouldExceed(matchLength))
                {
                    return false;
                }
                // 支持重叠复制：每次都用已输出区间的最新内容
                SizeType source = restored.Count() - matchOffset;
                for (SizeType offset = 0; offset < matchLength; ++offset)
                {
                    restored.PushBack(restored[source + offset]);
                }
                // LZ4 block 的最后一个 sequence 必须只有 literals；
                // match 读完即到输入尾部属于截断/非法块。
                if (index >= length)
                {
                    return false;
                }
            }
            output.AddRange(restored);
            return true;
        }

        /// <summary>LZ4 块解压到新列表。</summary>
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
}  // namespace ASL::IO::Compression
