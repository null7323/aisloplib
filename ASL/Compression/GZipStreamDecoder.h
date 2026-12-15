#pragma once

// ============================================================================
//  ASL/Compression/GZipStreamDecoder.h
//  增量 gzip 解压：逐成员校验、DEFLATE 尾部定位与成员串接
// ============================================================================

#include "GZip.h"

#include <functional>
#include <utility>

namespace ASL::Compression
{
    /// <summary>RFC 1952 gzip 解压器：增量接收输入并回调已解出的数据。</summary>
    /// <remarks>
    /// 当前成员头部与尚未完成的 DEFLATE 块会缓冲；块间保留 32 KiB 回溯窗口，CRC/ISIZE
    /// 以常量状态累计。已消费字节在成员进度确认后立即丢弃，因此状态内存与整个
    /// gzip 流长度无关；压缩输入暂存上界为一个未完成 DEFLATE 块 + 最近一次输入切片。
    /// 回调在 DEFLATE 块完成时执行，早于尾部 CRC/ISIZE 验证，接收方须将数据视为暂定；
    /// 回调指针只在本次回调期间有效，需要保留数据时应自行复制。
    /// 直到 IsComplete() 返回 true。回调收到一个非空块而非输入切片；块被拆开或合并
    /// 与输入 Write 的切分方式无关。回调返回 false 会立即进入失败状态。
    /// </remarks>
    class GZipStreamDecoder final
    {
    public:
        /// <summary>构造增量 gzip 解压器。</summary>
        /// <param name="maxOutputBytes">所有成员合计的最大输出量；0 默认表示不限。</param>
        /// <param name="enforceOutputLimit">true 时启用硬上限，令 0 只允许空输出。</param>
        explicit GZipStreamDecoder(SizeType maxOutputBytes = 0, bool enforceOutputLimit = false) noexcept
            : maxOutputBytes_(maxOutputBytes)
            , enforceOutputLimit_(enforceOutputLimit || maxOutputBytes != 0)
            , totalOutput_(0)
            , memberOutput_(0)
            , memberCrc_(0)
            , phase_(Phase::Header)
            , sawMember_(false)
            , complete_(false)
            , failed_(false)
        {}

        /// <summary>输入更多压缩字节，并在 DEFLATE 块完成时回调输出。</summary>
        /// <param name="data">输入切片；size 为 0 时可为 nullptr。</param>
        /// <param name="size">输入字节数。</param>
        /// <param name="onData">接收已解出的非空块；返回 false 中止并使解码器失败。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>输入仍可能构成合法 gzip 时返回 true（包括尚需更多数据）。</returns>
        /// <remarks>回调数据在成员尾部校验前发出。发生校验失败时此前回调无法撤回。</remarks>
        bool Write(const UInt8* data, SizeType size,
                   const std::function<bool(const UInt8*, SizeType)>& onData, String& error)
        {
            error = String();
            if (failed_)
            {
                error = String("GZipStreamDecoder::Write: decoder is in a failed state");
                return false;
            }
            if (!onData)
            {
                error = String("GZipStreamDecoder::Write: data receiver is empty");
                failed_ = true;
                return false;
            }
            if (data == nullptr && size != 0)
            {
                error = String("GZipStreamDecoder::Write: data is null but size is not zero");
                return Fail(error, "GZipStreamDecoder::Write: invalid input buffer");
            }
            if (complete_)
            {
                if (size != 0)
                {
                    error = String("GZipStreamDecoder::Write: bytes follow the last gzip member");
                    return Fail(error, "GZipStreamDecoder::Write: trailing bytes after gzip stream");
                }
                return true;
            }
            if (size != 0)
            {
                buffer_.PushRange(data, size);
            }
            return Drain(onData, false, error);
        }

