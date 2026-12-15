#pragma once

// ============================================================================
//  ASL/Compression/GZip.h
//  gzip 容器（RFC 1952）—— 在 Deflate 之上补齐头部、校验与多成员拼接
//
//  与 IO::Compression::GZip 的关系
//  --------------------------------------------------------------------------
//  IO 下的 GZip 面向"文件/流"场景（带 CompressFile、GZipStream），本文件面向
//  "内存缓冲"场景并直接复用 ASL::Compression::Deflate 的动态 Huffman 编码器，
//  两者不共享实现但共享同一份 DEFLATE 编解码逻辑，因此不会出现"一边修好、
//  另一边还是老 bug"的分叉。
//
//  RFC 1952 里最容易出错的四处
//  --------------------------------------------------------------------------
//  1. 尾部两个字段都是**小端**：CRC32 在前、ISIZE（原始长度 mod 2^32）在后，
//     与 zlib 容器的大端 Adler-32 恰好相反。抄错端序的产物用 gunzip 解会报
//     "invalid compressed data--crc error"，而不是"格式错误"，很容易误判成压缩
//     算法有问题。
//  2. FHCRC 校验的是**头部字节的 CRC32 低 16 位**，不是 CRC16，也不包含 FHCRC
//     字段自身。写这一段时若把 CRC32 的初值/终值异或当成普通 CRC16 用，得到的
//     值与规范差 0xFFFF。
//  3. FLG 的高 3 位（0xE0）是保留位，必须为 0；解压端遇到非零应当拒绝而不是
//     忽略——将来标准若启用它们，语义会完全不同。
//  4. gzip **允许**把多个成员首尾相接（cat a.gz b.gz 仍然合法），ISIZE/CRC 是
//     每个成员各自的。只解第一个成员会静默丢掉后面的数据，因此这里默认解完
//     全部成员，并在遇到非 gzip 魔数的尾部时明确报错。
//
//  失败语义
//  --------------------------------------------------------------------------
//  与 Deflate 一致：不抛异常，失败返回 false 并把原因写入 String&amp; error；
//  校验不一致时输出容器被清空，不把"解出来但不可信"的数据交给调用方。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Deflate.h"
#include "DeflateStream.h"

namespace ASL::Compression
{
    /// <summary>gzip 成员头部的解析结果。</summary>
    /// <remarks>
    /// 只保留对调用方有意义的字段：MTIME 按 RFC 是 Unix 时间戳（0 表示"未提供"），
    /// XFL 是给解压器的性能提示（2 = 最大压缩、4 = 最快），OS 是生成该文件的
    /// 操作系统编号（本实现写 255 = 未知，避免伪造平台信息）。
    /// </remarks>
    struct GZipHeader final
    {
        /// <summary>原始 FLG 字节。</summary>
        UInt8 Flags = 0;
        /// <summary>MTIME：Unix 时间戳，0 表示未提供。</summary>
        UInt32 ModifiedTime = 0;
        /// <summary>XFL：压缩等级提示。</summary>
        UInt8 ExtraFlags = 0;
        /// <summary>OS：生成平台编号（0 = FAT，3 = Unix，255 = 未知）。</summary>
        UInt8 OperatingSystem = 255;
        /// <summary>FNAME 字段内容（不含结尾的 0）；未提供时为空串。</summary>
        String FileName;
        /// <summary>FCOMMENT 字段内容（不含结尾的 0）；未提供时为空串。</summary>
        String Comment;
        /// <summary>是否存在 FEXTRA 字段（本实现跳过其内容，只记录有无）。</summary>
        bool HasExtra = false;
        /// <summary>是否存在 FHCRC 字段。</summary>
        bool HasHeaderCrc = false;
    };

    // ========================================================================
    //  GZip
    // ========================================================================
    /// <summary>gzip 容器的压缩与解压。</summary>
    /// <remarks>
    /// 全部为静态函数，不持有状态。压缩产物包含 10 字节固定头（无文件名/注释时）、
    /// DEFLATE 数据、8 字节尾部；解压端支持 FEXTRA/FNAME/FCOMMENT/FHCRC 与多成员。
    /// </remarks>
    class GZip final
    {
    public:
        /// <summary>禁用实例化。</summary>
        GZip() = delete;

