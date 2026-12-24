#pragma once

// ============================================================================
//  ASL/IO/Compression/ZipStreamReader.h
//  流式 ZIP 读取器：按条目逐段解压，不把整个归档读进内存
//
//  与 ZipArchive 的关系
//  --------------------------------------------------------------------------
//  ZipArchive 在 Read 模式下把整份归档读入 List，再解析中央目录；本读取器要求输入流
//  可定位（Length/Position/SetPosition），只在内存中保留：
//  * 归档尾部至多 128 KiB（用于定位 EOCD / ZIP64 EOCD / locator）；
//  * 每条目录项约 100 字节的元数据；
//  * 当前条目的 4 KiB 输入块与已解出但尚未交付的缓冲。
//  对几 GB 的归档，这两者的峰值内存差距是数量级的。
//
//  流程
//  --------------------------------------------------------------------------
//  Open 从尾部找 EOCD（必要时用 ZIP64 EOCD + locator 还原真实条目数/目录位置），
//  再按中央目录逐条读出元数据。OpenEntry 定位到本地头、跳过变长字段后开始解压；
//  Read 按调用方给的容量增量交付，CloseEntry 校验 CRC-32 与两个长度字段。
//  未读完就 CloseEntry 时直接按压缩尺寸跳过，不校验 CRC（调用方明确放弃了内容）。
//
//  失败语义
//  --------------------------------------------------------------------------
//  bool 入口返回 false 并写 error；Read 返回交付字节数，0 表示条目读完，负数
//  （<c>StreamError</c>）表示失败并写 error。目录项里声明的尺寸/偏移在用于 seek
//  之前都会与归档总长度比较，避免损坏的 zip 把读指针甩到流外。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Compression/Deflate.h"
#include "../../Compression/DeflateStream.h"
#include "../../Core/Types.h"
#include "../../String.h"
#include "../Stream.h"
#include "Zip.h"

#include <cstring>

namespace ASL::IO::Compression
{
    // ========================================================================
    //  ZipStreamReader
    // ========================================================================
    /// <summary>流式 ZIP 读取器。</summary>
    /// <remarks>
    /// 输入流必须可读、可查询长度、可定位；不支持加密条目与分卷归档。
    /// 目录项复用 <c>ZipArchiveEntry</c>，因此调用方熟悉的字段（FullName/Length/
    /// Crc32Value/LocalHeaderOffset 等）不用重新学一套。
    /// </remarks>
    class ZipStreamReader final
    {
    public:
        /// <summary>绑定输入流。</summary>
        /// <param name="input">可定位的输入流，必须活得比本对象长。</param>
        explicit ZipStreamReader(Stream& input) noexcept
            : input_(input)
            , totalLength_(0)
            , opened_(false)
            , active_(false)
            , currentIndex_(0)
            , payloadOffset_(0)
            , compressedRemaining_(0)
            , uncompressedRemaining_(0)
            , produced_(0)
            , crc_(0)
            , decodedOffset_(0)
            , skipped_(false)
        {}

