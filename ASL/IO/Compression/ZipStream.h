#pragma once

// ============================================================================
//  ASL/IO/Compression/ZipStream.h
//  流式 ZIP 写入器：不把归档攒在内存里，条目数据边收边写
//
//  与 ZipArchive 的关系
//  --------------------------------------------------------------------------
//  ZipArchive 的 Create 模式把每个条目的内容先攒进 List，再一次性 ToBytes()；
//  对几百 MB 的日志或下载内容，峰值内存等于整个归档。本写入器只保留两类小状态：
//  一个 32 KiB 窗口的 DEFLATE 编码器，以及每个条目的一行目录元数据（约 100 字节）。
//  产物使用 bit-3 data descriptor：本地头里的 CRC/尺寸先填 0，条目写完后再补描述符，
//  因此不需要回头 seek 本地头——网络流、管道这种不可回退的目标也能写。
//  用 ZipArchive::OpenFromMemory 读回本写入器的产物是主要的格式正确性验证路径。
//
//  ZIP64 策略
//  --------------------------------------------------------------------------
//  条目的最终大小在 BeginEntry 时未知，本地头无法"猜"要不要 ZIP64。这里提供显式的
//  <paramref name="zip64"/> 开关：预计单个条目超过 4 GiB 时传 true，写入 ZIP64
//  额外字段占位与 64 位描述符；否则用 32 位字段。目录条目数/偏移超过 16/32 位
//  范围时 Finish 自动升级为 ZIP64 EOCD + locator，无需调用方干预。
//
//  失败语义
//  --------------------------------------------------------------------------
//  底层 Stream::Write 返回非正数即视为失败（返回 false 并写 error）。已写出的字节
//  无法撤回，与 .NET 的 ZipArchive 一样：失败后请丢弃这条流，不要继续 Write。
// ============================================================================

#include "../../Collections/Dictionary.h"
#include "../../Collections/List.h"
#include "../../Compression/Deflate.h"
#include "../../Compression/DeflateStream.h"
#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Time/DateTime.h"
#include "../Stream.h"
#include "Zip.h"

namespace ASL::IO::Compression
{
    /// <summary>ZIP 条目的目录元数据（写中央目录时使用）。</summary>
    /// <remarks>
    /// 不保存条目内容：内容在本地头之后已经写给内层流了。这里只保留解压端定位与
    /// 校验所需的字段，所以即使是几万个条目，内存也只是线性增长的元数据。
    /// </remarks>
    struct ZipStreamEntry final
    {
        /// <summary>归档内的路径名（按 UTF-8 字节写出）。</summary>
        String FullName;
        /// <summary>DOS 格式时间（1980 纪元）。</summary>
        UInt16 DosTime = 0;
        /// <summary>DOS 格式日期。</summary>
        UInt16 DosDate = 0;
        /// <summary>通用位标志：bit-3 数据描述符、bit-11 UTF-8 名称。</summary>
        UInt16 Flags = 0;
        /// <summary>压缩方法：0 = stored、8 = DEFLATE。</summary>
        UInt16 Method = 0;
        /// <summary>CRC-32/ISO-HDLC。</summary>
        UInt32 Crc32Value = 0;
        /// <summary>压缩后字节数。</summary>
        UInt64 CompressedLength = 0;
        /// <summary>原始字节数。</summary>
        UInt64 UncompressedLength = 0;
        /// <summary>本地头相对归档起点的偏移。</summary>
        UInt64 LocalHeaderOffset = 0;
        /// <summary>该条目是否使用 ZIP64 字段。</summary>
        bool Zip64 = false;
    };

    // ========================================================================
    //  ZipStreamWriter
    // ========================================================================
    /// <summary>流式 ZIP 写入器。</summary>
    /// <remarks>
    /// 典型用法：<c>BeginEntry(name)</c> → 多次 <c>Write</c> → <c>EndEntry</c>，
    /// 重复若干次，最后 <c>Finish</c> 写中央目录。对象不接管内层流。
    /// 条目名不做路径规范化（保留调用方给的斜杠与大小写），但会拒绝重复名称——
    /// 重复的中央目录项会让多数解压工具只取最后一个，属于静默数据丢失。
    /// </remarks>
    class ZipStreamWriter final
    {
    public:
        /// <summary>构造写入器。</summary>
        /// <param name="output">目标流，必须可写；调用期间不要移动写位置。</param>
        explicit ZipStreamWriter(Stream& output)
            : output_(output)
            , offset_(0)
            , encoder_(::ASL::Compression::DeflateLevel::Default,
                       ::ASL::Compression::DeflateEncoder::DefaultBlockSize)
            , crc_(0)
            , entryCompressed_(0)
            , entryUncompressed_(0)
            , active_(false)
            , finished_(false)
        {
            offset_ = static_cast<UInt64>(output_.Position() > 0 ? output_.Position() : 0);
        }

