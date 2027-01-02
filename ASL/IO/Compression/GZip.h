#pragma once

// ============================================================================
//  ASL/IO/Compression/GZip.h
//  gzip（RFC 1952）与 zlib（RFC 1950）封装
//
//  格式差异
//  --------------------------------------------------------------------------
//    gzip : 10 字节头（可选 FEXTRA / FNAME / FCOMMENT / FHCRC）+ DEFLATE
//           + CRC32(LE) + ISIZE(LE)
//    zlib : 2 字节头（CMF/FLG，满足 (CMF*256+FLG) % 31 == 0）+ DEFLATE
//           + Adler-32(BE)
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 两个封装的校验和都真的算（CRC32 复用 Cryptography::Crc32，
//     Adler-32 本地实现），所以损坏的数据会在解压时被拒绝，而不是静默返回
//     错误内容；
//  2. gzip 的 FNAME 会被保留：压缩时可以指定原始文件名，解压时可以取回；
//  3. GZipStream / ZLibStream 与 DeflateStream 一样采用整段缓冲策略，
//     适合文件与内存数据，不适合边收边解的流式场景。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Cryptography/Hash.h"
#include "../../Runtime/Exceptions.h"
#include "../File.h"
#include "../Path.h"
#include "../Stream.h"
#include "Deflate.h"

#include <cstring>

namespace ASL::IO::Compression
{
    namespace Implementation
    {
        /// <summary>Adler-32（RFC 1950 的校验和）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 Adler32(const Byte* data, SizeType length) noexcept
        {
            UInt32 a = 1;
            UInt32 b = 0;
            constexpr UInt32 modulus = 65521;
            SizeType index = 0;
            while (index < length)
            {
                // 每 5552 字节取一次模：这是 32 位不溢出的最大安全块长
                SizeType block = length - index;
                if (block > 5552)
                {
                    block = 5552;
                }
                for (SizeType i = 0; i < block; ++i)
                {
                    a += data[index + i];
                    b += a;
                }
                a %= modulus;
                b %= modulus;
                index += block;
            }
            return (b << 16) | a;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendUInt32LE(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>(value & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 24) & 0xFF));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendUInt32BE(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>((value >> 24) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>(value & 0xFF));
        }

        /// <summary>执行 <c>ReadUInt32LE</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 ReadUInt32LE(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>执行 <c>ReadUInt32BE</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 ReadUInt32BE(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }
    }  // namespace Implementation

    // ========================================================================
    //  GZip
    // ========================================================================
    /// <summary>类型 <c>GZip</c>：职责与用法见下列公开成员。</summary>
    class GZip
    {
    public:
        /// <summary>压缩为 gzip 格式；originalName 会写进 FNAME 字段（可为空）</summary>
        static void Compress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output,
                             CompressionLevel level = CompressionLevel::Optimal,
                             const String& originalName = String())
        {
            output.Clear();
            output.Reserve(originalName.Length());

            // ---- 固定 10 字节头 ----
            output.PushBack(0x1F);
            output.PushBack(0x8B);
            output.PushBack(0x08);              // CM = deflate
            Byte flags = 0;
            if (!originalName.IsEmpty())
            {
                flags |= 0x08;                   // FNAME
            }
            output.PushBack(flags);
            Implementation::AppendUInt32LE(output, 0);   // MTIME = 0（不写时间，保证可复现）
            output.PushBack(level == CompressionLevel::Fastest ? 0x04 : 0x00);
            output.PushBack(0xFF);              // OS = unknown

            if (!originalName.IsEmpty())
            {
                const SizeType originalNameLength = originalName.Length();
                for (SizeType i = 0; i < originalNameLength; ++i)
                {
                    output.PushBack(static_cast<Byte>(originalName[i]));
                }
                output.PushBack(0);
            }

            // ---- DEFLATE 数据 ----
            Collections::List<Byte> compressed;
            Deflate::Compress(input, inputSize, compressed, level);
            output.PushRange(compressed.Data(), compressed.Count());

            // ---- 尾部：CRC32 + 原始长度 ----
            UInt32 crc = Cryptography::Crc32::Compute(input, inputSize);
            Implementation::AppendUInt32LE(output, crc);
            Implementation::AppendUInt32LE(output, static_cast<UInt32>(inputSize));
        }