        /// <summary>禁用拷贝。</summary>
        ZipStreamReader(const ZipStreamReader&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ZipStreamReader&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ZipStreamReader& operator=(const ZipStreamReader&) = delete;

        /// <summary>定位并解析中央目录。</summary>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>找到合法 EOCD 且目录完整时返回 true。</returns>
        /// <remarks>
        /// EOCD 的注释长度参与校验（必须正好填满尾部剩余字节）：只按签名扫描会
        /// 把"文件注释里恰好含 EOCD 签名"的归档认错位置，这类误判在没有 ZIP64
        /// 时往往还能"碰巧解开"，一旦尺寸不对照就变成难以解释的乱码。
        /// </remarks>
        bool Open(String& error)
        {
            error = String();
            entries_.Clear();
            opened_ = false;

            const Int64 length = input_.Length();
            if (length < 22)
            {
                error = String("ZipStreamReader::Open: input is too short for an EOCD record");
                return false;
            }
            totalLength_ = static_cast<UInt64>(length);

            const SizeType tailSize = static_cast<SizeType>(
                (totalLength_ < MaxTailBytes) ? totalLength_ : MaxTailBytes);
            if (!Seek(totalLength_ - tailSize, error))
            {
                return false;
            }
            Collections::List<Byte> tail(tailSize);
            if (!ReadExact(tail.Data(), tail.Count(), error))
            {
                return false;
            }

            SizeType eocdRelative = 0;
            bool found = false;
            for (SizeType offset = tail.Count() - 22; ; --offset)
            {
                if (Implementation::ReadUInt32(tail.Data() + offset) ==
                    Implementation::ZipEndOfCentralDirectorySignature)
                {
                    const UInt16 commentLength = Implementation::ReadUInt16(tail.Data() + offset + 20);
                    if (static_cast<SizeType>(commentLength) == tail.Count() - offset - 22)
                    {
                        eocdRelative = offset;
                        found = true;
                        break;
                    }
                }
                if (offset == 0)
                {
                    break;
                }
            }
            if (!found)
            {
                error = String("ZipStreamReader::Open: end of central directory not found");
                return false;
            }

            const UInt64 eocdOffset = totalLength_ - tailSize + eocdRelative;
            const Byte* eocd = tail.Data() + eocdRelative;
            UInt64 entryCount = Implementation::ReadUInt16(eocd + 10);
            UInt64 directorySize = Implementation::ReadUInt32(eocd + 12);
            UInt64 directoryOffset = Implementation::ReadUInt32(eocd + 16);

            if (entryCount == Implementation::Zip16Sentinel ||
                directorySize == Implementation::Zip32Sentinel ||
                directoryOffset == Implementation::Zip32Sentinel)
            {
                // ZIP64：locator 紧挨 EOCD 之前，给出 ZIP64 EOCD 的绝对偏移。
                if (eocdOffset < 20 || eocdRelative < 20)
                {
                    error = String("ZipStreamReader::Open: truncated ZIP64 locator");
                    return false;
                }
                const Byte* locator = tail.Data() + eocdRelative - 20;
                if (Implementation::ReadUInt32(locator) !=
                    Implementation::Zip64EndOfCentralDirectoryLocatorSignature)
                {
                    error = String("ZipStreamReader::Open: ZIP64 locator signature mismatch");
                    return false;
                }
                const UInt64 zip64Offset = Implementation::ReadUInt64(locator + 8);
                if (zip64Offset > totalLength_ || totalLength_ - zip64Offset < 56)
                {
                    error = String("ZipStreamReader::Open: ZIP64 EOCD offset is out of range");
                    return false;
                }
                Collections::List<Byte> record(56);
                if (!Seek(zip64Offset, error) || !ReadExact(record.Data(), record.Count(), error))
                {
                    return false;
                }
                if (Implementation::ReadUInt32(record.Data()) !=
                    Implementation::Zip64EndOfCentralDirectorySignature)
                {
                    error = String("ZipStreamReader::Open: ZIP64 EOCD signature mismatch");
                    return false;
                }
                entryCount = Implementation::ReadUInt64(record.Data() + 32);
                directorySize = Implementation::ReadUInt64(record.Data() + 40);
                directoryOffset = Implementation::ReadUInt64(record.Data() + 48);
            }

            if (directoryOffset > totalLength_ || directorySize > totalLength_ - directoryOffset)
            {
                error = String("ZipStreamReader::Open: central directory lies outside the stream");
                return false;
            }
            if (entryCount > directorySize / 46u)
            {
                error = String("ZipStreamReader::Open: entry count exceeds the directory size");
                return false;
            }

            if (!Seek(directoryOffset, error))
            {
                return false;
            }
            for (UInt64 index = 0; index < entryCount; ++index)
            {
                Collections::List<Byte> header(46);
                if (!ReadExact(header.Data(), header.Count(), error))
                {
                    return false;
                }
                if (Implementation::ReadUInt32(header.Data()) !=
                    Implementation::ZipCentralHeaderSignature)
                {
                    error = String("ZipStreamReader::Open: bad central directory signature");
                    return false;
                }

                const UInt16 flags = Implementation::ReadUInt16(header.Data() + 8);
                const UInt16 method = Implementation::ReadUInt16(header.Data() + 10);
                const UInt16 time = Implementation::ReadUInt16(header.Data() + 12);
                const UInt16 date = Implementation::ReadUInt16(header.Data() + 14);
                const UInt32 crc = Implementation::ReadUInt32(header.Data() + 16);
                const UInt32 compressed32 = Implementation::ReadUInt32(header.Data() + 20);
                const UInt32 uncompressed32 = Implementation::ReadUInt32(header.Data() + 24);
                const UInt16 nameLength = Implementation::ReadUInt16(header.Data() + 28);
                const UInt16 extraLength = Implementation::ReadUInt16(header.Data() + 30);
                const UInt16 commentLength = Implementation::ReadUInt16(header.Data() + 32);
                const UInt16 diskStart = Implementation::ReadUInt16(header.Data() + 34);
                const UInt32 offset32 = Implementation::ReadUInt32(header.Data() + 42);
                const SizeType variable = static_cast<SizeType>(nameLength) + extraLength + commentLength;
                if (variable > totalLength_)
                {
                    error = String("ZipStreamReader::Open: central directory variable fields are too long");
                    return false;
                }

                Collections::List<Byte> variableData(variable);
                if (!ReadExact(variableData.Data(), variableData.Count(), error))
                {
                    return false;
                }

                ZipArchiveEntry entry;
                entry.Flags = flags;
                entry.CompressionMethod = method;
                entry.LastWriteTime = time;
                entry.LastWriteDate = date;
                entry.Crc32Value = crc;
                entry.FullName = String(reinterpret_cast<const char*>(variableData.Data()), nameLength);
                entry.CompressedLength = compressed32;
                entry.Length = uncompressed32;
                entry.LocalHeaderOffset = offset32;

                const bool needUncompressed = uncompressed32 == Implementation::Zip32Sentinel;
                const bool needCompressed = compressed32 == Implementation::Zip32Sentinel;
                const bool needOffset = offset32 == Implementation::Zip32Sentinel;
                const bool needDisk = diskStart == Implementation::Zip16Sentinel;
                if (needUncompressed || needCompressed || needOffset || needDisk)
                {
                    UInt32 disk = 0;
                    if (extraLength == 0 ||
                        !Implementation::TryReadZip64Extra(variableData.Data() + nameLength, extraLength,
                                                           needUncompressed, needCompressed, needOffset,
                                                           needDisk, entry.Length, entry.CompressedLength,
                                                           entry.LocalHeaderOffset, disk))
                    {
                        error = String("ZipStreamReader::Open: missing or malformed ZIP64 extra field");
                        return false;
                    }
                }
                if (entry.LocalHeaderOffset > totalLength_)
                {
                    error = String("ZipStreamReader::Open: local header offset is out of range");
                    return false;
                }
                if (method != 0 && method != 8)
                {
                    error = String("ZipStreamReader::Open: unsupported compression method");
                    return false;
                }
                entries_.Add(entry);
            }

            opened_ = true;
            return true;
        }

        /// <summary>中央目录中的条目数。</summary>
        /// <returns>必须先成功调用 <c>Open</c>。</returns>
        [[nodiscard]] SizeType EntryCount() const noexcept
        {
            return entries_.Count();
        }

        /// <summary>按下标取目录项。</summary>
        /// <param name="index">0 ~ <c>EntryCount() - 1</c>。</param>
        /// <returns>目录项引用；越界时行为未定义，调用方应先检查下标。</returns>
        [[nodiscard]] const ZipArchiveEntry& EntryAt(SizeType index) const noexcept
        {
            return entries_[index];
        }

        /// <summary>按完整路径查条目。</summary>
        /// <param name="fullName">归档内路径。</param>
        /// <returns>找到返回指针，否则返回 nullptr。</returns>
        [[nodiscard]] const ZipArchiveEntry* FindEntry(const String& fullName) const
        {
            const SizeType entries_Count = entries_.Count();
            for (SizeType index = 0; index < entries_Count; ++index)
            {
                if (entries_[index].FullName == fullName)
                {
                    return &entries_[index];
                }
            }
            return nullptr;
        }

        /// <summary>开始读取一个条目。</summary>
        /// <param name="index">条目下标。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>定位到本地数据区且能开始解压时返回 true。</returns>
        /// <remarks>
        /// 上一个条目必须先 <c>CloseEntry</c>。本地头里的 CRC/尺寸在 bit-3 归档中是
        /// 占位值，因此这里只用它校验签名与变长字段长度，真正的尺寸一律取中央目录。
        /// </remarks>
        bool OpenEntry(SizeType index, String& error)
        {
            error = String();
            if (!opened_)
            {
                error = String("ZipStreamReader::OpenEntry: archive is not open");
                return false;
            }
            if (active_)
            {
                error = String("ZipStreamReader::OpenEntry: previous entry is still open");
                return false;
            }
            if (index >= entries_.Count())
            {
                error = String("ZipStreamReader::OpenEntry: entry index is out of range");
                return false;
            }

            const ZipArchiveEntry& entry = entries_[index];
            if (!Seek(entry.LocalHeaderOffset, error))
            {
                return false;
            }
            Collections::List<Byte> header(30);
            if (!ReadExact(header.Data(), header.Count(), error))
            {
                return false;
            }
            if (Implementation::ReadUInt32(header.Data()) !=
                Implementation::ZipLocalHeaderSignature)
            {
                error = String("ZipStreamReader::OpenEntry: bad local header signature");
                return false;
            }
            const UInt16 nameLength = Implementation::ReadUInt16(header.Data() + 26);
            const UInt16 extraLength = Implementation::ReadUInt16(header.Data() + 28);
            const UInt64 dataOffset = entry.LocalHeaderOffset + 30u + nameLength + extraLength;
            if (dataOffset > totalLength_ || entry.CompressedLength > totalLength_ - dataOffset)
            {
                error = String("ZipStreamReader::OpenEntry: entry data lies outside the stream");
                return false;
            }

            currentIndex_ = index;
            payloadOffset_ = dataOffset;
            compressedRemaining_ = entry.CompressedLength;
            uncompressedRemaining_ = entry.Length;
            produced_ = 0;
            crc_ = 0;
            decoded_.Clear();
            decodedOffset_ = 0;
            skipped_ = false;
            decoder_ = ::ASL::Compression::DeflateDecoder(0);
            active_ = true;
            return Seek(dataOffset, error);
        }

        /// <summary>从当前条目读取数据。</summary>
        /// <param name="buffer">目标缓冲。</param>
        /// <param name="capacity">最多读取的字节数。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>正数=实际字节数，0=条目已读完，负数=失败。</returns>
        /// <remarks>
        /// 对 DEFLATE 条目，输入按 4 KiB 分片喂给增量解码器；解压结果先落在内部缓冲，
        /// 再按本调用的容量交付，因此 <paramref name="capacity"/> 很小时也不会丢数据。
        /// </remarks>
        Int64 Read(void* buffer, SizeType capacity, String& error)
        {
            error = String();
            if (!active_ || skipped_)
            {
                error = String("ZipStreamReader::Read: no entry is open");
                return StreamError;
            }
            if (buffer == nullptr && capacity != 0)
            {
                error = String("ZipStreamReader::Read: buffer is null but capacity is not zero");
                return StreamError;
            }
            if (capacity == 0 || uncompressedRemaining_ == 0)
            {
                return StreamEnd;
            }

            Byte* destination = static_cast<Byte*>(buffer);
            SizeType delivered = 0;
            while (delivered < capacity && uncompressedRemaining_ > 0)
            {
                if (decodedOffset_ >= decoded_.Count())
                {
                    decoded_.Clear();
                    decodedOffset_ = 0;
                    if (compressedRemaining_ == 0)
                    {
                        error = String("ZipStreamReader::Read: compressed data ended before the entry size");
                        return StreamError;
                    }
                    const SizeType chunk = (compressedRemaining_ < InputChunkSize)
                        ? static_cast<SizeType>(compressedRemaining_)
                        : InputChunkSize;
                    Byte input[InputChunkSize];
                    if (!ReadExact(input, chunk, error))
                    {
                        return StreamError;
                    }
                    compressedRemaining_ -= chunk;

                    const ZipArchiveEntry& entry = entries_[currentIndex_];
                    if (entry.CompressionMethod == 0)
                    {
                        decoded_.PushRange(input, chunk);
                    }
                    else
                    {
                        if (!decoder_.Write(input, chunk, decoded_, error))
                        {
                            return StreamError;
                        }
                        if (decoder_.IsComplete() && compressedRemaining_ != 0)
                        {
                            error = String("ZipStreamReader::Read: decoder finished before the declared size");
                            return StreamError;
                        }
                    }
                }

                const SizeType available = decoded_.Count() - decodedOffset_;
                const SizeType step = (available < capacity - delivered) ? available : (capacity - delivered);
                const SizeType limit = (step < static_cast<SizeType>(uncompressedRemaining_))
                    ? step
                    : static_cast<SizeType>(uncompressedRemaining_);
                std::memcpy(destination + delivered, decoded_.Data() + decodedOffset_, limit);
                decodedOffset_ += limit;
                delivered += limit;
                produced_ += static_cast<UInt64>(limit);
                uncompressedRemaining_ -= static_cast<UInt64>(limit);
                crc_ = ::ASL::Compression::Checksums::Crc32(destination + delivered - limit,
                                                             limit, crc_);
            }
            return static_cast<Int64>(delivered);
        }

        /// <summary>结束当前条目并校验 CRC-32 与长度。</summary>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>校验通过（或明确跳过未读内容）时返回 true。</returns>
        /// <remarks>
        /// 未读完时按中央目录声明的压缩尺寸直接定位到下一条目，不做 CRC 校验：
        /// 调用方已经放弃内容，强行解码只会浪费时间。完全读完的条目则必须同时满足
        /// 两个长度一致与 CRC 一致，否则返回 false——"能解出来但内容不可信"比报错更糟。
        /// </remarks>
        bool CloseEntry(String& error)
        {
            error = String();
            if (!active_)
            {
                return true;
            }
            const ZipArchiveEntry& entry = entries_[currentIndex_];
            if (uncompressedRemaining_ != 0)
            {
                // 只要还有没交付的原始字节就算"放弃内容"：压缩字节可能已经被 decoder
                // 一次性吃完了（compressedRemaining_ == 0），但输出只交付了一小段。
                if (!Seek(payloadOffset_ + entry.CompressedLength, error))
                {
                    return false;
                }
                active_ = false;
                skipped_ = true;
                return true;
            }

            if (compressedRemaining_ != 0)
            {
                error = String("ZipStreamReader::CloseEntry: compressed data is incomplete");
                return false;
            }
            if (produced_ != entry.Length || crc_ != entry.Crc32Value)
            {
                error = String("ZipStreamReader::CloseEntry: CRC-32 or length mismatch");
                return false;
            }
            active_ = false;
            return true;
        }

        /// <summary>当前是否打开了条目。</summary>
        /// <returns>已 <c>OpenEntry</c> 且未 <c>CloseEntry</c> 时为 true。</returns>
        [[nodiscard]] bool HasOpenEntry() const noexcept
        {
            return active_;
        }

        /// <summary>最近一次关闭是否跳过了未读内容。</summary>
        /// <returns>跳过时返回 true，表示那次没有做 CRC 校验。</returns>
        [[nodiscard]] bool LastEntrySkipped() const noexcept
        {
            return skipped_;
        }

    private:
        /// <summary>EOCD 扫描的尾部窗口上限。</summary>
        static constexpr SizeType MaxTailBytes = 128u * 1024u;
        /// <summary>每次喂给增量解码器的压缩字节数。</summary>
        static constexpr SizeType InputChunkSize = 4096u;

        /// <summary>定位到绝对偏移。</summary>
        /// <param name="offset">归档内绝对偏移。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>定位成功返回 true。</returns>
        bool Seek(UInt64 offset, String& error)
        {
            if (offset > totalLength_ || offset > static_cast<UInt64>(0x7FFFFFFFFFFFFFFFull))
            {
                error = String("ZipStreamReader: seek offset is out of range");
                return false;
            }
            if (!input_.SetPosition(static_cast<Int64>(offset)))
            {
                error = String("ZipStreamReader: underlying stream cannot seek");
                return false;
            }
            return true;
        }

        /// <summary>读满指定字节数。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="size">字节数。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>全部读到返回 true；提前到末尾或读失败返回 false。</returns>
        bool ReadExact(Byte* destination, SizeType size, String& error)
        {
            SizeType done = 0;
            while (done < size)
            {
                const Int64 got = input_.Read(destination + done, size - done);
                if (got <= 0)
                {
                    error = String("ZipStreamReader: unexpected end of stream");
                    return false;
                }
                done += static_cast<SizeType>(got);
            }
            return true;
        }

        /// <summary>输入流，不拥有。</summary>
        Stream& input_;
        /// <summary>归档总长度。</summary>
        UInt64 totalLength_;
        /// <summary>目录是否已解析。</summary>
        bool opened_;
        /// <summary>是否有打开的条目。</summary>
        bool active_;
        /// <summary>当前条目的目录下标。</summary>
        SizeType currentIndex_;
        /// <summary>当前条目的数据区起点。</summary>
        UInt64 payloadOffset_;
        /// <summary>当前条目尚未读取的压缩字节数。</summary>
        UInt64 compressedRemaining_;
        /// <summary>当前条目尚未交付的原始字节数。</summary>
        UInt64 uncompressedRemaining_;
        /// <summary>已经交付的字节数。</summary>
        UInt64 produced_;
        /// <summary>运行中的 CRC-32。</summary>
        UInt32 crc_;
        /// <summary>已解出但尚未交付的数据。</summary>
        Collections::List<Byte> decoded_;
        /// <summary><c>decoded_</c> 的读取游标。</summary>
        SizeType decodedOffset_;
        /// <summary>最近一次关闭是否跳过了内容。</summary>
        bool skipped_;
        /// <summary>目录项。</summary>
        Collections::List<ZipArchiveEntry> entries_;
        /// <summary>当前条目的增量解码器。</summary>
        ::ASL::Compression::DeflateDecoder decoder_;
    };
}  // namespace ASL::IO::Compression