        /// <summary>声明输入结束；缺失的 DEFLATE 字节、成员尾部或新成员头都会失败。</summary>
        /// <param name="onData">接收最后完成的 DEFLATE 块。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>至少有一个 gzip 成员且所有成员校验通过时返回 true。</returns>
        bool Finish(const std::function<bool(const UInt8*, SizeType)>& onData, String& error)
        {
            error = String();
            if (failed_)
            {
                error = String("GZipStreamDecoder::Finish: decoder is in a failed state");
                return false;
            }
            if (complete_)
            {
                return true;
            }
            if (!onData)
            {
                error = String("GZipStreamDecoder::Finish: data receiver is empty");
                failed_ = true;
                return false;
            }
            if (!Drain(onData, true, error))
            {
                return false;
            }
            if (!complete_)
            {
                error = String("GZipStreamDecoder::Finish: truncated gzip member");
                failed_ = true;
                return false;
            }
            return true;
        }

        /// <summary>是否已结束并校验完所有成员。</summary>
        /// <returns>只有调用 Finish 成功后为 true。</returns>
        [[nodiscard]] bool IsComplete() const noexcept
        {
            return complete_;
        }

        /// <summary>截至当前已回调的解压字节数。</summary>
        /// <returns>所有成员的输出总量。</returns>
        [[nodiscard]] UInt64 TotalOutput() const noexcept
        {
            return totalOutput_;
        }

        /// <summary>当前保留的未解析输入字节数。</summary>
        /// <returns>输入缓冲长度，不包含已经处理的成员数据。</returns>
        [[nodiscard]] SizeType BufferedInput() const noexcept
        {
            return buffer_.Count() + deflate_.BufferedInput();
        }

    private:
        /// <summary>类型 <c>Phase</c>：职责与用法见下列公开成员。</summary>
        enum class Phase : UInt8
        {
            /// <summary>枚举值 <c>Header</c>。</summary>
            Header,
            /// <summary>枚举值 <c>Deflate</c>。</summary>
            Deflate,
            /// <summary>枚举值 <c>Trailer</c>。</summary>
            Trailer
        };

        /// <summary>推进头部 / DEFLATE / 尾部状态，直到需要更多输入或完成。</summary>
        bool Drain(const std::function<bool(const UInt8*, SizeType)>& onData,
                   bool endOfInput, String& error)
        {
            while (!complete_)
            {
                if (phase_ == Phase::Header)
                {
                    if (buffer_.Count() < GZip::HeaderSizeBytes())
                    {
                        if (buffer_.IsEmpty() && endOfInput && sawMember_)
                        {
                            complete_ = true;
                            return true;
                        }
                        if (buffer_.IsEmpty() && endOfInput)
                        {
                            return Fail(error, "GZipStreamDecoder::Finish: stream contains no member");
                        }
                        return NeedMore(endOfInput, error, "GZipStreamDecoder: truncated member header");
                    }
                    if (!GZip::ReadHeader(buffer_.Data(), buffer_.Count(), header_, headerLength_, error))
                    {
                        if (IsIncompleteHeader(error))
                        {
                            error = String();
                            return NeedMore(endOfInput, error, "GZipStreamDecoder: truncated member header");
                        }
                        failed_ = true;
                        return false;
                    }
                    buffer_.RemoveRange(0, static_cast<Int32>(headerLength_));
                    deflate_ = DeflateDecoder(RemainingLimit(), enforceOutputLimit_);
                    memberOutput_ = 0;
                    memberCrc_ = 0;
                    phase_ = Phase::Deflate;
                    continue;
                }

                if (phase_ == Phase::Deflate)
                {
                    const std::function<bool(const UInt8*, SizeType)> updateChecksums =
                        [this, &onData](const UInt8* block, SizeType count)
                        {
                            memberCrc_ = Checksums::Crc32(block, count, memberCrc_);
                            memberOutput_ += static_cast<UInt64>(count);
                            totalOutput_ += static_cast<UInt64>(count);
                            return onData(block, count);
                        };
                    if (!buffer_.IsEmpty())
                    {
                        if (!deflate_.WriteStreaming(buffer_.Data(), buffer_.Count(), updateChecksums, error))
                        {
                            failed_ = true;
                            return false;
                        }
                        buffer_.Clear();
                    }
                    if (!deflate_.IsComplete() && endOfInput &&
                        !deflate_.FinishStreaming(updateChecksums, error))
                    {
                        failed_ = true;
                        return false;
                    }
                    if (!deflate_.IsComplete())
                    {
                        return NeedMore(endOfInput, error, "GZipStreamDecoder: truncated DEFLATE stream");
                    }
                    Collections::List<UInt8> remainder;
                    if (!deflate_.TakeUnconsumedInput(remainder))
                    {
                        return Fail(error, "GZipStreamDecoder: DEFLATE remainder is unavailable");
                    }
                    buffer_ = std::move(remainder);
                    phase_ = Phase::Trailer;
                    continue;
                }

                if (buffer_.Count() < TrailerSize)
                {
                    return NeedMore(endOfInput, error, "GZipStreamDecoder: truncated CRC32/ISIZE trailer");
                }
                const UInt32 expectedCrc = ReadLittleEndian32(buffer_.Data());
                const UInt32 expectedSize = ReadLittleEndian32(buffer_.Data() + 4);
                const UInt32 actualSize = static_cast<UInt32>(memberOutput_ & 0xFFFFFFFFull);
                if (expectedCrc != memberCrc_)
                {
                    error = String("GZipStreamDecoder: CRC-32 mismatch (data corrupted)");
                    failed_ = true;
                    return false;
                }
                if (expectedSize != actualSize)
                {
                    error = String("GZipStreamDecoder: ISIZE mismatch (member length differs)");
                    failed_ = true;
                    return false;
                }
                buffer_.RemoveRange(0, static_cast<Int32>(TrailerSize));
                sawMember_ = true;
                phase_ = Phase::Header;
            }
            return true;
        }