        /// <summary>解压；校验 CRC32 与 ISIZE，损坏时返回 false</summary>
        static bool TryDecompress(const Byte* input, SizeType inputSize,
                                  Collections::List<Byte>& output,
                                  String* originalName = nullptr,
                                  SizeType maxOutputSize = static_cast<SizeType>(256) * 1024 * 1024)
        {
            output.Clear();
            if (originalName != nullptr)
            {
                *originalName = String();
            }
            if (input == nullptr || inputSize < 18)
            {
                return false;
            }
            if (input[0] != 0x1F || input[1] != 0x8B || input[2] != 0x08)
            {
                return false;
            }

            Byte flags = input[3];
            SizeType offset = 10;
            if ((flags & 0x04) != 0)   // FEXTRA
            {
                if (offset + 2 > inputSize)
                {
                    return false;
                }
                SizeType extraLength = static_cast<SizeType>(input[offset]) |
                                   (static_cast<SizeType>(input[offset + 1]) << 8);
                offset += 2 + extraLength;
            }
            if ((flags & 0x08) != 0)   // FNAME
            {
                StringBuilder builder;
                while (offset < inputSize && input[offset] != 0)
                {
                    builder.Append(static_cast<char>(input[offset++]));
                }
                if (offset >= inputSize)
                {
                    return false;
                }
                ++offset;   // 跳过 NUL
                if (originalName != nullptr)
                {
                    *originalName = builder.ToString();
                }
            }
            if ((flags & 0x10) != 0)   // FCOMMENT
            {
                while (offset < inputSize && input[offset] != 0)
                {
                    ++offset;
                }
                ++offset;
            }
            if ((flags & 0x02) != 0)   // FHCRC
            {
                offset += 2;
            }
            if (offset + 8 > inputSize)
            {
                return false;
            }

            SizeType deflateSize = inputSize - offset - 8;
            if (!Deflate::TryDecompress(input + offset, deflateSize, output, maxOutputSize))
            {
                return false;
            }

            UInt32 expectedCrc = Implementation::ReadUInt32LE(input + inputSize - 8);
            UInt32 expectedSize = Implementation::ReadUInt32LE(input + inputSize - 4);
            UInt32 actualCrc = Cryptography::Crc32::Compute(output.Data(), output.Count());
            if (expectedCrc != actualCrc || expectedSize != static_cast<UInt32>(output.Count()))
            {
                output.Clear();
                return false;
            }
            return true;
        }

