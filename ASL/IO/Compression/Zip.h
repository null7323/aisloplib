#pragma once

// ============================================================================
//  ASL/IO/Compression/Zip.h
//  ZIP 归档（对应 System.IO.Compression.ZipArchive / ZipFile）
//
//  支持范围
//  --------------------------------------------------------------------------
//    * 读取：stored（0）与 deflate（8）两种压缩方法，包含 ZIP64 中央目录与 EOCD；
//    * 创建：写入本地文件头 + 数据 + 中央目录 + 必要的 ZIP64 结构；目录项以 '/' 结尾；
//    * Read 模式仍把归档与解压结果完整放入内存；ZIP64 不意味着大文件流式 I/O。
//    * 加密 ZIP 与多磁盘 ZIP 不支持，边界或元数据不一致时返回失败。
//
//  结构速查
//  --------------------------------------------------------------------------
//    EOCD（0x06054B50，22 字节）→ 中央目录项（0x02014B50，46 字节 + 名称）
//    → 本地文件头（0x04034B50，30 字节 + 名称 + 扩展）→ 压缩数据
//  读取时以中央目录为准（它才是权威索引），本地头只用来定位数据起点。
// ============================================================================

#include "../../Collections/Dictionary.h"
#include "../../Cryptography/Hash.h"
#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../Time/DateTime.h"
#include "../Directory.h"
#include "../File.h"
#include "../Path.h"
#include "Deflate.h"

#include <cstring>

namespace ASL::IO::Compression
{
    /// <summary>类型 <c>ZipArchiveMode</c>：职责与用法见下列公开成员。</summary>
    enum class ZipArchiveMode : UInt8
    {
        /// <summary>枚举值 <c>Read</c>。</summary>
        Read = 0,
        /// <summary>枚举值 <c>Create</c>。</summary>
        Create = 1
    };

    namespace Implementation
    {
        /// <summary>保存 <c>ZipLocalHeaderSignature</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr UInt32 ZipLocalHeaderSignature = 0x04034B50;
        /// <summary>保存 <c>ZipCentralHeaderSignature</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr UInt32 ZipCentralHeaderSignature = 0x02014B50;
        /// <summary>保存 <c>ZipEndOfCentralDirectorySignature</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr UInt32 ZipEndOfCentralDirectorySignature = 0x06054B50;
        /// <summary>字段 <c>Zip64EndOfCentralDirectorySignature</c>：保存所属类型的状态。</summary>
        inline constexpr UInt32 Zip64EndOfCentralDirectorySignature = 0x06064B50;
        /// <summary>字段 <c>Zip64EndOfCentralDirectoryLocatorSignature</c>：保存所属类型的状态。</summary>
        inline constexpr UInt32 Zip64EndOfCentralDirectoryLocatorSignature = 0x07064B50;
        /// <summary>字段 <c>Zip64ExtraFieldId</c>：保存所属类型的状态。</summary>
        inline constexpr UInt16 Zip64ExtraFieldId = 0x0001;
        /// <summary>字段 <c>Zip32Sentinel</c>：保存所属类型的状态。</summary>
        inline constexpr UInt32 Zip32Sentinel = 0xFFFFFFFFu;
        /// <summary>字段 <c>Zip16Sentinel</c>：保存所属类型的状态。</summary>
        inline constexpr UInt16 Zip16Sentinel = 0xFFFFu;