        /// <summary>压缩为单成员 gzip 流（无文件名、无注释）。</summary>
        /// <param name="input">输入数据；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器；成功时被覆写。</param>
        /// <param name="level">DEFLATE 压缩等级，同时决定 XFL 提示位。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>压缩成功返回 true。</returns>
        static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                             DeflateLevel level, String& error)
        {
            return CompressNamed(input, size, nullptr, nullptr, 0, out, level, error);
        }

        /// <summary>压缩为单成员 gzip 流，使用默认压缩等级。</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器；成功时被覆写。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>压缩成功返回 true。</returns>
        static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                             String& error)
        {
            return CompressNamed(input, size, nullptr, nullptr, 0, out, DeflateLevel::Default, error);
        }

        /// <summary>追加一个 gzip 成员头（不含 DEFLATE 数据与尾部）。</summary>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="fileName">FNAME 内容，nullptr 或空串表示不写。</param>
        /// <param name="comment">FCOMMENT 内容，nullptr 或空串表示不写。</param>
        /// <param name="modifiedTime">MTIME 时间戳，0 表示未提供。</param>
        /// <param name="level">压缩等级，决定 XFL 提示位。</param>
        /// <remarks>
        /// 单独暴露是为了让流式编码器（<c>GZipEncoder</c>）复用同一套头部规则：
        /// 两处各写一份的话，FLG 位与 XFL 的取值迟早会分叉，产物在 gunzip 里表现
        /// 出"同一份库的两个入口不一致"的怪现象。
        /// </remarks>
        static void AppendMemberHeader(Collections::List<UInt8>& out, const char* fileName,
                                       const char* comment, UInt32 modifiedTime, DeflateLevel level)
        {
            UInt8 flags = 0;
            if (fileName != nullptr && fileName[0] != '\0')
            {
                flags |= FlagFileName;
            }
            if (comment != nullptr && comment[0] != '\0')
            {
                flags |= FlagComment;
            }

            out.PushBack(MagicFirst);
            out.PushBack(MagicSecond);
            out.PushBack(CompressionMethod);
            out.PushBack(flags);
            PushLittleEndian32(out, modifiedTime);
            out.PushBack(ExtraFlagsFor(level));
            out.PushBack(UnknownOperatingSystem);

            if ((flags & FlagFileName) != 0)
            {
                PushZeroTerminated(out, fileName);
            }
            if ((flags & FlagComment) != 0)
            {
                PushZeroTerminated(out, comment);
            }
        }

        /// <summary>压缩为带文件名/注释/时间戳的 gzip 流。</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="fileName">FNAME 内容，nullptr 表示不写该字段。按字节原样写入，
        /// 不做编码转换——RFC 1952 规定它是 ISO 8859-1，但实际工具普遍直接写 UTF-8。</param>
        /// <param name="comment">FCOMMENT 内容，nullptr 表示不写。</param>
        /// <param name="modifiedTime">MTIME 时间戳，0 表示"未提供"。</param>
        /// <param name="out">输出容器；成功时被覆写。</param>
        /// <param name="level">DEFLATE 压缩等级。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>压缩成功返回 true。</returns>
        /// <remarks>
        /// 不写 FHCRC：它只是"头部被传输损坏"的弱校验，而整段数据的 CRC32 已经
        /// 在尾部覆盖了实际内容；写上它会让绝大多数工具链的字节级产物与 zlib 不同，
        /// 降低可比性。
        /// </remarks>
        static bool CompressNamed(const UInt8* input, SizeType size, const char* fileName,
                                  const char* comment, UInt32 modifiedTime,
                                  Collections::List<UInt8>& out, DeflateLevel level, String& error)
        {
            error = String();
            out.Clear();
            if (input == nullptr && size != 0)
            {
                error = String("GZip::Compress: input is null but size is not zero");
                return false;
            }

            AppendMemberHeader(out, fileName, comment, modifiedTime, level);

            if (!Deflate::CompressAppend(input, size, out, level, error))
            {
                out.Clear();
                return false;
            }

            const UInt32 checksum = Checksums::Crc32(input, size, 0u);
            PushLittleEndian32(out, checksum);
            PushLittleEndian32(out, static_cast<UInt32>(static_cast<UInt64>(size) & 0xFFFFFFFFull));
            return true;
        }

        /// <summary>解压 gzip 流（支持多成员拼接）并逐成员校验 CRC32 与 ISIZE。</summary>
        /// <param name="input">gzip 流起点。</param>
        /// <param name="size">字节数，至少 18（10 字节头 + 8 字节尾）。</param>
        /// <param name="out">输出容器；成功时为所有成员解压结果的拼接。</param>
        /// <param name="maxOutputBytes">允许的最大输出字节数（所有成员合计），
        /// 0 表示不限。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>每个成员都通过校验时返回 true。</returns>
        /// <remarks>
        /// 校验失败时输出被清空：CRC 不匹配意味着数据在传输中损坏，"能解出来"并不
        /// 代表"内容可信"。
        /// 多成员之间不允许出现任何非 gzip 字节；遇到尾部垃圾会明确报错，而不是像
        /// 某些实现那样静默忽略——静默忽略会让"文件被拼接坏"表现为"数据莫名少了
        /// 一段"。
        /// </remarks>
        static bool Decompress(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                               SizeType maxOutputBytes, String& error)
        {
            error = String();
            out.Clear();
            if (input == nullptr && size != 0)
            {
                error = String("GZip::Decompress: input is null but size is not zero");
                return false;
            }
            if (size < MinimumStreamSize)
            {
                error = String("GZip::Decompress: stream is shorter than header plus trailer");
                return false;
            }

            SizeType offset = 0;
            UInt32 members = 0;
            while (offset < size)
            {
                GZipHeader header;
                SizeType payload = 0;
                if (!ReadHeader(input + offset, size - offset, header, payload, error))
                {
                    out.Clear();
                    return false;
                }

                SizeType limit = 0;
                if (maxOutputBytes != 0)
                {
                    if (out.Count() >= maxOutputBytes)
                    {
                        error = String("GZip::Decompress: output exceeds maxOutputBytes");
                        out.Clear();
                        return false;
                    }
                    limit = maxOutputBytes - out.Count();
                }

                Collections::List<UInt8> member;
                SizeType consumed = 0;
                if (!Deflate::DecompressWithConsumed(input + offset + payload, size - offset - payload,
                                                     member, limit, consumed, error))
                {
                    out.Clear();
                    return false;
                }

                const SizeType trailer = offset + payload + consumed;
                if (size - trailer < 8)
                {
                    error = String("GZip::Decompress: truncated member trailer (CRC32/ISIZE)");
                    out.Clear();
                    return false;
                }

                const UInt32 expectedCrc = ReadLittleEndian32(input + trailer);
                const UInt32 expectedSize = ReadLittleEndian32(input + trailer + 4);
                const UInt32 actualCrc = Checksums::Crc32(member.Data(), member.Count(), 0u);
                if (actualCrc != expectedCrc)
                {
                    error = String("GZip::Decompress: CRC-32 mismatch (data corrupted)");
                    out.Clear();
                    return false;
                }
                const UInt32 actualSize = static_cast<UInt32>(
                    static_cast<UInt64>(member.Count()) & 0xFFFFFFFFull);
                if (actualSize != expectedSize)
                {
                    error = String("GZip::Decompress: ISIZE mismatch (member length differs)");
                    out.Clear();
                    return false;
                }

                if (member.Count() != 0)
                {
                    out.PushRange(member.Data(), member.Count());
                }
                offset = trailer + 8;
                ++members;
            }

            if (members == 0)
            {
                error = String("GZip::Decompress: stream contains no member");
                out.Clear();
                return false;
            }
            return true;
        }

        /// <summary>解析一个成员头部，并给出 DEFLATE 数据相对流起点的偏移。</summary>
        /// <param name="data">成员起点（必须以 1F 8B 开头）。</param>
        /// <param name="size">可用字节数。</param>
        /// <param name="header">输出头部字段。</param>
        /// <param name="payloadOffset">输出 DEFLATE 数据相对 <paramref name="data"/>
        /// 的字节偏移。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>头部完整且合法时返回 true。</returns>
        /// <remarks>
        /// 只有 FEXTRA/FNAME/FCOMMENT/FHCRC 四个变长字段需要跳读，其余都是定长。
        /// 所有长度都先与剩余字节数比较再使用，绝不按声明长度分配内存——一个 4 字节
        /// 的 XLEN 声明 65535 而实际只剩 3 字节的输入，必须在这里被拒绝。
        /// 存在 FHCRC 时顺手校验：规范说它是头部 CRC32 的低 16 位，算上从 1F 到
        /// FHCRC 之前的所有字节。
        /// </remarks>
        static bool ReadHeader(const UInt8* data, SizeType size, GZipHeader& header,
                               SizeType& payloadOffset, String& error)
        {
            error = String();
            payloadOffset = 0;
            header = GZipHeader();
            if (data == nullptr || size < HeaderSize)
            {
                error = String("GZip::ReadHeader: not enough bytes for the fixed header");
                return false;
            }
            if (data[0] != MagicFirst || data[1] != MagicSecond)
            {
                error = String("GZip::ReadHeader: bad magic (expected 1F 8B)");
                return false;
            }
            if (data[2] != CompressionMethod)
            {
                error = String("GZip::ReadHeader: compression method is not DEFLATE");
                return false;
            }

            const UInt8 flags = data[3];
            if ((flags & ReservedFlags) != 0)
            {
                error = String("GZip::ReadHeader: reserved FLG bits must be zero");
                return false;
            }

            header.Flags = flags;
            header.ModifiedTime = ReadLittleEndian32(data + 4);
            header.ExtraFlags = data[8];
            header.OperatingSystem = data[9];
            header.HasExtra = (flags & FlagExtra) != 0;
            header.HasHeaderCrc = (flags & FlagHeaderCrc) != 0;

            SizeType offset = HeaderSize;
            if (header.HasExtra)
            {
                if (size - offset < 2)
                {
                    error = String("GZip::ReadHeader: truncated FEXTRA length");
                    return false;
                }
                const SizeType extraLength = static_cast<SizeType>(data[offset]) |
                                             (static_cast<SizeType>(data[offset + 1]) << 8);
                offset += 2;
                if (size - offset < extraLength)
                {
                    error = String("GZip::ReadHeader: FEXTRA length exceeds available bytes");
                    return false;
                }
                offset += extraLength;
            }

            if ((flags & FlagFileName) != 0)
            {
                if (!ReadZeroTerminated(data, size, offset, header.FileName, error))
                {
                    return false;
                }
            }
            if ((flags & FlagComment) != 0)
            {
                if (!ReadZeroTerminated(data, size, offset, header.Comment, error))
                {
                    return false;
                }
            }

            if (header.HasHeaderCrc)
            {
                if (size - offset < 2)
                {
                    error = String("GZip::ReadHeader: truncated FHCRC");
                    return false;
                }
                const UInt16 expected = static_cast<UInt16>(data[offset]) |
                                        static_cast<UInt16>(static_cast<UInt16>(data[offset + 1]) << 8);
                const UInt32 actual = Checksums::Crc32(data, offset, 0u) & 0xFFFFu;
                if (static_cast<UInt16>(actual) != expected)
                {
                    error = String("GZip::ReadHeader: FHCRC mismatch");
                    return false;
                }
                offset += 2;
            }

            payloadOffset = offset;
            return true;
        }

        /// <summary>固定 gzip 头部的字节数。</summary>
        /// <returns>RFC 1952 固定头部长度 10。</returns>
        [[nodiscard]] static constexpr SizeType HeaderSizeBytes() noexcept
        {
            return HeaderSize;
        }

        /// <summary>判断一段数据是否以 gzip 魔数开头。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="size">字节数。</param>
        /// <returns>至少 2 字节且前两字节为 1F 8B 时返回 true。</returns>
        /// <remarks>
        /// 只做魔数嗅探，不检查 CM 字段：调用方通常用它决定"要不要走 gzip 解压"，
        /// 更严格的判别交给 <c>ReadHeader</c>。魔数只有 2 字节，误判概率约 1/65536，
        /// 因此嗅探为真之后仍然必须能容忍 <c>ReadHeader</c> 失败。
        /// </remarks>
        [[nodiscard]] static bool LooksLikeGzip(const UInt8* data, SizeType size) noexcept
        {
            return data != nullptr && size >= 2 && data[0] == MagicFirst && data[1] == MagicSecond;
        }

    private:
        /// <summary>gzip 魔数第一字节（0x1F）。</summary>
        static constexpr UInt8 MagicFirst = 0x1Fu;
        /// <summary>gzip 魔数第二字节（0x8B）。</summary>
        static constexpr UInt8 MagicSecond = 0x8Bu;
        /// <summary>压缩方法：8 = DEFLATE（gzip 只定义了这一个）。</summary>
        static constexpr UInt8 CompressionMethod = 8u;
        /// <summary>固定头长度：ID1 ID2 CM FLG MTIME(4) XFL OS。</summary>
        static constexpr SizeType HeaderSize = 10u;
        /// <summary>最短合法流长度：固定头 10 + 尾部 8。</summary>
        static constexpr SizeType MinimumStreamSize = 18u;
        /// <summary>FLG：FEXTRA，头部后附 XLEN + 任意字节。</summary>
        static constexpr UInt8 FlagExtra = 0x04u;
        /// <summary>FLG：FNAME，以 0 结尾的文件名。</summary>
        static constexpr UInt8 FlagFileName = 0x08u;
        /// <summary>FLG：FCOMMENT，以 0 结尾的注释。</summary>
        static constexpr UInt8 FlagComment = 0x10u;
        /// <summary>FLG：FHCRC，头部 CRC32 的低 16 位。</summary>
        static constexpr UInt8 FlagHeaderCrc = 0x02u;
        /// <summary>FLG 保留位（bit 5~7），规范要求为 0。</summary>
        static constexpr UInt8 ReservedFlags = 0xE0u;
        /// <summary>OS 字段取值：255 表示"未知平台"。</summary>
        static constexpr UInt8 UnknownOperatingSystem = 255u;

        /// <summary>按压缩等级给出 XFL 提示位。</summary>
        /// <param name="level">压缩等级。</param>
        /// <returns>2（最大压缩）、4（最快）或 0（其他）。</returns>
        /// <remarks>
        /// XFL 只是给解压器的提示，不参与解码；写成 0 也完全合法。这里仍然按
        /// zlib 的习惯填值，是为了让"用 gunzip -l 看到的信息"与压缩参数一致。
        /// </remarks>
        [[nodiscard]] static UInt8 ExtraFlagsFor(DeflateLevel level) noexcept
        {
            if (level == DeflateLevel::Best)
            {
                return 2u;
            }
            if (level == DeflateLevel::Fast || level == DeflateLevel::Store)
            {
                return 4u;
            }
            return 0u;
        }

        /// <summary>按小端追加一个 32 位整数。</summary>
        /// <param name="out">输出容器。</param>
        /// <param name="value">待写入的值。</param>
        static void PushLittleEndian32(Collections::List<UInt8>& out, UInt32 value)
        {
            out.PushBack(static_cast<UInt8>(value & 0xFFu));
            out.PushBack(static_cast<UInt8>((value >> 8) & 0xFFu));
            out.PushBack(static_cast<UInt8>((value >> 16) & 0xFFu));
            out.PushBack(static_cast<UInt8>((value >> 24) & 0xFFu));
        }

        /// <summary>小端读取一个 32 位整数。</summary>
        /// <param name="data">至少 4 个可读字节的起点。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 ReadLittleEndian32(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0]) |
                   (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>追加以 0 结尾的字符串（含结尾的 0）。</summary>
        /// <param name="out">输出容器。</param>
        /// <param name="text">C 字符串，不能为 nullptr。</param>
        static void PushZeroTerminated(Collections::List<UInt8>& out, const char* text)
        {
            for (const char* cursor = text; *cursor != '\0'; ++cursor)
            {
                out.PushBack(static_cast<UInt8>(*cursor));
            }
            out.PushBack(0u);
        }

        /// <summary>从 <paramref name="offset"/> 起读一个以 0 结尾的字符串。</summary>
        /// <param name="data">流起点。</param>
        /// <param name="size">可用字节数。</param>
        /// <param name="offset">读写游标：进入时指向字符串首字节，返回时指向 0 之后。</param>
        /// <param name="out">输出字符串（不含结尾 0）。</param>
        /// <param name="error">失败原因（找不到结尾 0 时）。</param>
        /// <returns>读到结尾 0 时返回 true。</returns>
        /// <remarks>
        /// 逐字节扫描并在越界前停止：用一个缺失的 0 结尾去调 strlen 会直接越过缓冲区，
        /// 这是解析不可信输入时最常见的一类越界。
        /// </remarks>
        static bool ReadZeroTerminated(const UInt8* data, SizeType size, SizeType& offset,
                                        String& out, String& error)
        {
            const SizeType begin = offset;
            while (offset < size && data[offset] != 0)
            {
                ++offset;
            }
            if (offset >= size)
            {
                error = String("GZip::ReadHeader: unterminated FNAME/FCOMMENT field");
                return false;
            }
            out = String(reinterpret_cast<const char*>(data + begin), offset - begin);
            ++offset;   // 跳过结尾的 0
            return true;
        }
    };

    // ========================================================================
    //  GZipEncoder
    // ========================================================================
    /// <summary>流式 gzip 压缩器：分片写入、内存有界、自动累计 CRC-32 与 ISIZE。</summary>
    /// <remarks>
    /// 内部由 <c>ASL::Compression::DeflateEncoder</c> 负责 DEFLATE 体，本类只做三件事：
    /// 首次写入时补上成员头、把每个数据分片累进 CRC-32、收尾时写出尾部两个字段。
    /// 头部在第一次 <c>Write</c>/<c>Flush</c>/<c>Finish</c> 时才写出，因此可以在
    /// 构造之后、真正开始写之前决定是否带文件名——顺序错了也不会写出半截头部。
    /// 不支持多成员拼接：一个对象对应一个成员，需要多成员就多次构造。
    /// </remarks>
    class GZipEncoder final
    {
    public:
        /// <summary>构造流式 gzip 编码器。</summary>
        /// <param name="level">DEFLATE 压缩等级。</param>
        /// <param name="fileName">FNAME 内容，可为 nullptr。</param>
        /// <param name="comment">FCOMMENT 内容，可为 nullptr。</param>
        /// <param name="modifiedTime">MTIME 时间戳，0 表示未提供。</param>
        /// <param name="blockSize">DEFLATE 块大小，默认 64 KiB。</param>
        explicit GZipEncoder(DeflateLevel level = DeflateLevel::Default, const char* fileName = nullptr,
                             const char* comment = nullptr, UInt32 modifiedTime = 0,
                             SizeType blockSize = DeflateEncoder::DefaultBlockSize)
            : deflate_(level, blockSize)
            , level_(level)
            , crc_(0)
            , total_(0)
            , headerWritten_(false)
            , finished_(false)
        {
            if (fileName != nullptr)
            {
                fileName_ = String(fileName);
            }
            if (comment != nullptr)
            {
                comment_ = String(comment);
            }
            modifiedTime_ = modifiedTime;
        }

        /// <summary>写入一段原始数据，必要时先补上成员头。</summary>
        /// <param name="data">原始数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// CRC 只对**被接受**的字节累计：编码器要么整段接受、要么在写之前就失败，
        /// 因此不会出现"CRC 算进去了但数据没进流"的错位。
        /// </remarks>
        bool Write(const UInt8* data, SizeType size, Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (finished_)
            {
                error = String("GZipEncoder::Write: encoder is already finished");
                return false;
            }
            if (data == nullptr && size != 0)
            {
                error = String("GZipEncoder::Write: data is null but size is not zero");
                return false;
            }
            EnsureHeader(out);
            if (!deflate_.Write(data, size, out, error))
            {
                return false;
            }
            if (size != 0)
            {
                crc_ = Checksums::Crc32(data, size, crc_);
                total_ += static_cast<UInt64>(size);
            }
            return true;
        }

        /// <summary>把当前缓冲压成一个非最终块并写出。</summary>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        bool Flush(Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (finished_)
            {
                error = String("GZipEncoder::Flush: encoder is already finished");
                return false;
            }
            EnsureHeader(out);
            return deflate_.Flush(out, error);
        }

        /// <summary>结束成员：写最终块与 CRC-32/ISIZE 尾部。</summary>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 幂等。即使从未写入任何数据，也会产出一个完整的空成员（10 字节头 + 空块 +
        /// 8 字节尾），这样的文件在 gunzip 里是合法的空文件。
        /// </remarks>
        bool Finish(Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (finished_)
            {
                return true;
            }
            EnsureHeader(out);
            if (!deflate_.Finish(out, error))
            {
                return false;
            }
            out.PushBack(static_cast<UInt8>(crc_ & 0xFFu));
            out.PushBack(static_cast<UInt8>((crc_ >> 8) & 0xFFu));
            out.PushBack(static_cast<UInt8>((crc_ >> 16) & 0xFFu));
            out.PushBack(static_cast<UInt8>((crc_ >> 24) & 0xFFu));
            const UInt32 size = static_cast<UInt32>(total_ & 0xFFFFFFFFull);
            out.PushBack(static_cast<UInt8>(size & 0xFFu));
            out.PushBack(static_cast<UInt8>((size >> 8) & 0xFFu));
            out.PushBack(static_cast<UInt8>((size >> 16) & 0xFFu));
            out.PushBack(static_cast<UInt8>((size >> 24) & 0xFFu));
            finished_ = true;
            return true;
        }

        /// <summary>累计写入的原始字节数。</summary>
        /// <returns>已提交给编码器的总量（对 2^32 取模前的完整值）。</returns>
        [[nodiscard]] UInt64 TotalInput() const noexcept
        {
            return total_;
        }

        /// <summary>是否已写出尾部。</summary>
        /// <returns>结束之后返回 true。</returns>
        [[nodiscard]] bool IsFinished() const noexcept
        {
            return finished_;
        }

    private:
        /// <summary>首次输出前补上成员头。</summary>
        /// <param name="out">输出容器。</param>
        void EnsureHeader(Collections::List<UInt8>& out)
        {
            if (headerWritten_)
            {
                return;
            }
            headerWritten_ = true;
            GZip::AppendMemberHeader(out, fileName_.IsEmpty() ? nullptr : fileName_.Data(),
                                     comment_.IsEmpty() ? nullptr : comment_.Data(),
                                     modifiedTime_, level_);
        }

        /// <summary>DEFLATE 体编码器。</summary>
        DeflateEncoder deflate_;
        /// <summary>压缩等级（头部 XFL 用）。</summary>
        DeflateLevel level_;
        /// <summary>FNAME 内容。</summary>
        String fileName_;
        /// <summary>FCOMMENT 内容。</summary>
        String comment_;
        /// <summary>MTIME 时间戳。</summary>
        UInt32 modifiedTime_ = 0;
        /// <summary>运行中的 CRC-32。</summary>
        UInt32 crc_;
        /// <summary>累计原始字节数。</summary>
        UInt64 total_;
        /// <summary>头部是否已写出。</summary>
        bool headerWritten_;
        /// <summary>是否已收尾。</summary>
        bool finished_;
    };
}  // namespace ASL::Compression