        /// <summary>函数 <c>Decompress</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="inputSize">输入参数 <c>inputSize</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <param name="originalName">输入参数 <c>originalName</c>。</param>
        /// <param name="maxOutputSize">输入参数 <c>maxOutputSize</c>。</param>
        /// <returns>操作结果。</returns>
        static SizeType Decompress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output,
                               String* originalName = nullptr,
                               SizeType maxOutputSize = static_cast<SizeType>(256) * 1024 * 1024)
        {
            if (!TryDecompress(input, inputSize, output, originalName, maxOutputSize))
            {
                Runtime::ThrowHelpers::ThrowInvalidData("Invalid gzip stream");
            }
            return output.Count();
        }

        /// <summary>文件级便利函数</summary>
        static bool CompressFile(const String& sourcePath, const String& destinationPath,
                                 CompressionLevel level = CompressionLevel::Optimal)
        {
            Collections::List<Byte> input;
            if (!File::ReadAllBytes(sourcePath, input))
            {
                return false;
            }
            Collections::List<Byte> output;
            Compress(input.Data(), input.Count(), output, level, Path::GetFileName(sourcePath));
            return File::WriteAllBytes(destinationPath, output.Data(), output.Count());
        }

        /// <summary>提供 <c>DecompressFile</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="sourcePath">其类型与用途由方法签名决定。</param>
        /// <param name="destinationPath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool DecompressFile(const String& sourcePath, const String& destinationPath)
        {
            Collections::List<Byte> input;
            if (!File::ReadAllBytes(sourcePath, input))
            {
                return false;
            }
            Collections::List<Byte> output;
            if (!TryDecompress(input.Data(), input.Count(), output))
            {
                return false;
            }
            return File::WriteAllBytes(destinationPath, output.Data(), output.Count());
        }
    };

    // ========================================================================
    //  ZLib
    // ========================================================================
    /// <summary>类型 <c>ZLib</c>：职责与用法见下列公开成员。</summary>
    class ZLib
    {
    public:
        /// <summary>函数 <c>Compress</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="inputSize">输入参数 <c>inputSize</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <param name="level">输入参数 <c>level</c>。</param>
        /// <returns>操作结果。</returns>
        static void Compress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output,
                             CompressionLevel level = CompressionLevel::Optimal)
        {
            output.Clear();
            // CMF = 0x78（deflate, 32K 窗口），FLG 选 0x9C 使 (0x78*256+0x9C) % 31 == 0
            output.PushBack(0x78);
            output.PushBack(0x9C);

            Collections::List<Byte> compressed;
            Deflate::Compress(input, inputSize, compressed, level);
            output.PushRange(compressed.Data(), compressed.Count());

            Implementation::AppendUInt32BE(output, Implementation::Adler32(input, inputSize));
        }

        /// <summary>函数 <c>TryDecompress</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="inputSize">输入参数 <c>inputSize</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <param name="maxOutputSize">输入参数 <c>maxOutputSize</c>。</param>
        /// <returns>操作结果。</returns>
        static bool TryDecompress(const Byte* input, SizeType inputSize,
                                  Collections::List<Byte>& output,
                                  SizeType maxOutputSize = static_cast<SizeType>(256) * 1024 * 1024)
        {
            output.Clear();
            if (input == nullptr || inputSize < 6)
            {
                return false;
            }
            UInt32 header = (static_cast<UInt32>(input[0]) << 8) | static_cast<UInt32>(input[1]);
            if ((header % 31) != 0)
            {
                return false;
            }
            if ((input[0] & 0x0F) != 8)
            {
                return false;   // CM 必须是 deflate
            }
            if ((input[1] & 0x20) != 0)
            {
                return false;   // 不支持预置字典
            }

            SizeType deflateSize = inputSize - 2 - 4;
            if (!Deflate::TryDecompress(input + 2, deflateSize, output, maxOutputSize))
            {
                return false;
            }

            UInt32 expected = Implementation::ReadUInt32BE(input + inputSize - 4);
            if (expected != Implementation::Adler32(output.Data(), output.Count()))
            {
                output.Clear();
                return false;
            }
            return true;
        }

        /// <summary>函数 <c>Decompress</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="inputSize">输入参数 <c>inputSize</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <param name="maxOutputSize">输入参数 <c>maxOutputSize</c>。</param>
        /// <returns>操作结果。</returns>
        static SizeType Decompress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output,
                               SizeType maxOutputSize = static_cast<SizeType>(256) * 1024 * 1024)
        {
            if (!TryDecompress(input, inputSize, output, maxOutputSize))
            {
                Runtime::ThrowHelpers::ThrowInvalidData("Invalid zlib stream");
            }
            return output.Count();
        }
    };

    // ========================================================================
    //  GZipDecoder（流式解码器，第 135 轮）
    // ========================================================================

    /// <summary>gzip 流式解码器状态。</summary>
    enum class GZipDecoderState : UInt8
    {
        /// <summary>正在收集成员头（10 字节固定头 + FEXTRA/FNAME/FCOMMENT/FHCRC）。</summary>
        NeedHeader = 0,
        /// <summary>头已解析，DEFLATE 增量解码中。</summary>
        Inflating = 1,
        /// <summary>deflate 完成，正在收集 8 字节尾部（CRC32 + ISIZE）。</summary>
        Trailer = 2,
        /// <summary>至少一个成员完成；后续字节是下一成员或尾部无关数据。</summary>
        BetweenMembers = 3,
        /// <summary>Finish 已调用，流正常收尾。</summary>
        Finished = 4,
        /// <summary>不可恢复错误（格式错 / CRC 或 ISIZE 不符 / 截断 / 超限）。</summary>
        Failed = 5,
    };

    /// <summary>
    /// gzip 流式解码器：分块喂入、增量产出，暴露已消费字节数以定位串联
    /// 成员与尾部无关数据（RFC 1952）。
    /// </summary>
    /// <remarks>
    /// 与 <c>GZip::TryDecompress</c>（一次性）的差异：
    /// 1. 数据分块 Write/Finish，产出随到随交付——调用方不必整段缓冲；
    /// 2. <c>TotalConsumedBytes()</c> 报告已定位的压缩流字节数（含头/数据/尾），
    ///    串联成员（RFC 1952 第 2.2 节）自动逐个解码，尾部非 gzip 数据经
    ///    <c>TakeTrailingBytes</c> 交还调用方；
    /// 3. 输出在成员尾部校验**之前**交付——CRC32/ISIZE 只在成员末尾才能验证，
    ///    校验失败时之前交付的字节应视为无效（与 .NET GZipStream 的中途抛错
    ///    语义一致）。需要"验证后才可用"的调用方自行缓冲。
    /// DEFLATE 增量解码复用 <c>ASL::Compression::DeflateDecoder</c>（含
    /// TakeUnconsumedInput 定位 deflate 流末尾）；本类只做容器层。
    /// </remarks>
    class GZipDecoder final
    {
    public:
        /// <summary>构造：解码上限透传给底层 DEFLATE 解码器。</summary>
        /// <param name="maxOutputBytes">允许的最大输出字节数（累计，默认 256 MiB 与一次性接口对齐）。</param>
        /// <param name="enforceOutputLimit">true 时上限严格执行（默认）。</param>
        explicit GZipDecoder(SizeType maxOutputBytes = static_cast<SizeType>(256) * 1024 * 1024,
                             bool enforceOutputLimit = true)
            : deflate_(maxOutputBytes, enforceOutputLimit)
            , deflateLimit_(maxOutputBytes)
            , deflateEnforceLimit_(enforceOutputLimit)
        {
            Reset();
        }

        /// <summary>复位到初始状态，可复用解码下一个独立流。</summary>
        void Reset()
        {
            state_ = GZipDecoderState::NeedHeader;
            pending_.Clear();
            trailing_.Clear();
            crc_.Reset();
            deflate_ = ::ASL::Compression::DeflateDecoder(deflateLimit_, deflateEnforceLimit_);
            totalConsumed_ = 0;
            totalOutput_ = 0;
            memberConsumed_ = 0;
            memberFed_ = 0;
            memberOutput_ = 0;
            headerLength_ = 0;
            members_ = 0;
            originalName_ = String();
            headerError_ = String();
        }

        /// <summary>喂入一段压缩数据，尽可能多地解出内容并追加到 output。</summary>
        /// <param name="data">压缩数据；length 为 0 时可为 nullptr。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">解压输出（追加；成员尾部校验前为暂定数据）。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>未进入 Failed 状态时返回 true。</returns>
        bool Write(const Byte* data, SizeType length, Collections::List<Byte>& output,
                   String& error)
        {
            error = String();
            if (data == nullptr && length != 0)
            {
                error = String("GZipDecoder::Write: data is null but length is not zero");
                state_ = GZipDecoderState::Failed;
                return false;
            }
            if (state_ == GZipDecoderState::Failed)
            {
                error = String("GZipDecoder::Write: decoder has failed");
                return false;
            }
            if (state_ == GZipDecoderState::Finished)
            {
                // 收尾后的多余字节全部归入尾部无关数据
                if (length != 0)
                {
                    trailing_.PushRange(data, length);
                }
                return true;
            }
            if (length != 0)
            {
                pending_.PushRange(data, length);
            }
            return Pump(output, false, error);
        }

        /// <summary>声明输入结束：排空内部缓冲并做最终校验。</summary>
        /// <param name="output">剩余解压输出（追加）。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>流正常收尾返回 true；截断/未出现任何成员返回 false。</returns>
        /// <remarks>
        /// BetweenMembers 状态（成员收齐、无更多数据）→ Finished 成功；
        /// 其余状态（头没收全 / deflate 未完 / 尾部不足 8 字节）→ 截断失败；
        /// 一个成员都没出现 → 失败（RFC 1952 要求至少一个成员）。
        /// </remarks>
        bool Finish(Collections::List<Byte>& output, String& error)
        {
            error = String();
            if (state_ == GZipDecoderState::Failed)
            {
                error = String("GZipDecoder::Finish: decoder has failed");
                return false;
            }
            if (state_ == GZipDecoderState::Finished)
            {
                return true;
            }
            if (!Pump(output, true, error))
            {
                return false;
            }
            // Pump(endOfInput) 成功时会自行转到 Finished（BetweenMembers 上
            // 无更多数据即收尾）；此处只拦"截断"类失败（Failed 已在 Pump 内置位）。
            if (state_ != GZipDecoderState::BetweenMembers &&
                state_ != GZipDecoderState::Finished)
            {
                state_ = GZipDecoderState::Failed;
                error = String("GZipDecoder::Finish: stream ended before a complete member");
                return false;
            }
            state_ = GZipDecoderState::Finished;
            return true;
        }

        /// <summary>当前状态。</summary>
        [[nodiscard]] GZipDecoderState GetState() const noexcept
        {
            return state_;
        }

        /// <summary>是否处于不可恢复错误状态。</summary>
        [[nodiscard]] bool IsFailed() const noexcept
        {
            return state_ == GZipDecoderState::Failed;
        }

        /// <summary>已定位的压缩流字节数（完整成员的头+数据+尾之和）。</summary>
        /// <returns>
        /// 用于在原始流上切片：串联成员逐个定位、尾部无关数据的起点即此值。
        /// 尚未完成的成员不计入。
        /// </returns>
        [[nodiscard]] UInt64 TotalConsumedBytes() const noexcept
        {
            return totalConsumed_;
        }

        /// <summary>已完成的成员数。</summary>
        [[nodiscard]] UInt32 MemberCount() const noexcept
        {
            return members_;
        }

        /// <summary>累计解压输出字节数。</summary>
        [[nodiscard]] UInt64 TotalOutputBytes() const noexcept
        {
            return totalOutput_;
        }

        /// <summary>最近一个成员的 FNAME 字段（未携带时为空串）。</summary>
        [[nodiscard]] const String& OriginalName() const noexcept
        {
            return originalName_;
        }

        /// <summary>取出尾部无关数据（Finished 后非 gzip 的残余字节）。</summary>
        /// <param name="out">接收字节；调用前被覆写。</param>
        /// <returns>存在尾部数据返回 true。</returns>
        bool TakeTrailingBytes(Collections::List<Byte>& out)
        {
            out = std::move(trailing_);
            trailing_.Clear();
            return !out.IsEmpty();
        }

    private:
        /// <summary>状态机主循环：尽可能消费 pending_，直到需要更多输入。</summary>
        /// <param name="output">解压输出（追加）。</param>
        /// <param name="endOfInput">调用方是否已声明没有更多数据（Finish）。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>未进入 Failed 返回 true。</returns>
        bool Pump(Collections::List<Byte>& output, bool endOfInput, String& error)
        {
            while (true)
            {
                switch (state_)
                {
                case GZipDecoderState::NeedHeader:
                {
                    const int parsed = TryParseHeader();
                    if (parsed == 0)
                    {
                        if (endOfInput)
                        {
                            state_ = GZipDecoderState::Failed;
                            error = String(members_ == 0
                                               ? "GZipDecoder: no gzip member found"
                                               : "GZipDecoder: truncated member header");
                            return false;
                        }
                        return true;  // 头还没收全，等下一块
                    }
                    if (parsed < 0)
                    {
                        state_ = GZipDecoderState::Failed;
                        error = String("GZipDecoder: ") + headerError_;
                        return false;
                    }
                    // 头成功：消费掉 pending_ 的头字节，其余交给 deflate。
                    // 串联成员时必须重建底座——上一个成员结束后 complete_
                    // 已置位，继续 Write 会被直接忽略（黑洞）。
                    deflate_ = ::ASL::Compression::DeflateDecoder(
                        deflateLimit_, deflateEnforceLimit_);
                    memberConsumed_ += headerLength_;
                    memberFed_ = 0;
                    memberOutput_ = 0;
                    crc_.Reset();
                    pending_.RemoveRange(0, static_cast<Int32>(headerLength_));
                    state_ = GZipDecoderState::Inflating;
                    continue;
                }
                case GZipDecoderState::Inflating:
                {
                    if (!pending_.IsEmpty())
                    {
                        memberFed_ += pending_.Count();
                        Collections::List<Byte> chunk;
                        String deflateError;
                        if (!deflate_.Write(pending_.Data(), pending_.Count(),
                                            chunk, deflateError))
                        {
                            state_ = GZipDecoderState::Failed;
                            error = String("GZipDecoder: ") + deflateError;
                            return false;
                        }
                        if (!chunk.IsEmpty())
                        {
                            crc_.Update(chunk.Data(), chunk.Count());
                            output.PushRange(chunk.Data(), chunk.Count());
                            totalOutput_ += chunk.Count();
                            memberOutput_ += chunk.Count();
                        }
                        pending_.Clear();
                    }
                    if (deflate_.IsComplete())
                    {
                        // deflate 流结束：未消费字节 = 8 字节尾部（+ 可能的
                        // 后续成员/尾部数据），全部收回 pending_ 继续判定
                        Collections::List<Byte> unconsumed;
                        deflate_.TakeUnconsumedInput(unconsumed);
                        memberConsumed_ += memberFed_ - static_cast<UInt64>(unconsumed.Count());
                        memberFed_ = 0;
                        pending_ = std::move(unconsumed);
                        state_ = GZipDecoderState::Trailer;
                        continue;
                    }
                    if (endOfInput)
                    {
                        // Finish 已声明输入结束：让 deflate 做最终判定
                        Collections::List<Byte> ignored;
                        String deflateError;
                        if (!deflate_.Finish(ignored, deflateError))
                        {
                            state_ = GZipDecoderState::Failed;
                            error = String("GZipDecoder: ") + deflateError;
                            return false;
                        }
                        // Finish 成功 = BFINAL 已收齐；再走一轮收尾
                        continue;
                    }
                    return true;  // 等更多压缩数据
                }
                case GZipDecoderState::Trailer:
                {
                    if (pending_.Count() < 8)
                    {
                        if (endOfInput)
                        {
                            state_ = GZipDecoderState::Failed;
                            error = String("GZipDecoder: truncated member trailer");
                            return false;
                        }
                        return true;  // 尾部还没收全
                    }
                    const UInt32 expectedCrc = Implementation::ReadUInt32LE(pending_.Data());
                    const UInt32 expectedSize =
                        Implementation::ReadUInt32LE(pending_.Data() + 4);
                    const UInt32 actualCrc = crc_.Final();
                    const UInt32 actualSize = static_cast<UInt32>(memberOutput_);
                    if (expectedCrc != actualCrc || expectedSize != actualSize)
                    {
                        state_ = GZipDecoderState::Failed;
                        error = String("GZipDecoder: CRC32 or ISIZE mismatch in member trailer");
                        return false;
                    }
                    memberConsumed_ += 8;
                    totalConsumed_ += memberConsumed_;
                    memberConsumed_ = 0;
                    ++members_;
                    pending_.RemoveRange(0, 8);
                    state_ = GZipDecoderState::BetweenMembers;
                    continue;
                }
                case GZipDecoderState::BetweenMembers:
                {
                    if (pending_.IsEmpty())
                    {
                        if (endOfInput)
                        {
                            state_ = GZipDecoderState::Finished;
                            return true;
                        }
                        return true;  // 等下一成员或尾部数据
                    }
                    // 判定下一字节序列：gzip 魔数 → 新成员；否则尾部无关数据
                    if (pending_[0] != 0x1F)
                    {
                        trailing_.PushRange(pending_.Data(), pending_.Count());
                        pending_.Clear();
                        state_ = GZipDecoderState::Finished;
                        return true;
                    }
                    if (pending_.Count() < 2)
                    {
                        // 魔数只收到一半：等下一块；EOF 时按尾随数据处理
                        if (endOfInput)
                        {
                            trailing_.PushRange(pending_.Data(), pending_.Count());
                            pending_.Clear();
                            state_ = GZipDecoderState::Finished;
                            return true;
                        }
                        return true;
                    }
                    if (pending_[1] != 0x8B)
                    {
                        trailing_.PushRange(pending_.Data(), pending_.Count());
                        pending_.Clear();
                        state_ = GZipDecoderState::Finished;
                        return true;
                    }
                    if (pending_.Count() < 3)
                    {
                        if (endOfInput)
                        {
                            trailing_.PushRange(pending_.Data(), pending_.Count());
                            pending_.Clear();
                            state_ = GZipDecoderState::Finished;
                            return true;
                        }
                        return true;  // 1F 8B 收到，CM 还没到
                    }
                    if (pending_[2] != 0x08)
                    {
                        // 1F 8B 但 CM 不是 deflate：不是合法 gzip 成员 → 尾部数据
                        trailing_.PushRange(pending_.Data(), pending_.Count());
                        pending_.Clear();
                        state_ = GZipDecoderState::Finished;
                        return true;
                    }
                    state_ = GZipDecoderState::NeedHeader;
                    continue;  // 新成员（pending_ 保留其头字节）
                }
                case GZipDecoderState::Finished:
                case GZipDecoderState::Failed:
                default:
                    return true;
                }
            }
        }

        /// <summary>尝试从 pending_ 解析成员头。</summary>
        /// <returns>1=成功（headerLength_ 有效），0=需要更多字节，-1=结构错误。</returns>
        int TryParseHeader()
        {
            const SizeType available = pending_.Count();
            if (available < 10)
            {
                return 0;
            }
            const Byte* p = pending_.Data();
            if (p[0] != 0x1F || p[1] != 0x8B)
            {
                headerError_ = "bad magic";
                return -1;
            }
            if (p[2] != 0x08)
            {
                headerError_ = "unsupported compression method";
                return -1;
            }
            const Byte flags = p[3];
            if ((flags & 0xE0) != 0)
            {
                // FLG 高 3 位是保留位，RFC 1952 要求为 0
                headerError_ = "reserved header flags set";
                return -1;
            }
            SizeType offset = 10;
            if ((flags & 0x04) != 0)   // FEXTRA
            {
                if (offset + 2 > available)
                {
                    return 0;
                }
                const SizeType extraLength = static_cast<SizeType>(p[offset]) |
                    static_cast<SizeType>(static_cast<UInt32>(p[offset + 1]) << 8);
                offset += 2;
                if (offset + extraLength > available)
                {
                    return 0;
                }
                offset += extraLength;
            }
            if ((flags & 0x08) != 0)   // FNAME（NUL 结尾）
            {
                SizeType scan = offset;
                while (scan < available && p[scan] != 0)
                {
                    ++scan;
                }
                if (scan >= available)
                {
                    return 0;  // NUL 还没到
                }
                originalName_ = String(reinterpret_cast<const char*>(p + offset),
                                       static_cast<SizeType>(scan - offset));
                offset = scan + 1;
            }
            if ((flags & 0x10) != 0)   // FCOMMENT
            {
                SizeType scan = offset;
                while (scan < available && p[scan] != 0)
                {
                    ++scan;
                }
                if (scan >= available)
                {
                    return 0;
                }
                offset = scan + 1;
            }
            if ((flags & 0x02) != 0)   // FHCRC
            {
                if (offset + 2 > available)
                {
                    return 0;
                }
                offset += 2;
                // 头 CRC16 不校验：与既有 GZip::TryDecompress 一致——真实写入方
                // 极少启用 FHCRC，成员级 CRC32 已覆盖完整性
            }
            headerLength_ = offset;
            return 1;
        }

        /// <summary>尚未消费的输入字节（头阶段/尾部阶段的暂存）。</summary>
        Collections::List<Byte> pending_;
        /// <summary>尾部无关数据（Finish 后非 gzip 的残余）。</summary>
        Collections::List<Byte> trailing_;
        /// <summary>当前成员的 CRC32（增量累计）。</summary>
        Cryptography::Crc32 crc_;
        /// <summary>DEFLATE 增量解码底座。</summary>
        ::ASL::Compression::DeflateDecoder deflate_;
        /// <summary>输出上限（成员开始时按此重建 deflate_）。</summary>
        SizeType deflateLimit_ = static_cast<SizeType>(256) * 1024 * 1024;
        /// <summary>是否严格执行输出上限。</summary>
        bool deflateEnforceLimit_ = true;
        /// <summary>状态机当前状态。</summary>
        GZipDecoderState state_ = GZipDecoderState::NeedHeader;
        /// <summary>已定位的压缩流字节数（完整成员累计）。</summary>
        UInt64 totalConsumed_ = 0;
        /// <summary>累计解压输出字节数。</summary>
        UInt64 totalOutput_ = 0;
        /// <summary>当前成员已消费字节数（头+数据+尾，成员完成时并入 total）。</summary>
        UInt64 memberConsumed_ = 0;
        /// <summary>当前成员喂给 deflate 的字节数。</summary>
        UInt64 memberFed_ = 0;
        /// <summary>当前成员解压输出字节数。</summary>
        UInt64 memberOutput_ = 0;
        /// <summary>当前成员头长度。</summary>
        SizeType headerLength_ = 0;
        /// <summary>已完成成员数。</summary>
        UInt32 members_ = 0;
        /// <summary>最近一个成员的 FNAME。</summary>
        String originalName_;
        /// <summary>最近一次头解析错误。</summary>
        String headerError_;
    };

    // ========================================================================
    //  GZipStream / ZLibStream
    // ========================================================================
    /// <summary>类型 <c>GZipStream</c>：职责与用法见下列公开成员。</summary>
    class GZipStream : public Stream
    {
    private:
        /// <summary>保存 <c>inner</c> 的状态；类型与取值范围见声明。</summary>
        Stream* inner;
        /// <summary>保存 <c>mode</c> 的状态；类型与取值范围见声明。</summary>
        CompressionMode mode;
        /// <summary>保存 <c>level</c> 的状态；类型与取值范围见声明。</summary>
        CompressionLevel level;
        /// <summary>保存 <c>pendingInput</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> pendingInput;
        /// <summary>保存 <c>pendingOutput</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> pendingOutput;
        /// <summary>保存 <c>readPosition</c> 的状态；类型与取值范围见声明。</summary>
        SizeType readPosition;
        /// <summary>保存 <c>finalized</c> 的状态；类型与取值范围见声明。</summary>
        bool finalized;

        /// <summary>提供 <c>EnsureDecompressed</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureDecompressed()
        {
            if (finalized)
            {
                return;
            }
            finalized = true;
            Collections::List<Byte> compressed;
            Byte buffer[8192];
            while (true)
            {
                Int64 read = inner->Read(buffer, sizeof(buffer));
                if (read < 0)
                {
                    Runtime::ThrowHelpers::ThrowIo("Failed to read gzip stream");
                }
                if (read == 0)
                {
                    break;
                }
                compressed.PushRange(buffer, static_cast<SizeType>(read));
            }
            if (compressed.IsEmpty())
            {
                return;
            }
            if (!GZip::TryDecompress(compressed.Data(), compressed.Count(), pendingOutput))
            {
                Runtime::ThrowHelpers::ThrowInvalidData("Invalid gzip stream");
            }
            readPosition = 0;
        }

        /// <summary>提供 <c>FinalizeWrite</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void FinalizeWrite()
        {
            if (finalized)
            {
                return;
            }
            finalized = true;
            Collections::List<Byte> compressed;
            GZip::Compress(pendingInput.Data(), pendingInput.Count(), compressed, level);
            if (!compressed.IsEmpty())
            {
                (void)inner->Write(compressed.Data(), compressed.Count());
            }
            (void)inner->Flush();
            pendingInput.Clear();
        }

    public:
        /// <summary>构造 <c>GZipStream</c>：按参数初始化实例。</summary>
        /// <param name="innerStream">输入参数 <c>innerStream</c>。</param>
        /// <param name="compressionMode">输入参数 <c>compressionMode</c>。</param>
        /// <param name="compressionLevel">输入参数 <c>compressionLevel</c>。</param>
        GZipStream(Stream& innerStream, CompressionMode compressionMode,
                   CompressionLevel compressionLevel = CompressionLevel::Optimal)
            : inner(&innerStream)
            , mode(compressionMode)
            , level(compressionLevel)
            , readPosition(0)
            , finalized(false)
        {}

        /// <summary>提供 <c>~GZipStream</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~GZipStream() override
        {
            if (mode == CompressionMode::Compress)
            {
                try
                {
                    FinalizeWrite();
                }
                catch (...)
                {
                }
            }
        }

        /// <summary>判断当前对象能否执行 <c>CanRead</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanRead() const noexcept override
        {
            return mode == CompressionMode::Decompress;
        }

        /// <summary>判断当前对象能否执行 <c>CanWrite</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override
        {
            return mode == CompressionMode::Compress;
        }

        /// <summary>判断当前对象能否执行 <c>CanSeek</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override
        {
            return false;
        }

        /// <summary>提供 <c>Position</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Position() const override
        {
            return mode == CompressionMode::Decompress ? static_cast<Int64>(readPosition) : -1;
        }

        /// <summary>函数 <c>SetPosition</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  position</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool SetPosition(Int64 /*position*/) override
        {
            return false;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int64 Length() const override
        {
            return -1;
        }

        /// <summary>执行 <c>Read</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Read(void* buffer, SizeType capacity) override
        {
            if (mode != CompressionMode::Decompress)
            {
                return StreamError;
            }
            EnsureDecompressed();
            if (readPosition >= pendingOutput.Count())
            {
                return StreamEnd;
            }
            SizeType available = pendingOutput.Count() - readPosition;
            SizeType count = capacity < available ? capacity : available;
            std::memcpy(buffer, pendingOutput.Data() + readPosition, count);
            readPosition += count;
            return static_cast<Int64>(count);
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Write(const void* buffer, SizeType length) override
        {
            if (mode != CompressionMode::Compress || finalized)
            {
                return StreamError;
            }
            pendingInput.PushRange(static_cast<const Byte*>(buffer), length);
            return static_cast<Int64>(length);
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Flush() override
        {
            if (mode == CompressionMode::Compress)
            {
                FinalizeWrite();
            }
            return true;
        }

        /// <summary>函数 <c>Seek</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  offset</c>。</param>
        /// <param name="arg2">输入参数 <c>int  origin</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Int64 Seek(Int64 /*offset*/, int /*origin*/) override
        {
            return StreamError;
        }
    };

    /// <summary>类型 <c>ZLibStream</c>：职责与用法见下列公开成员。</summary>
    class ZLibStream : public Stream
    {
    private:
        /// <summary>保存 <c>inner</c> 的状态；类型与取值范围见声明。</summary>
        Stream* inner;
        /// <summary>保存 <c>mode</c> 的状态；类型与取值范围见声明。</summary>
        CompressionMode mode;
        /// <summary>保存 <c>level</c> 的状态；类型与取值范围见声明。</summary>
        CompressionLevel level;
        /// <summary>保存 <c>pendingInput</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> pendingInput;
        /// <summary>保存 <c>pendingOutput</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> pendingOutput;
        /// <summary>保存 <c>readPosition</c> 的状态；类型与取值范围见声明。</summary>
        SizeType readPosition;
        /// <summary>保存 <c>finalized</c> 的状态；类型与取值范围见声明。</summary>
        bool finalized;

        /// <summary>提供 <c>EnsureDecompressed</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureDecompressed()
        {
            if (finalized)
            {
                return;
            }
            finalized = true;
            Collections::List<Byte> compressed;
            Byte buffer[8192];
            while (true)
            {
                Int64 read = inner->Read(buffer, sizeof(buffer));
                if (read < 0)
                {
                    Runtime::ThrowHelpers::ThrowIo("Failed to read zlib stream");
                }
                if (read == 0)
                {
                    break;
                }
                compressed.PushRange(buffer, static_cast<SizeType>(read));
            }
            if (compressed.IsEmpty())
            {
                return;
            }
            if (!ZLib::TryDecompress(compressed.Data(), compressed.Count(), pendingOutput))
            {
                Runtime::ThrowHelpers::ThrowInvalidData("Invalid zlib stream");
            }
            readPosition = 0;
        }

        /// <summary>提供 <c>FinalizeWrite</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void FinalizeWrite()
        {
            if (finalized)
            {
                return;
            }
            finalized = true;
            Collections::List<Byte> compressed;
            ZLib::Compress(pendingInput.Data(), pendingInput.Count(), compressed, level);
            if (!compressed.IsEmpty())
            {
                (void)inner->Write(compressed.Data(), compressed.Count());
            }
            (void)inner->Flush();
            pendingInput.Clear();
        }

    public:
        /// <summary>构造 <c>ZLibStream</c>：按参数初始化实例。</summary>
        /// <param name="innerStream">输入参数 <c>innerStream</c>。</param>
        /// <param name="compressionMode">输入参数 <c>compressionMode</c>。</param>
        /// <param name="compressionLevel">输入参数 <c>compressionLevel</c>。</param>
        ZLibStream(Stream& innerStream, CompressionMode compressionMode,
                   CompressionLevel compressionLevel = CompressionLevel::Optimal)
            : inner(&innerStream)
            , mode(compressionMode)
            , level(compressionLevel)
            , readPosition(0)
            , finalized(false)
        {}

        /// <summary>提供 <c>~ZLibStream</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~ZLibStream() override
        {
            if (mode == CompressionMode::Compress)
            {
                try
                {
                    FinalizeWrite();
                }
                catch (...)
                {
                }
            }
        }

        /// <summary>判断当前对象能否执行 <c>CanRead</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanRead() const noexcept override
        {
            return mode == CompressionMode::Decompress;
        }

        /// <summary>判断当前对象能否执行 <c>CanWrite</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override
        {
            return mode == CompressionMode::Compress;
        }

        /// <summary>判断当前对象能否执行 <c>CanSeek</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override
        {
            return false;
        }

        /// <summary>提供 <c>Position</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Position() const override
        {
            return mode == CompressionMode::Decompress ? static_cast<Int64>(readPosition) : -1;
        }

        /// <summary>函数 <c>SetPosition</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  position</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool SetPosition(Int64 /*position*/) override
        {
            return false;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int64 Length() const override
        {
            return -1;
        }

        /// <summary>执行 <c>Read</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Read(void* buffer, SizeType capacity) override
        {
            if (mode != CompressionMode::Decompress)
            {
                return StreamError;
            }
            EnsureDecompressed();
            if (readPosition >= pendingOutput.Count())
            {
                return StreamEnd;
            }
            SizeType available = pendingOutput.Count() - readPosition;
            SizeType count = capacity < available ? capacity : available;
            std::memcpy(buffer, pendingOutput.Data() + readPosition, count);
            readPosition += count;
            return static_cast<Int64>(count);
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Write(const void* buffer, SizeType length) override
        {
            if (mode != CompressionMode::Compress || finalized)
            {
                return StreamError;
            }
            pendingInput.PushRange(static_cast<const Byte*>(buffer), length);
            return static_cast<Int64>(length);
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Flush() override
        {
            if (mode == CompressionMode::Compress)
            {
                FinalizeWrite();
            }
            return true;
        }

        /// <summary>函数 <c>Seek</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  offset</c>。</param>
        /// <param name="arg2">输入参数 <c>int  origin</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Int64 Seek(Int64 /*offset*/, int /*origin*/) override
        {
            return StreamError;
        }
    };
}  // namespace ASL::IO::Compression