        /// <summary>将 EOF 之前的暂时不够数据转为明确失败。</summary>
        bool NeedMore(bool endOfInput, String& error, const char* message)
        {
            if (!endOfInput)
            {
                error = String();
                return true;
            }
            error = String(message);
            failed_ = true;
            return false;
        }

        /// <summary>记录硬错误，使本对象不可继续使用。</summary>
        bool Fail(String& error, const char* message)
        {
            if (error.IsEmpty())
            {
                error = String(message);
            }
            failed_ = true;
            return false;
        }

        /// <summary>以 gzip 头字段的最短不足错误区分未完整头部和畸形头部。</summary>
        [[nodiscard]] static bool IsIncompleteHeader(const String& error)
        {
            return error == "GZip::ReadHeader: not enough bytes for the fixed header" ||
                   error == "GZip::ReadHeader: truncated FEXTRA length" ||
                   error == "GZip::ReadHeader: FEXTRA length exceeds available bytes" ||
                   error == "GZip::ReadHeader: unterminated FNAME/FCOMMENT field" ||
                   error == "GZip::ReadHeader: truncated FHCRC";
        }

        /// <summary>小端读取 gzip 的 32 位尾部字段。</summary>
        [[nodiscard]] static UInt32 ReadLittleEndian32(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0]) |
                   (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>剩余的总输出额度；在严格 0 上限下仍允许空成员。</summary>
        [[nodiscard]] SizeType RemainingLimit() const noexcept
        {
            if (maxOutputBytes_ == 0)
            {
                return 0;
            }
            if (totalOutput_ >= static_cast<UInt64>(maxOutputBytes_))
            {
                return 0;
            }
            return maxOutputBytes_ - static_cast<SizeType>(totalOutput_);
        }

        Collections::List<UInt8> buffer_;
        GZipHeader header_;
        DeflateDecoder deflate_;
        SizeType maxOutputBytes_;
        bool enforceOutputLimit_;
        UInt64 totalOutput_;
        UInt64 memberOutput_;
        UInt32 memberCrc_;
        SizeType headerLength_ = 0;
        Phase phase_;
        bool sawMember_;
        bool complete_;
        bool failed_;
        static constexpr SizeType FixedHeaderSize = 10;
        static constexpr SizeType TrailerSize = 8;
    };
}  // namespace ASL::Compression