        /// <summary>禁用拷贝。</summary>
        ZipStreamWriter(const ZipStreamWriter&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ZipStreamWriter&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ZipStreamWriter& operator=(const ZipStreamWriter&) = delete;

        /// <summary>开始一个新条目。</summary>
        /// <param name="fullName">归档内路径名；UTF-8 字符串，不能为空。</param>
        /// <param name="compress">true 用 DEFLATE；false 原样存储。</param>
        /// <param name="zip64">是否用 ZIP64 本地头/描述符（预计条目超过 4 GiB 时置 true）。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>可以开始新条目时返回 true。</returns>
        /// <remarks>
        /// 压缩条目即使最终"越压越大"也不会退回 stored：流式写入无法回头改写已经
        /// 写出的本地头方法字段。若数据已知不可压缩，请直接传 <paramref name="compress"/>=false。
        /// </remarks>
        bool BeginEntry(const String& fullName, bool compress, bool zip64, String& error)
        {
            error = String();
            if (finished_)
            {
                error = String("ZipStreamWriter::BeginEntry: archive is already finished");
                return false;
            }
            if (active_)
            {
                error = String("ZipStreamWriter::BeginEntry: previous entry is still open");
                return false;
            }
            if (fullName.IsEmpty())
            {
                error = String("ZipStreamWriter::BeginEntry: entry name is empty");
                return false;
            }
            if (fullName.Length() > 0xFFFFu)
            {
                error = String("ZipStreamWriter::BeginEntry: entry name is longer than 65535 bytes");
                return false;
            }
            if (nameIndex_.Contains(fullName))
            {
                error = String("ZipStreamWriter::BeginEntry: duplicate entry name");
                return false;
            }

            ZipStreamEntry entry;
            entry.FullName = fullName;
            entry.Method = compress ? 8u : 0u;
            entry.Zip64 = zip64;
            entry.Flags = DataDescriptorFlag | Utf8Flag;
            Implementation::ToDosDateTime(Time::DateTime::Now(), entry.DosTime, entry.DosDate);
            entry.LocalHeaderOffset = offset_;

            Collections::List<Byte> header;
            Implementation::WriteUInt32(header, Implementation::ZipLocalHeaderSignature);
            Implementation::WriteUInt16(header, zip64 ? 45u : 20u);
            Implementation::WriteUInt16(header, entry.Flags);
            Implementation::WriteUInt16(header, entry.Method);
            Implementation::WriteUInt16(header, entry.DosTime);
            Implementation::WriteUInt16(header, entry.DosDate);
            Implementation::WriteUInt32(header, 0u);   // CRC：由描述符补
            Implementation::WriteUInt32(header, 0u);   // 压缩尺寸：由描述符补
            Implementation::WriteUInt32(header, 0u);   // 原始尺寸：由描述符补
            const UInt16 nameLength = static_cast<UInt16>(fullName.Length());
            Implementation::WriteUInt16(header, nameLength);
            Implementation::WriteUInt16(header, zip64 ? 20u : 0u);
            header.PushRange(reinterpret_cast<const Byte*>(fullName.Data()), fullName.Length());
            if (zip64)
            {
                // 本地头里的 ZIP64 额外字段同样是占位：bit-3 置位后以描述符为准。
                Implementation::WriteUInt16(header, Implementation::Zip64ExtraFieldId);
                Implementation::WriteUInt16(header, 16u);
                Implementation::WriteUInt64(header, 0u);
                Implementation::WriteUInt64(header, 0u);
            }
            if (!Emit(header.Data(), header.Count(), error))
            {
                return false;
            }

            nameIndex_[fullName] = entries_.Count();
            entries_.Add(entry);
            active_ = true;
            crc_ = 0;
            entryCompressed_ = 0;
            entryUncompressed_ = 0;
            encoder_ = ::ASL::Compression::DeflateEncoder(
                ::ASL::Compression::DeflateLevel::Default,
                ::ASL::Compression::DeflateEncoder::DefaultBlockSize);
            return true;
        }

        /// <summary>写入当前条目的原始数据。</summary>
        /// <param name="data">源数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 每个分片都先经过 DEFLATE 编码器；编码器吐出的字节立刻写给内层流，不在
        /// 这里缓存整块。CRC 只在分片被接受后累计，避免"CRC 算了但数据没写"的错位。
        /// </remarks>
        bool Write(const void* data, SizeType size, String& error)
        {
            error = String();
            if (!active_ || finished_)
            {
                error = String("ZipStreamWriter::Write: no entry is open");
                return false;
            }
            if (data == nullptr && size != 0)
            {
                error = String("ZipStreamWriter::Write: data is null but size is not zero");
                return false;
            }
            if (size == 0)
            {
                return true;
            }

            const auto* bytes = static_cast<const Byte*>(data);
            ZipStreamEntry& entry = entries_[entries_.Count() - 1];
            if (entry.Method == 8u)
            {
                Collections::List<Byte> compressed;
                if (!encoder_.Write(bytes, size, compressed, error))
                {
                    return false;
                }
                if (compressed.Count() != 0 && !Emit(compressed.Data(), compressed.Count(), error))
                {
                    return false;
                }
                entryCompressed_ += static_cast<UInt64>(compressed.Count());
            }
            else
            {
                if (!Emit(bytes, size, error))
                {
                    return false;
                }
                entryCompressed_ += static_cast<UInt64>(size);
            }

            crc_ = ::ASL::Compression::Checksums::Crc32(bytes, size, crc_);
            entryUncompressed_ += static_cast<UInt64>(size);
            return true;
        }

        /// <summary>结束当前条目并写出数据描述符。</summary>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 描述符带 0x08074B50 签名（部分解压器依赖它）。ZIP64 条目用 8 字节尺寸，
        /// 其它用 4 字节；这一位必须与本地头里的 ZIP64 额外字段一致，否则解压端
        /// 会把描述符的高 4 字节当作下一个本地头签名。
        /// </remarks>
        bool EndEntry(String& error)
        {
            error = String();
            if (!active_ || finished_)
            {
                error = String("ZipStreamWriter::EndEntry: no entry is open");
                return false;
            }
            ZipStreamEntry& entry = entries_[entries_.Count() - 1];
            if (entry.Method == 8u)
            {
                Collections::List<Byte> compressed;
                if (!encoder_.Finish(compressed, error))
                {
                    return false;
                }
                if (compressed.Count() != 0 && !Emit(compressed.Data(), compressed.Count(), error))
                {
                    return false;
                }
                entryCompressed_ += static_cast<UInt64>(compressed.Count());
            }

            entry.Crc32Value = crc_;
            entry.CompressedLength = entryCompressed_;
            entry.UncompressedLength = entryUncompressed_;

            Collections::List<Byte> descriptor;
            Implementation::WriteUInt32(descriptor, 0x08074B50u);
            Implementation::WriteUInt32(descriptor, crc_);
            if (entry.Zip64)
            {
                Implementation::WriteUInt64(descriptor, entryCompressed_);
                Implementation::WriteUInt64(descriptor, entryUncompressed_);
            }
            else
            {
                // 走 32 位路径时尺寸必须真的装得下，不能静默截断。
                if (entryCompressed_ > Implementation::Zip32Sentinel ||
                    entryUncompressed_ > Implementation::Zip32Sentinel)
                {
                    error = String("ZipStreamWriter::EndEntry: entry exceeds 4 GiB but was not declared ZIP64");
                    return false;
                }
                Implementation::WriteUInt32(descriptor, static_cast<UInt32>(entryCompressed_));
                Implementation::WriteUInt32(descriptor, static_cast<UInt32>(entryUncompressed_));
            }
            if (!Emit(descriptor.Data(), descriptor.Count(), error))
            {
                return false;
            }

            active_ = false;
            return true;
        }

        /// <summary>写中央目录与 EOCD，结束归档。</summary>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 幂等。条目数超过 65535、目录尺寸或偏移超过 4 GiB 时自动写 ZIP64 EOCD +
        /// locator，并在传统 EOCD 的对应字段填哨兵值——只写 ZIP64 结构而忘了哨兵
        /// EOCD，很多工具会直接判定"不是 zip 文件"。
        /// </remarks>
        bool Finish(String& error)
        {
            error = String();
            if (finished_)
            {
                return true;
            }
            if (active_ && !EndEntry(error))
            {
                return false;
            }

            const UInt64 directoryOffset = offset_;
            Collections::List<Byte> directory;
            for (SizeType index = 0; index < entries_.Count(); ++index)
            {
                const ZipStreamEntry& entry = entries_[index];
                const UInt16 nameLength = static_cast<UInt16>(entry.FullName.Length());
                const bool needOffset64 = entry.LocalHeaderOffset > Implementation::Zip32Sentinel;
                const bool needZip64Extra = entry.Zip64 || needOffset64;
                UInt16 extraLength = 0;
                if (needZip64Extra)
                {
                    extraLength = static_cast<UInt16>(4u + (entry.Zip64 ? 16u : 0u) +
                                                      (needOffset64 ? 8u : 0u));
                }

                Implementation::WriteUInt32(directory, Implementation::ZipCentralHeaderSignature);
                Implementation::WriteUInt16(directory, needZip64Extra ? 45u : 20u);
                Implementation::WriteUInt16(directory, needZip64Extra ? 45u : 20u);
                Implementation::WriteUInt16(directory, entry.Flags);
                Implementation::WriteUInt16(directory, entry.Method);
                Implementation::WriteUInt16(directory, entry.DosTime);
                Implementation::WriteUInt16(directory, entry.DosDate);
                Implementation::WriteUInt32(directory, entry.Crc32Value);
                Implementation::WriteUInt32(directory, entry.Zip64 || entry.CompressedLength > Implementation::Zip32Sentinel
                    ? Implementation::Zip32Sentinel : static_cast<UInt32>(entry.CompressedLength));
                Implementation::WriteUInt32(directory, entry.Zip64 || entry.UncompressedLength > Implementation::Zip32Sentinel
                    ? Implementation::Zip32Sentinel : static_cast<UInt32>(entry.UncompressedLength));
                Implementation::WriteUInt16(directory, nameLength);
                Implementation::WriteUInt16(directory, extraLength);
                Implementation::WriteUInt16(directory, 0u);   // 注释长度
                Implementation::WriteUInt16(directory, 0u);   // 磁盘号
                Implementation::WriteUInt16(directory, 0u);   // 内部属性
                Implementation::WriteUInt32(directory, 0u);   // 外部属性
                Implementation::WriteUInt32(directory, needOffset64
                    ? Implementation::Zip32Sentinel
                    : static_cast<UInt32>(entry.LocalHeaderOffset));
                directory.PushRange(reinterpret_cast<const Byte*>(entry.FullName.Data()),
                                    entry.FullName.Length());

                if (needZip64Extra)
                {
                    UInt16 valueLength = 0;
                    Collections::List<Byte> values;
                    if (entry.Zip64)
                    {
                        Implementation::WriteUInt64(values, entry.UncompressedLength);
                        Implementation::WriteUInt64(values, entry.CompressedLength);
                        valueLength = 16u;
                    }
                    if (needOffset64)
                    {
                        Implementation::WriteUInt64(values, entry.LocalHeaderOffset);
                        valueLength += 8u;
                    }
                    Implementation::WriteUInt16(directory, Implementation::Zip64ExtraFieldId);
                    Implementation::WriteUInt16(directory, valueLength);
                    directory.PushRange(values.Data(), values.Count());
                }
            }

            if (!Emit(directory.Data(), directory.Count(), error))
            {
                return false;
            }
            const UInt64 directoryLength = static_cast<UInt64>(directory.Count());
            const bool needsZip64 = entries_.Count() > 0xFFFFu ||
                                    directoryOffset > Implementation::Zip32Sentinel ||
                                    directoryLength > Implementation::Zip32Sentinel;

            if (needsZip64)
            {
                const UInt64 zip64Offset = offset_;
                Collections::List<Byte> zip64Eocd;
                Implementation::WriteUInt32(zip64Eocd, Implementation::Zip64EndOfCentralDirectorySignature);
                Implementation::WriteUInt64(zip64Eocd, 44u);
                Implementation::WriteUInt16(zip64Eocd, 45u);
                Implementation::WriteUInt16(zip64Eocd, 45u);
                Implementation::WriteUInt32(zip64Eocd, 0u);
                Implementation::WriteUInt32(zip64Eocd, 0u);
                Implementation::WriteUInt64(zip64Eocd, entries_.Count());
                Implementation::WriteUInt64(zip64Eocd, entries_.Count());
                Implementation::WriteUInt64(zip64Eocd, directoryLength);
                Implementation::WriteUInt64(zip64Eocd, directoryOffset);
                if (!Emit(zip64Eocd.Data(), zip64Eocd.Count(), error))
                {
                    return false;
                }

                Collections::List<Byte> locator;
                Implementation::WriteUInt32(locator, Implementation::Zip64EndOfCentralDirectoryLocatorSignature);
                Implementation::WriteUInt32(locator, 0u);
                Implementation::WriteUInt64(locator, zip64Offset);
                Implementation::WriteUInt32(locator, 1u);
                if (!Emit(locator.Data(), locator.Count(), error))
                {
                    return false;
                }
            }

            Collections::List<Byte> eocd;
            Implementation::WriteUInt32(eocd, Implementation::ZipEndOfCentralDirectorySignature);
            Implementation::WriteUInt16(eocd, 0u);
            Implementation::WriteUInt16(eocd, 0u);
            const UInt16 count16 = needsZip64 || entries_.Count() > 0xFFFFu
                ? Implementation::Zip16Sentinel
                : static_cast<UInt16>(entries_.Count());
            Implementation::WriteUInt16(eocd, count16);
            Implementation::WriteUInt16(eocd, count16);
            Implementation::WriteUInt32(eocd, needsZip64 || directoryLength > Implementation::Zip32Sentinel
                ? Implementation::Zip32Sentinel : static_cast<UInt32>(directoryLength));
            Implementation::WriteUInt32(eocd, needsZip64 || directoryOffset > Implementation::Zip32Sentinel
                ? Implementation::Zip32Sentinel : static_cast<UInt32>(directoryOffset));
            Implementation::WriteUInt16(eocd, 0u);
            if (!Emit(eocd.Data(), eocd.Count(), error))
            {
                return false;
            }

            finished_ = true;
            return true;
        }

        /// <summary>当前条目数。</summary>
        /// <returns>已经 <c>EndEntry</c> 的条目数，加上正在写的那一个。</returns>
        [[nodiscard]] SizeType EntryCount() const noexcept
        {
            return entries_.Count();
        }

        /// <summary>已经写给内层流的字节数。</summary>
        /// <returns>相对构造时位置的偏移。</returns>
        [[nodiscard]] UInt64 BytesWritten() const noexcept
        {
            return offset_;
        }

        /// <summary>是否在 <c>Write</c> 之间。</summary>
        /// <returns>已 <c>BeginEntry</c> 且未 <c>EndEntry</c> 时为 true。</returns>
        [[nodiscard]] bool HasOpenEntry() const noexcept
        {
            return active_;
        }

    private:
        /// <summary>通用位标志：bit 3，尺寸与 CRC 放在数据描述符里。</summary>
        static constexpr UInt16 DataDescriptorFlag = 0x0008u;
        /// <summary>通用位标志：bit 11，条目名按 UTF-8 编码。</summary>
        static constexpr UInt16 Utf8Flag = 0x0800u;

        /// <summary>把一段字节写给内层流（容忍部分写），并推进归档偏移。</summary>
        /// <param name="data">源数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>全部写出时返回 true。</returns>
        bool Emit(const Byte* data, SizeType size, String& error)
        {
            SizeType done = 0;
            while (done < size)
            {
                const Int64 written = output_.Write(data + done, size - done);
                if (written <= 0)
                {
                    error = String("ZipStreamWriter: underlying stream rejected a write");
                    return false;
                }
                done += static_cast<SizeType>(written);
            }
            offset_ += static_cast<UInt64>(size);
            return true;
        }

        /// <summary>目标流，不拥有。</summary>
        Stream& output_;
        /// <summary>已写字节数（相对构造位置）。</summary>
        UInt64 offset_;
        /// <summary>当前条目的 DEFLATE 编码器。</summary>
        ::ASL::Compression::DeflateEncoder encoder_;
        /// <summary>运行中的 CRC-32。</summary>
        UInt32 crc_;
        /// <summary>当前条目压缩字节数。</summary>
        UInt64 entryCompressed_;
        /// <summary>当前条目原始字节数。</summary>
        UInt64 entryUncompressed_;
        /// <summary>是否有打开的条目。</summary>
        bool active_;
        /// <summary>是否已写 EOCD。</summary>
        bool finished_;
        /// <summary>目录元数据。</summary>
        Collections::List<ZipStreamEntry> entries_;
        /// <summary>名称到目录下标的索引，用于查重。</summary>
        Collections::Dictionary<String, SizeType> nameIndex_;
    };
}  // namespace ASL::IO::Compression