        /// <summary>执行 <c>ReadUInt16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt16 ReadUInt16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(data[0]) |
                                       (static_cast<UInt16>(data[1]) << 8));
        }

        /// <summary>执行 <c>ReadUInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 ReadUInt32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>按小端读取 64 位整数（ZIP64 字段）。</summary>
        /// <param name="data">至少含 8 字节的输入指针。</param>
        /// <returns>读取到的无符号值。</returns>
        [[nodiscard]] inline UInt64 ReadUInt64(const Byte* data) noexcept
        {
            return static_cast<UInt64>(ReadUInt32(data)) |
                   (static_cast<UInt64>(ReadUInt32(data + 4)) << 32);
        }

        /// <summary>执行 <c>WriteUInt16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void WriteUInt16(Collections::List<Byte>& output, UInt16 value)
        {
            output.PushBack(static_cast<Byte>(value & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
        }

        /// <summary>执行 <c>WriteUInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void WriteUInt32(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>(value & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 24) & 0xFF));
        }

        /// <summary>把 64 位整数按 ZIP 要求的小端序写入缓冲区。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="value">要写入的值。</param>
        /// <returns>无。</returns>
        inline void WriteUInt64(Collections::List<Byte>& output, UInt64 value)
        {
            WriteUInt32(output, static_cast<UInt32>(value));
            WriteUInt32(output, static_cast<UInt32>(value >> 32));
        }

        /// <summary>验证额外字段序列的 ID/长度边界，供数据描述符本地头使用。</summary>
        /// <param name="extra">扩展字段字节。</param>
        /// <param name="length">扩展字段长度。</param>
        /// <returns>所有扩展字段均完整时返回 true。</returns>
        [[nodiscard]] inline bool ValidateExtraFields(const Byte* extra, SizeType length) noexcept
        {
            SizeType position = 0;
            while (position < length)
            {
                if (length - position < 4) { return false; }
                const UInt16 fieldLength = ReadUInt16(extra + position + 2);
                position += 4;
                if (fieldLength > length - position) { return false; }
                position += fieldLength;
            }
            return true;
        }

        /// <summary>按 ZIP APPNOTE 的条件顺序解析 0x0001 扩展字段；其它子字段也严格做边界校验。</summary>
        /// <param name="extra">扩展字段字节。</param>
        /// <param name="length">扩展字段长度。</param>
        /// <param name="needUncompressed">是否要求未压缩尺寸。</param>
        /// <param name="needCompressed">是否要求压缩尺寸。</param>
        /// <param name="needOffset">是否要求本地头偏移。</param>
        /// <param name="needDisk">是否要求起始磁盘号。</param>
        /// <param name="uncompressed">读取的未压缩尺寸。</param>
        /// <param name="compressed">读取的压缩尺寸。</param>
        /// <param name="offset">读取的本地头偏移。</param>
        /// <param name="disk">读取的起始磁盘号。</param>
        /// <returns>字段完整且与 sentinel 字段一致时返回 true。</returns>
        [[nodiscard]] inline bool TryReadZip64Extra(const Byte* extra, SizeType length,
                                                     bool needUncompressed, bool needCompressed,
                                                     bool needOffset, bool needDisk,
                                                     UInt64& uncompressed, UInt64& compressed,
                                                     UInt64& offset, UInt32& disk,
                                                     bool allowRedundantSizes = false) noexcept
        {
            SizeType position = 0;
            bool found = false;
            while (position < length)
            {
                if (length - position < 4) { return false; }
                const UInt16 id = ReadUInt16(extra + position);
                const UInt16 fieldLength = ReadUInt16(extra + position + 2);
                position += 4;
                if (fieldLength > length - position) { return false; }
                if (id == Zip64ExtraFieldId)
                {
                    if (found) { return false; }
                    found = true;
                    SizeType valuePosition = position;
                    const SizeType required = (needUncompressed ? 8u : 0u) +
                                              (needCompressed ? 8u : 0u) +
                                              (needOffset ? 8u : 0u) + (needDisk ? 4u : 0u);
                    if (allowRedundantSizes && !needOffset && !needDisk)
                    {
                        // 本地头 bit3 的尺寸是占位符；中央目录里也常见"只有一个尺寸是
                        // sentinel、却按固定顺序写满两个 64 位尺寸"的写法。两者都应
                        // 按条件顺序取所需值，而不是因为多写了值就拒绝整个归档。
                        const SizeType optional = (needUncompressed ? 0u : 8u) +
                                                  (needCompressed ? 0u : 8u);
                        if (fieldLength < required || fieldLength > required + optional ||
                            (fieldLength - required) % 8u != 0) { return false; }
                    }
                    else if (fieldLength != required)
                    {
                        return false;
                    }
                    if (needUncompressed) { uncompressed = ReadUInt64(extra + valuePosition); valuePosition += 8; }
                    if (needCompressed) { compressed = ReadUInt64(extra + valuePosition); valuePosition += 8; }
                    if (needOffset) { offset = ReadUInt64(extra + valuePosition); valuePosition += 8; }
                    if (needDisk) { disk = ReadUInt32(extra + valuePosition); }
                }
                position += fieldLength;
            }
            return !((needUncompressed || needCompressed || needOffset || needDisk) && !found);
        }

        /// <summary>DateTime → DOS 时间 / 日期（ZIP 用 1980 纪元的本地时间）</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <param name="dosTime">其类型与用途由方法签名决定。</param>
        /// <param name="dosDate">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void ToDosDateTime(const Time::DateTime& time, UInt16& dosTime, UInt16& dosDate) noexcept
        {
            Int64 year = time.Year();
            if (year < 1980)
            {
                year = 1980;
            }
            if (year > 2107)
            {
                year = 2107;
            }
            dosTime = static_cast<UInt16>((time.Hour() << 11) | (time.Minute() << 5) |
                                          (time.Second() / 2));
            dosDate = static_cast<UInt16>(((year - 1980) << 9) | (time.Month() << 5) | time.Day());
        }
    }  // namespace Implementation

    // ========================================================================
    //  ZipArchiveEntry
    // ========================================================================
    /// <summary>类型 <c>ZipArchiveEntry</c>：职责与用法见下列公开成员。</summary>
    struct ZipArchiveEntry
    {
        String FullName;              ///< 归档内路径，统一用 '/' 分隔
        UInt16 CompressionMethod;     ///< 0 = stored，8 = deflate
        /// <summary>保存 <c>Crc32Value</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 Crc32Value;
        /// <summary>保存 <c>CompressedLength</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 CompressedLength;
        /// <summary>保存 <c>Length</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 Length;
        /// <summary>保存 <c>LastWriteTime</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 LastWriteTime;
        /// <summary>保存 <c>LastWriteDate</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 LastWriteDate;
        UInt64 LocalHeaderOffset;     ///< 本地文件头在归档中的偏移（ZIP64 可超过 4 GiB）
        /// <summary>保存 <c>Flags</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 Flags;

        /// <summary>提供 <c>ZipArchiveEntry</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ZipArchiveEntry() noexcept
            : CompressionMethod(0)
            , Crc32Value(0)
            , CompressedLength(0)
            , Length(0)
            , LastWriteTime(0)
            , LastWriteDate(0)
            , LocalHeaderOffset(0)
            , Flags(0)
        {}

        /// <summary>判断 <c>IsDirectory</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsDirectory() const noexcept
        {
            return !FullName.IsEmpty() && FullName[FullName.Length() - 1] == '/';
        }

        /// <summary>最后一段文件名</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String Name() const
        {
            SizeType start = 0;
            const SizeType FullNameLength = FullName.Length();
            for (SizeType i = 0; i < FullNameLength; ++i)
            {
                if (FullName[i] == '/')
                {
                    start = i + 1;
                }
            }
            return FullName.SubString(start);
        }

        /// <summary>所在目录部分（不含结尾 '/'）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String DirectoryName() const
        {
            SizeType last = InvalidIndex;
            const SizeType FullNameLength = FullName.Length();
            for (SizeType i = 0; i < FullNameLength; ++i)
            {
                if (FullName[i] == '/')
                {
                    last = i;
                }
            }
            if (last == InvalidIndex)
            {
                return String();
            }
            return FullName.SubString(0, last);
        }

        /// <summary>提供 <c>CompressionMethodName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String CompressionMethodName() const
        {
            switch (CompressionMethod)
            {
            case 0: return String("Stored");
            case 8: return String("Deflate");
            default: return String("Unknown");
            }
        }

        /// <summary>还原 DOS 时间到 DateTime（本地时间）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Time::DateTime LastWriteTimeValue() const
        {
            Int64 year = 1980 + ((LastWriteDate >> 9) & 0x7F);
            UInt32 month = (LastWriteDate >> 5) & 0x0F;
            UInt32 day = LastWriteDate & 0x1F;
            UInt32 hour = (LastWriteTime >> 11) & 0x1F;
            UInt32 minute = (LastWriteTime >> 5) & 0x3F;
            UInt32 second = (LastWriteTime & 0x1F) * 2;
            if (month == 0)
            {
                month = 1;
            }
            if (day == 0)
            {
                day = 1;
            }
            return Time::DateTime::FromComponents(year, month, day, hour, minute, second, 0);
        }
    };

    // ========================================================================
    //  ZipArchive
    // ========================================================================
    /// <summary>类型 <c>ZipArchive</c>：职责与用法见下列公开成员。</summary>
    class ZipArchive
    {
    private:
        /// <summary>保存 <c>mode</c> 的状态；类型与取值范围见声明。</summary>
        ZipArchiveMode mode;
        Collections::List<Byte> archiveData;              // 读模式的完整归档
        Collections::List<ZipArchiveEntry> entries;       // 读：目录项；写：待写入项
        Collections::List<Collections::List<Byte>> payloads;   // 写模式的各条目数据
        Collections::Dictionary<String, SizeType> nameIndex;  // 名称 → 序号（快速查找）
        /// <summary>保存 <c>opened</c> 的状态；类型与取值范围见声明。</summary>
        bool opened;

        /// <summary>提供 <c>LocateEndOfCentralDirectory</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="eocdOffset">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool LocateEndOfCentralDirectory(SizeType& eocdOffset) const
        {
            if (archiveData.Count() < 22) { return false; }
            // EOCD 之后最多 65535 字节注释；候选必须完整结束于档案尾，避免注释中的签名误判。
            const SizeType minimum = archiveData.Count() > 65557 ? archiveData.Count() - 65557 : 0;
            for (SizeType position = archiveData.Count() - 22 + 1; position-- > minimum;)
            {
                if (Implementation::ReadUInt32(archiveData.Data() + position) !=
                    Implementation::ZipEndOfCentralDirectorySignature) { continue; }
                const UInt16 commentLength = Implementation::ReadUInt16(archiveData.Data() + position + 20);
                if (commentLength == archiveData.Count() - position - 22)
                {
                    eocdOffset = position;
                    return true;
                }
            }
            return false;
        }

        /// <summary>从输入构造或解析出 <c>ParseCentralDirectory</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ParseCentralDirectory()
        {
            entries.Clear();
            nameIndex.Clear();
            SizeType eocdOffset = 0;
            if (!LocateEndOfCentralDirectory(eocdOffset)) { return false; }
            const Byte* data = archiveData.Data();
            const Byte* eocd = data + eocdOffset;
            const UInt16 disk = Implementation::ReadUInt16(eocd + 4);
            const UInt16 directoryDisk = Implementation::ReadUInt16(eocd + 6);
            const UInt16 entriesOnDisk16 = Implementation::ReadUInt16(eocd + 8);
            const UInt16 entries16 = Implementation::ReadUInt16(eocd + 10);
            const UInt32 directorySize32 = Implementation::ReadUInt32(eocd + 12);
            const UInt32 directoryOffset32 = Implementation::ReadUInt32(eocd + 16);
            UInt64 entryCount = entries16;
            UInt64 directorySize = directorySize32;
            UInt64 directoryOffset = directoryOffset32;
            const bool needsZip64 = disk == Implementation::Zip16Sentinel ||
                                    directoryDisk == Implementation::Zip16Sentinel ||
                                    entriesOnDisk16 == Implementation::Zip16Sentinel ||
                                    entries16 == Implementation::Zip16Sentinel ||
                                    directorySize32 == Implementation::Zip32Sentinel ||
                                    directoryOffset32 == Implementation::Zip32Sentinel;
            if (eocdOffset >= 20 && Implementation::ReadUInt32(data + eocdOffset - 20) ==
                                      Implementation::Zip64EndOfCentralDirectoryLocatorSignature)
            {
                const Byte* locator = data + eocdOffset - 20;
                if (Implementation::ReadUInt32(locator + 4) != 0 ||
                    Implementation::ReadUInt32(locator + 16) != 1) { return false; }
                const UInt64 recordOffset64 = Implementation::ReadUInt64(locator + 8);
                if (eocdOffset < 32 || recordOffset64 > eocdOffset - 32 ||
                    recordOffset64 > archiveData.Count() ||
                    archiveData.Count() - static_cast<SizeType>(recordOffset64) < 56) { return false; }
                const SizeType recordOffset = static_cast<SizeType>(recordOffset64);
                const Byte* record = data + recordOffset;
                if (Implementation::ReadUInt32(record) != Implementation::Zip64EndOfCentralDirectorySignature)
                    { return false; }
                const UInt64 recordSize = Implementation::ReadUInt64(record + 4);
                const SizeType recordEnd = eocdOffset - 20;
                if (recordEnd < 12 || recordOffset > recordEnd - 12) { return false; }
                const SizeType recordAvailable = recordEnd - recordOffset - 12;
                if (recordSize < 44 || recordSize > static_cast<UInt64>(recordAvailable) ||
                    recordSize != static_cast<UInt64>(recordAvailable)) { return false; }
                if (Implementation::ReadUInt32(record + 16) != 0 ||
                    Implementation::ReadUInt32(record + 20) != 0) { return false; }
                const UInt64 entriesOnDisk64 = Implementation::ReadUInt64(record + 24);
                const UInt64 zip64EntryCount = Implementation::ReadUInt64(record + 32);
                const UInt64 zip64DirectorySize = Implementation::ReadUInt64(record + 40);
                const UInt64 zip64DirectoryOffset = Implementation::ReadUInt64(record + 48);
                if (entriesOnDisk64 != zip64EntryCount ||
                    (disk != 0 && disk != Implementation::Zip16Sentinel) ||
                    (directoryDisk != 0 && directoryDisk != Implementation::Zip16Sentinel) ||
                    (entriesOnDisk16 != Implementation::Zip16Sentinel && entriesOnDisk16 != entriesOnDisk64) ||
                    (entries16 != Implementation::Zip16Sentinel && entries16 != zip64EntryCount) ||
                    (directorySize32 != Implementation::Zip32Sentinel && directorySize32 != zip64DirectorySize) ||
                    (directoryOffset32 != Implementation::Zip32Sentinel && directoryOffset32 != zip64DirectoryOffset))
                    { return false; }
                entryCount = zip64EntryCount;
                directorySize = zip64DirectorySize;
                directoryOffset = zip64DirectoryOffset;
            }
            else if (needsZip64)
            {
                return false;
            }
            else if (disk != 0 || directoryDisk != 0 || entriesOnDisk16 != entries16)
            {
                return false;
            }
            if (entryCount > static_cast<UInt64>(archiveData.Count()) / 46u ||
                directoryOffset > archiveData.Count() || directorySize > archiveData.Count() - directoryOffset ||
                directoryOffset + directorySize > eocdOffset) { return false; }

            const SizeType directoryEnd = static_cast<SizeType>(directoryOffset + directorySize);
            SizeType position = static_cast<SizeType>(directoryOffset);
            for (UInt64 i = 0; i < entryCount; ++i)
            {
                if (position > directoryEnd || directoryEnd - position < 46) { return false; }
                const Byte* header = data + position;
                if (Implementation::ReadUInt32(header) != Implementation::ZipCentralHeaderSignature) { return false; }
                ZipArchiveEntry entry;
                entry.Flags = Implementation::ReadUInt16(header + 8);
                entry.CompressionMethod = Implementation::ReadUInt16(header + 10);
                entry.LastWriteTime = Implementation::ReadUInt16(header + 12);
                entry.LastWriteDate = Implementation::ReadUInt16(header + 14);
                entry.Crc32Value = Implementation::ReadUInt32(header + 16);
                const UInt32 compressed32 = Implementation::ReadUInt32(header + 20);
                const UInt32 uncompressed32 = Implementation::ReadUInt32(header + 24);
                const UInt16 nameLength = Implementation::ReadUInt16(header + 28);
                const UInt16 extraLength = Implementation::ReadUInt16(header + 30);
                const UInt16 commentLength = Implementation::ReadUInt16(header + 32);
                const UInt16 diskStart16 = Implementation::ReadUInt16(header + 34);
                const UInt32 localOffset32 = Implementation::ReadUInt32(header + 42);
                const SizeType variableLength = static_cast<SizeType>(nameLength) + extraLength + commentLength;
                if (variableLength > directoryEnd - position - 46) { return false; }
                const Byte* name = header + 46;
                const Byte* extra = name + nameLength;
                const bool needUncompressed = uncompressed32 == Implementation::Zip32Sentinel;
                const bool needCompressed = compressed32 == Implementation::Zip32Sentinel;
                const bool needOffset = localOffset32 == Implementation::Zip32Sentinel;
                const bool needDisk = diskStart16 == Implementation::Zip16Sentinel;
                UInt64 uncompressed64 = uncompressed32, compressed64 = compressed32;
                UInt64 localOffset64 = localOffset32;
                UInt32 diskStart = diskStart16;
                if (!Implementation::TryReadZip64Extra(extra, extraLength, needUncompressed, needCompressed,
                                                       needOffset, needDisk, uncompressed64, compressed64,
                                                       localOffset64, diskStart, true) || diskStart != 0)
                    { return false; }
                entry.Length = uncompressed64;
                entry.CompressedLength = compressed64;
                entry.LocalHeaderOffset = localOffset64;
                entry.FullName = String(reinterpret_cast<const char*>(name), nameLength);
                entries.PushBack(entry);
                nameIndex[entry.FullName] = entries.Count() - 1;
                position += 46 + variableLength;
            }
            return position == directoryEnd;
        }

    public:
        /// <summary>提供 <c>ZipArchive</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ZipArchive() noexcept
            : mode(ZipArchiveMode::Read)
            , opened(false)
        {}

        // --------------------------------------------------------------------
        //  打开
        // --------------------------------------------------------------------
        /// <summary>执行 <c>Open</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="archiveMode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Open(const String& path, ZipArchiveMode archiveMode = ZipArchiveMode::Read)
        {
            Close();
            mode = archiveMode;
            if (archiveMode != ZipArchiveMode::Read)
            {
                opened = true;
                return true;
            }
            if (!File::ReadAllBytes(path, archiveData))
            {
                return false;
            }
            opened = ParseCentralDirectory();
            return opened;
        }

        /// <summary>执行 <c>OpenFromMemory</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool OpenFromMemory(const Byte* data, SizeType length)
        {
            Close();
            mode = ZipArchiveMode::Read;
            archiveData.PushRange(data, length);
            opened = ParseCentralDirectory();
            return opened;
        }

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close()
        {
            archiveData.Clear();
            entries.Clear();
            payloads.Clear();
            nameIndex.Clear();
            opened = false;
        }

        /// <summary>判断 <c>IsOpen</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return opened;
        }

        /// <summary>提供 <c>Mode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ZipArchiveMode Mode() const noexcept
        {
            return mode;
        }

        // --------------------------------------------------------------------
        //  读取
        // --------------------------------------------------------------------
        /// <summary>提供 <c>EntryCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType EntryCount() const noexcept
        {
            return entries.Count();
        }

        /// <summary>提供 <c>EntryAt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const ZipArchiveEntry& EntryAt(SizeType index) const
        {
            return entries[index];
        }

        /// <summary>提供 <c>Entries</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<ZipArchiveEntry>& Entries() const noexcept
        {
            return entries;
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="fullName">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const String& fullName) const
        {
            return nameIndex.Contains(fullName);
        }

        /// <summary>提供 <c>FindEntry</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="fullName">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const ZipArchiveEntry* FindEntry(const String& fullName) const
        {
            const SizeType* index = nameIndex.TryGetValue(fullName);
            if (index == nullptr || *index >= entries.Count())
            {
                return nullptr;
            }
            return &entries[*index];
        }

        /// <summary>解出某个条目的内容</summary>
        /// <param name="entry">其类型与用途由方法签名决定。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        bool ExtractEntry(const ZipArchiveEntry& entry, Collections::List<Byte>& output) const
        {
            output.Clear();
            const UInt64 maximumSize = static_cast<UInt64>(static_cast<SizeType>(-1));
            if (entry.LocalHeaderOffset > archiveData.Count() || entry.CompressedLength > archiveData.Count() ||
                entry.Length > maximumSize - 1024u || entry.CompressedLength > maximumSize)
                { return false; }
            const SizeType offset = static_cast<SizeType>(entry.LocalHeaderOffset);
            if (offset > archiveData.Count() || archiveData.Count() - offset < 30) { return false; }
            const Byte* header = archiveData.Data() + offset;
            if (Implementation::ReadUInt32(header) != Implementation::ZipLocalHeaderSignature ||
                (Implementation::ReadUInt16(header + 6) & 1u) != 0 ||
                Implementation::ReadUInt16(header + 8) != entry.CompressionMethod) { return false; }
            const UInt32 localCompressed32 = Implementation::ReadUInt32(header + 18);
            const UInt32 localUncompressed32 = Implementation::ReadUInt32(header + 22);
            const UInt16 nameLength = Implementation::ReadUInt16(header + 26);
            const UInt16 extraLength = Implementation::ReadUInt16(header + 28);
            const SizeType variableLength = static_cast<SizeType>(nameLength) + extraLength;
            if (variableLength > archiveData.Count() - offset - 30 ||
                nameLength != entry.FullName.Length() ||
                (nameLength != 0 && std::memcmp(header + 30, entry.FullName.Data(), nameLength) != 0))
                { return false; }
            const Byte* extra = header + 30 + nameLength;
            if (!Implementation::ValidateExtraFields(extra, extraLength)) { return false; }
            const bool hasDataDescriptor = (Implementation::ReadUInt16(header + 6) & 8u) != 0;
            const bool needUncompressed = localUncompressed32 == Implementation::Zip32Sentinel;
            const bool needCompressed = localCompressed32 == Implementation::Zip32Sentinel;
            UInt64 localUncompressed = localUncompressed32, localCompressed = localCompressed32;
            UInt64 ignoredOffset = 0;
            UInt32 ignoredDisk = 0;
            if (hasDataDescriptor)
            {
                // ZIP64 local headers may carry placeholder sizes even when the data descriptor
                // is authoritative; consume the conditional fields but compare the descriptor later.
                if (!Implementation::TryReadZip64Extra(extra, extraLength, needUncompressed, needCompressed,
                                                       false, false, localUncompressed, localCompressed,
                                                       ignoredOffset, ignoredDisk, true))
                    { return false; }
            }
            else
            {
                if (!Implementation::TryReadZip64Extra(extra, extraLength, needUncompressed, needCompressed,
                                                       false, false, localUncompressed, localCompressed,
                                                       ignoredOffset, ignoredDisk)) { return false; }
                if (localUncompressed != entry.Length || localCompressed != entry.CompressedLength)
                    { return false; }
            }
            const SizeType dataOffset = offset + 30 + variableLength;
            const SizeType compressedLength = static_cast<SizeType>(entry.CompressedLength);
            if (compressedLength > archiveData.Count() - dataOffset) { return false; }
            const Byte* payload = archiveData.Data() + dataOffset;
            if (entry.CompressionMethod == 0)
            {
                if (entry.Length != entry.CompressedLength) { return false; }
                if (compressedLength != 0) { output.PushRange(payload, compressedLength); }
            }
            else if (entry.CompressionMethod == 8)
            {
                if (!Deflate::TryDecompress(payload, compressedLength, output,
                                            static_cast<SizeType>(entry.Length) + 1024u)) { return false; }
            }
            else
            {
                return false;   // 其它压缩方法（bzip2 / LZMA / deflate64）暂不支持
            }
            return static_cast<UInt64>(output.Count()) == entry.Length;
        }

        /// <summary>提供 <c>ExtractEntry</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="fullName">其类型与用途由方法签名决定。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ExtractEntry(const String& fullName, Collections::List<Byte>& output) const
        {
            const ZipArchiveEntry* entry = FindEntry(fullName);
            if (entry == nullptr)
            {
                return false;
            }
            return ExtractEntry(*entry, output);
        }

        /// <summary>解压到目录（自动创建子目录；条目名中的 '\\' 也按分隔符处理）</summary>
        /// <param name="destinationDirectory">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ExtractToDirectory(const String& destinationDirectory) const
        {
            if (!opened || mode != ZipArchiveMode::Read)
            {
                return false;
            }
            if (!Directory::CreateDirectory(destinationDirectory))
            {
                return false;
            }
            for (const ZipArchiveEntry& entry : entries)
            {
                // ZIP 规范要求 '/'，但有些工具会写 '\'，这里统一成 '/'
                StringBuilder relativeBuilder;
                for (SizeType i = 0; i < entry.FullName.Length(); ++i)
                {
                    relativeBuilder.Append(entry.FullName[i] == '\\' ? '/' : entry.FullName[i]);
                }
                String relative = relativeBuilder.ToString();
                String target = Path::Combine(destinationDirectory, relative);
                if (entry.IsDirectory())
                {
                    if (!Directory::CreateDirectory(target))
                    {
                        return false;
                    }
                    continue;
                }
                String parent = Path::GetDirectoryName(target);
                if (!parent.IsEmpty() && !Directory::CreateDirectory(parent))
                {
                    return false;
                }
                Collections::List<Byte> content;
                if (!ExtractEntry(entry, content))
                {
                    return false;
                }
                if (!File::WriteAllBytes(target, content.Data(), content.Count()))
                {
                    return false;
                }
            }
            return true;
        }

        // --------------------------------------------------------------------
        //  创建
        // --------------------------------------------------------------------
        /// <summary>添加一个文件条目（名称使用 '/' 分隔）</summary>
        /// <param name="fullName">其类型与用途由方法签名决定。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="compress">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool AddEntry(const String& fullName, const Byte* data, SizeType length, bool compress = true)
        {
            if (!opened || mode != ZipArchiveMode::Create)
            {
                return false;
            }
            if (nameIndex.Contains(fullName))
            {
                return false;
            }
            ZipArchiveEntry entry;
            entry.FullName = fullName;
            entry.Length = length;
            entry.CompressionMethod = compress ? 8 : 0;
            entry.Crc32Value = Cryptography::Crc32::Compute(data, length);

            UInt16 dosTime = 0;
            UInt16 dosDate = 0;
            Implementation::ToDosDateTime(Time::DateTime::Now(), dosTime, dosDate);
            entry.LastWriteTime = dosTime;
            entry.LastWriteDate = dosDate;

            Collections::List<Byte> payload;
            if (compress)
            {
                Deflate::Compress(data, length, payload);
                // 压缩没收益时退回 stored，避免"越压越大"
                if (payload.Count() >= length)
                {
                    entry.CompressionMethod = 0;
                    payload.Clear();
                    if (length > 0)
                    {
                        payload.PushRange(data, length);
                    }
                }
            }
            else if (length > 0)
            {
                payload.PushRange(data, length);
            }

            entry.CompressedLength = payload.Count();
            entries.PushBack(entry);
            payloads.PushBack(std::move(payload));
            nameIndex[fullName] = entries.Count() - 1;
            return true;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="directoryName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool AddDirectory(const String& directoryName)
        {
            String name = directoryName;
            if (name.IsEmpty() || name[name.Length() - 1] != '/')
            {
                name = name + String("/");
            }
            return AddEntry(name, nullptr, 0, false);
        }

        /// <summary>把当前内容序列化成 ZIP 字节</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ToBytes() const
        {
            Collections::List<Byte> output;
            if (mode != ZipArchiveMode::Create) { return output; }
            Collections::List<UInt64> offsets;
            const SizeType entriesCount = entries.Count();
            for (SizeType i = 0; i < entriesCount; ++i)
            {
                const ZipArchiveEntry& entry = entries[i];
                const Collections::List<Byte>& payload = payloads[i];
                if (entry.FullName.Length() > 0xFFFFu) { return Collections::List<Byte>(); }
                offsets.PushBack(static_cast<UInt64>(output.Count()));
                const bool zipUncompressed = entry.Length >= Implementation::Zip32Sentinel;
                const bool zipCompressed = entry.CompressedLength >= Implementation::Zip32Sentinel;
                Collections::List<Byte> localExtra;
                if (zipUncompressed || zipCompressed)
                {
                    Implementation::WriteUInt16(localExtra, Implementation::Zip64ExtraFieldId);
                    Implementation::WriteUInt16(localExtra, static_cast<UInt16>((zipUncompressed ? 8 : 0) +
                                                                                 (zipCompressed ? 8 : 0)));
                    if (zipUncompressed) { Implementation::WriteUInt64(localExtra, entry.Length); }
                    if (zipCompressed) { Implementation::WriteUInt64(localExtra, entry.CompressedLength); }
                }
                Implementation::WriteUInt32(output, Implementation::ZipLocalHeaderSignature);
                Implementation::WriteUInt16(output, (zipUncompressed || zipCompressed) ? 45 : 20);
                Implementation::WriteUInt16(output, 0);
                Implementation::WriteUInt16(output, entry.CompressionMethod);
                Implementation::WriteUInt16(output, entry.LastWriteTime);
                Implementation::WriteUInt16(output, entry.LastWriteDate);
                Implementation::WriteUInt32(output, entry.Crc32Value);
                Implementation::WriteUInt32(output, zipCompressed ? Implementation::Zip32Sentinel :
                                                                      static_cast<UInt32>(entry.CompressedLength));
                Implementation::WriteUInt32(output, zipUncompressed ? Implementation::Zip32Sentinel :
                                                                        static_cast<UInt32>(entry.Length));
                Implementation::WriteUInt16(output, static_cast<UInt16>(entry.FullName.Length()));
                Implementation::WriteUInt16(output, static_cast<UInt16>(localExtra.Count()));
                for (SizeType c = 0; c < entry.FullName.Length(); ++c)
                    { output.PushBack(static_cast<Byte>(entry.FullName[c])); }
                if (!localExtra.IsEmpty()) { output.PushRange(localExtra.Data(), localExtra.Count()); }
                if (!payload.IsEmpty()) { output.PushRange(payload.Data(), payload.Count()); }
            }

            const UInt64 centralOffset = output.Count();
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                const ZipArchiveEntry& entry = entries[i];
                const bool zipUncompressed = entry.Length >= Implementation::Zip32Sentinel;
                const bool zipCompressed = entry.CompressedLength >= Implementation::Zip32Sentinel;
                const bool zipOffset = offsets[i] >= Implementation::Zip32Sentinel;
                Collections::List<Byte> centralExtra;
                if (zipUncompressed || zipCompressed || zipOffset)
                {
                    Implementation::WriteUInt16(centralExtra, Implementation::Zip64ExtraFieldId);
                    Implementation::WriteUInt16(centralExtra, static_cast<UInt16>((zipUncompressed ? 8 : 0) +
                                                                                    (zipCompressed ? 8 : 0) +
                                                                                    (zipOffset ? 8 : 0)));
                    if (zipUncompressed) { Implementation::WriteUInt64(centralExtra, entry.Length); }
                    if (zipCompressed) { Implementation::WriteUInt64(centralExtra, entry.CompressedLength); }
                    if (zipOffset) { Implementation::WriteUInt64(centralExtra, offsets[i]); }
                }
                const bool entryZip64 = zipUncompressed || zipCompressed || zipOffset;
                Implementation::WriteUInt32(output, Implementation::ZipCentralHeaderSignature);
                Implementation::WriteUInt16(output, entryZip64 ? 45 : 20);
                Implementation::WriteUInt16(output, entryZip64 ? 45 : 20);
                Implementation::WriteUInt16(output, 0);
                Implementation::WriteUInt16(output, entry.CompressionMethod);
                Implementation::WriteUInt16(output, entry.LastWriteTime);
                Implementation::WriteUInt16(output, entry.LastWriteDate);
                Implementation::WriteUInt32(output, entry.Crc32Value);
                Implementation::WriteUInt32(output, zipCompressed ? Implementation::Zip32Sentinel :
                                                                      static_cast<UInt32>(entry.CompressedLength));
                Implementation::WriteUInt32(output, zipUncompressed ? Implementation::Zip32Sentinel :
                                                                        static_cast<UInt32>(entry.Length));
                Implementation::WriteUInt16(output, static_cast<UInt16>(entry.FullName.Length()));
                Implementation::WriteUInt16(output, static_cast<UInt16>(centralExtra.Count()));
                Implementation::WriteUInt16(output, 0);
                Implementation::WriteUInt16(output, 0);
                Implementation::WriteUInt16(output, 0);
                Implementation::WriteUInt32(output, entry.IsDirectory() ? 0x10u : 0u);
                Implementation::WriteUInt32(output, zipOffset ? Implementation::Zip32Sentinel :
                                                                  static_cast<UInt32>(offsets[i]));
                for (SizeType c = 0; c < entry.FullName.Length(); ++c)
                    { output.PushBack(static_cast<Byte>(entry.FullName[c])); }
                if (!centralExtra.IsEmpty()) { output.PushRange(centralExtra.Data(), centralExtra.Count()); }
            }

            const UInt64 centralSize = static_cast<UInt64>(output.Count()) - centralOffset;
            const UInt64 count = entries.Count();
            const bool archiveZip64 = count >= Implementation::Zip16Sentinel ||
                                      centralOffset >= Implementation::Zip32Sentinel ||
                                      centralSize >= Implementation::Zip32Sentinel;
            if (archiveZip64)
            {
                const UInt64 zip64Offset = output.Count();
                Implementation::WriteUInt32(output, Implementation::Zip64EndOfCentralDirectorySignature);
                Implementation::WriteUInt64(output, 44);
                Implementation::WriteUInt16(output, 45);
                Implementation::WriteUInt16(output, 45);
                Implementation::WriteUInt32(output, 0);
                Implementation::WriteUInt32(output, 0);
                Implementation::WriteUInt64(output, count);
                Implementation::WriteUInt64(output, count);
                Implementation::WriteUInt64(output, centralSize);
                Implementation::WriteUInt64(output, centralOffset);
                Implementation::WriteUInt32(output, Implementation::Zip64EndOfCentralDirectoryLocatorSignature);
                Implementation::WriteUInt32(output, 0);
                Implementation::WriteUInt64(output, zip64Offset);
                Implementation::WriteUInt32(output, 1);
            }
            Implementation::WriteUInt32(output, Implementation::ZipEndOfCentralDirectorySignature);
            Implementation::WriteUInt16(output, 0);
            Implementation::WriteUInt16(output, 0);
            Implementation::WriteUInt16(output, archiveZip64 ? Implementation::Zip16Sentinel :
                                                               static_cast<UInt16>(count));
            Implementation::WriteUInt16(output, archiveZip64 ? Implementation::Zip16Sentinel :
                                                               static_cast<UInt16>(count));
            Implementation::WriteUInt32(output, archiveZip64 ? Implementation::Zip32Sentinel :
                                                               static_cast<UInt32>(centralSize));
            Implementation::WriteUInt32(output, archiveZip64 ? Implementation::Zip32Sentinel :
                                                               static_cast<UInt32>(centralOffset));
            Implementation::WriteUInt16(output, 0);
            return output;
        }

        /// <summary>执行 <c>SaveTo</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool SaveTo(const String& path) const
        {
            Collections::List<Byte> bytes = ToBytes();
            if (bytes.IsEmpty())
            {
                return false;
            }
            return File::WriteAllBytes(path, bytes.Data(), bytes.Count());
        }
    };

    // ========================================================================
    //  ZipFile —— 静态便利方法
    // ========================================================================
    /// <summary>类型 <c>ZipFile</c>：职责与用法见下列公开成员。</summary>
    class ZipFile
    {
    private:
        /// <summary>把系统路径转成归档内的 '/' 形式（相对路径）</summary>
        /// <param name="relative">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static String ToArchiveName(const String& relative)
        {
            StringBuilder builder;
            const SizeType relativeLength = relative.Length();
            for (SizeType i = 0; i < relativeLength; ++i)
            {
                builder.Append(relative[i] == '\\' ? '/' : relative[i]);
            }
            return builder.ToString();
        }

        static void AddDirectoryRecursive(const String& root, const String& current,
                                          const String& prefix, ZipArchive& archive)
        {
            Collections::List<String> files;
            if (Directory::GetFiles(current, String("*"), files))
            {
                for (SizeType i = 0; i < files.Count(); ++i)
                {
                    String relative = files[i].SubString(root.Length());
                    while (!relative.IsEmpty() &&
                           (relative[0] == '\\' || relative[0] == '/'))
                    {
                        relative = relative.SubString(1);
                    }
                    Collections::List<Byte> content;
                    if (!File::ReadAllBytes(files[i], content))
                    {
                        continue;
                    }
                    String name = prefix.IsEmpty() ? ToArchiveName(relative)
                                                   : prefix + String("/") + ToArchiveName(relative);
                    (void)archive.AddEntry(name, content.Data(), content.Count());
                }
            }

            Collections::List<String> directories;
            if (!Directory::GetDirectories(current, String("*"), directories))
            {
                return;
            }
            for (SizeType i = 0; i < directories.Count(); ++i)
            {
                String relative = directories[i].SubString(root.Length());
                while (!relative.IsEmpty() &&
                       (relative[0] == '\\' || relative[0] == '/'))
                {
                    relative = relative.SubString(1);
                }
                String entryName = prefix.IsEmpty() ? ToArchiveName(relative)
                                                    : prefix + String("/") + ToArchiveName(relative);
                (void)archive.AddDirectory(entryName);
                AddDirectoryRecursive(root, directories[i], entryName, archive);
            }
        }

    public:
        /// <summary>把一个目录打包成 ZIP（子目录会被递归包含）</summary>
        static bool CreateFromDirectory(const String& sourceDirectory,
                                        const String& destinationArchive)
        {
            if (!Directory::Exists(sourceDirectory))
            {
                return false;
            }
            ZipArchive archive;
            if (!archive.Open(destinationArchive, ZipArchiveMode::Create))
            {
                return false;
            }
            AddDirectoryRecursive(sourceDirectory, sourceDirectory, String(), archive);
            return archive.SaveTo(destinationArchive);
        }

        /// <summary>函数 <c>ExtractToDirectory</c>：按参数完成对应操作。</summary>
        /// <param name="sourceArchive">输入参数 <c>sourceArchive</c>。</param>
        /// <param name="destinationDirectory">输入参数 <c>destinationDirectory</c>。</param>
        /// <returns>操作结果。</returns>
        static bool ExtractToDirectory(const String& sourceArchive,
                                       const String& destinationDirectory)
        {
            ZipArchive archive;
            if (!archive.Open(sourceArchive, ZipArchiveMode::Read))
            {
                return false;
            }
            return archive.ExtractToDirectory(destinationDirectory);
        }

        /// <summary>列出条目名（调试与测试用）</summary>
        /// <param name="archivePath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Collections::List<String> GetEntryNames(const String& archivePath)
        {
            Collections::List<String> names;
            ZipArchive archive;
            if (!archive.Open(archivePath, ZipArchiveMode::Read))
            {
                return names;
            }
            for (const ZipArchiveEntry& entry : archive.Entries())
            {
                names.PushBack(entry.FullName);
            }
            return names;
        }
    };
}  // namespace ASL::IO::Compression
