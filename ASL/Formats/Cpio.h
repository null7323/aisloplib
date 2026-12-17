// ============================================================================
//  ASL/Formats/Cpio.h
//  CPIO newc 归档读写
//
//    * 解析 070701 魔数与 13 个 8 位十六进制头字段；
//    * 文件名与数据按 4 字节边界对齐，TRAILER!!! 结束；
//    * 写出时重算路径长度与对齐，截断/非法头/未结束归档报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_CPIO_H
#define ASL_FORMATS_CPIO_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>CPIO 归档成员。</summary>
    struct CpioEntry final
    {
        /// <summary>成员路径。</summary>
        String Path;
        /// <summary>文件模式（十六进制值）。</summary>
        UInt32 Mode = 0;
        /// <summary>用户 ID。</summary>
        UInt32 UserId = 0;
        /// <summary>组 ID。</summary>
        UInt32 GroupId = 0;
        /// <summary>修改时间（Unix 秒）。</summary>
        UInt32 ModificationTime = 0;
        /// <summary>文件数据。</summary>
        Collections::List<Byte> Data;
    };

    /// <summary>CPIO newc 归档。</summary>
    struct CpioArchive final
    {
        /// <summary>归档成员（不含 TRAILER 记录）。</summary>
        Collections::List<CpioEntry> Entries;
    };

    /// <summary>CPIO newc 归档解析与写出。</summary>
    class Cpio final
    {
    public:
        /// <summary>解析 CPIO newc 二进制。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">输入字节数。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const void* data, SizeType length,
                                        CpioArchive& output, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const Byte* bytes = static_cast<const Byte*>(data);
            if (bytes == nullptr || length == 0) { return Fail(error, "empty archive"); }
            CpioArchive archive;
            SizeType offset = 0;
            bool sawTrailer = false;
            while (offset < length)
            {
                if (length - offset < 110) { return Fail(error, "truncated header"); }
                if (!Match(bytes + offset, "070701")) { return Fail(error, "bad newc magic"); }
                const UInt32 fields[13] = {
                    ReadHex(bytes + offset + 6), ReadHex(bytes + offset + 14),
                    ReadHex(bytes + offset + 22), ReadHex(bytes + offset + 30),
                    ReadHex(bytes + offset + 38), ReadHex(bytes + offset + 46),
                    ReadHex(bytes + offset + 54), ReadHex(bytes + offset + 62),
                    ReadHex(bytes + offset + 70), ReadHex(bytes + offset + 78),
                    ReadHex(bytes + offset + 86), ReadHex(bytes + offset + 94),
                    ReadHex(bytes + offset + 102)
                };
                const UInt32 nameSize = fields[11];
                if (nameSize == 0 || nameSize > length - offset - 110)
                {
                    return Fail(error, "invalid name size");
                }
                const char* name = reinterpret_cast<const char*>(bytes + offset + 110);
                if (name[nameSize - 1] != '\0') { return Fail(error, "name not terminated"); }
                String path(name, nameSize - 1);
                const SizeType dataStart = Align4(offset + 110 + static_cast<SizeType>(nameSize));
                if (dataStart < offset || dataStart > length) { return Fail(error, "aligned name overflow"); }
                const UInt32 fileSize = fields[6];
                if (static_cast<UInt64>(dataStart) + fileSize > length)
                {
                    return Fail(error, "truncated file data");
                }
                if (path == String("TRAILER!!!"))
                {
                    sawTrailer = true;
                    offset = Align4(dataStart + static_cast<SizeType>(fileSize));
                    if (offset < dataStart) { return Fail(error, "trailer alignment overflow"); }
                    break;
                }
                CpioEntry entry;
                entry.Path = std::move(path);
                entry.Mode = fields[1];
                entry.UserId = fields[2];
                entry.GroupId = fields[3];
                entry.ModificationTime = fields[5];
                for (UInt32 i = 0; i < fileSize; ++i)
                {
                    entry.Data.PushBack(bytes[dataStart + i]);
                }
                archive.Entries.PushBack(std::move(entry));
                offset = Align4(dataStart + static_cast<SizeType>(fileSize));
                if (offset < dataStart) { return Fail(error, "alignment overflow"); }
            }
            if (!sawTrailer) { return Fail(error, "missing TRAILER!!!"); }
            while (offset < length && bytes[offset] == 0) { ++offset; }
            if (offset != length) { return Fail(error, "trailing bytes"); }
            output = std::move(archive);
            return true;
        }

        /// <summary>写出 CPIO newc 二进制。</summary>
        /// <param name="archive">归档。</param>
        /// <param name="output">输出字节（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>写出成功返回 true。</returns>
        [[nodiscard]] static bool Write(const CpioArchive& archive,
                                        Collections::List<Byte>& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<Byte> bytes;
            for (const CpioEntry& entry : archive.Entries)
            {
                if (entry.Path.IsEmpty() || entry.Path == String("TRAILER!!!"))
                {
                    return Fail(error, "invalid entry path");
                }
                const UInt64 nameSize = static_cast<UInt64>(entry.Path.Length()) + 1ull;
                if (nameSize > 0xFFFFFFFFull || entry.Data.Count() > 0xFFFFFFFFull)
                {
                    return Fail(error, "entry too large");
                }
                WriteHeader(bytes, entry.Path, static_cast<UInt32>(nameSize),
                            static_cast<UInt32>(entry.Data.Count()), entry.Mode, entry.UserId,
                            entry.GroupId, entry.ModificationTime);
                for (SizeType i = 0; i < entry.Path.Length(); ++i)
                {
                    bytes.PushBack(static_cast<Byte>(entry.Path[i]));
                }
                bytes.PushBack(0);
                PadTo4(bytes);
                bytes.AddRange(entry.Data);
                PadTo4(bytes);
            }
            WriteHeader(bytes, String("TRAILER!!!"), 11, 0, 0, 0, 0, 0);
            for (SizeType i = 0; i < 11; ++i)
            {
                bytes.PushBack(static_cast<Byte>("TRAILER!!!"[i]));
            }
            bytes.PushBack(0);
            PadTo4(bytes);
            output = std::move(bytes);
            return true;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static SizeType Align4(SizeType value)
        {
            return (value + 3u) & ~static_cast<SizeType>(3u);
        }

        static void PadTo4(Collections::List<Byte>& bytes)
        {
            while (bytes.Count() % 4 != 0) { bytes.PushBack(0); }
        }

        [[nodiscard]] static bool Match(const Byte* bytes, const char* text)
        {
            for (SizeType i = 0; text[i] != '\0'; ++i)
            {
                if (bytes[i] != static_cast<Byte>(text[i])) { return false; }
            }
            return true;
        }

        [[nodiscard]] static UInt32 ReadHex(const Byte* bytes)
        {
            UInt32 value = 0;
            for (SizeType i = 0; i < 8; ++i)
            {
                const Byte ch = bytes[i];
                UInt32 digit = 0;
                if (ch >= '0' && ch <= '9') { digit = static_cast<UInt32>(ch - '0'); }
                else if (ch >= 'a' && ch <= 'f') { digit = static_cast<UInt32>(ch - 'a' + 10); }
                else if (ch >= 'A' && ch <= 'F') { digit = static_cast<UInt32>(ch - 'A' + 10); }
                value = (value << 4) | digit;
            }
            return value;
        }

        static void AppendHex(Collections::List<Byte>& bytes, UInt32 value)
        {
            const char digits[] = "0123456789abcdef";
            for (int shift = 28; shift >= 0; shift -= 4)
            {
                bytes.PushBack(static_cast<Byte>(digits[(value >> shift) & 0x0Fu]));
            }
        }

        static void WriteHeader(Collections::List<Byte>& bytes, StringView path,
                                UInt32 nameSize, UInt32 fileSize, UInt32 mode,
                                UInt32 userId, UInt32 groupId, UInt32 modified)
        {
            const char magic[] = "070701";
            for (SizeType i = 0; i < 6; ++i) { bytes.PushBack(static_cast<Byte>(magic[i])); }
            AppendHex(bytes, 1);              // ino
            AppendHex(bytes, mode);
            AppendHex(bytes, userId);
            AppendHex(bytes, groupId);
            AppendHex(bytes, 1);              // nlink
            AppendHex(bytes, modified);
            AppendHex(bytes, fileSize);
            AppendHex(bytes, 0);              // devmajor
            AppendHex(bytes, 0);              // devminor
            AppendHex(bytes, 0);              // rdevmajor
            AppendHex(bytes, 0);              // rdevminor
            AppendHex(bytes, nameSize);
            AppendHex(bytes, 0);              // check
            (void)path;
        }
    };
}  // namespace ASL::Formats
#endif
