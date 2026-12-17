// ============================================================================
//  ASL/Formats/Icns.h
//  Apple ICNS 图标容器读写
//
//    * 解析 'icns' 魔数与 4 字节大端总长度；
//    * 每个块含 4 字符类型、4 字节大端长度（含头）与负载；
//    * 写出时重算总长度；截断、超长与尾随数据报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_ICNS_H
#define ASL_FORMATS_ICNS_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>ICNS 图标块。</summary>
    struct IcnsEntry final
    {
        /// <summary>4 字符块类型（如 ic07）。</summary>
        String Type;
        /// <summary>块负载字节。</summary>
        Collections::List<Byte> Data;
    };

    /// <summary>ICNS 图标文档。</summary>
    struct IcnsDocument final
    {
        /// <summary>图标块列表。</summary>
        Collections::List<IcnsEntry> Entries;
    };

    /// <summary>ICNS 容器解析与写出。</summary>
    class Icns final
    {
    public:
        /// <summary>解析 ICNS 二进制。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">输入字节数。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const void* data, SizeType length,
                                        IcnsDocument& output, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const Byte* bytes = static_cast<const Byte*>(data);
            if (bytes == nullptr || length < 8) { return Fail(error, "truncated icns header"); }
            if (bytes[0] != 'i' || bytes[1] != 'c' || bytes[2] != 'n' || bytes[3] != 's')
            {
                return Fail(error, "bad icns magic");
            }
            const UInt32 total = ReadUInt32BE(bytes + 4);
            if (total < 8u || static_cast<UInt64>(total) != static_cast<UInt64>(length))
            {
                return Fail(error, "icns length mismatch");
            }
            IcnsDocument document;
            SizeType offset = 8;
            while (offset < length)
            {
                if (length - offset < 8) { return Fail(error, "truncated entry header"); }
                IcnsEntry entry;
                entry.Type = String(reinterpret_cast<const char*>(bytes + offset), 4);
                const UInt32 size = ReadUInt32BE(bytes + offset + 4);
                if (size < 8u || static_cast<UInt64>(size) > static_cast<UInt64>(length - offset))
                {
                    return Fail(error, "invalid entry length");
                }
                const SizeType payload = static_cast<SizeType>(size - 8u);
                for (SizeType i = 0; i < payload; ++i)
                {
                    entry.Data.PushBack(bytes[offset + 8 + i]);
                }
                document.Entries.PushBack(std::move(entry));
                offset += static_cast<SizeType>(size);
            }
            if (offset != length) { return Fail(error, "trailing bytes"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 ICNS 二进制。</summary>
        /// <param name="document">图标文档。</param>
        /// <param name="output">输出字节（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>写出成功返回 true。</returns>
        [[nodiscard]] static bool Write(const IcnsDocument& document,
                                        Collections::List<Byte>& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            UInt64 total = 8;
            for (const IcnsEntry& entry : document.Entries)
            {
                if (entry.Type.Length() != 4)
                {
                    return Fail(error, "entry type must be 4 characters");
                }
                const UInt64 size = 8ull + static_cast<UInt64>(entry.Data.Count());
                if (size > 0xFFFFFFFFull || total + size > 0xFFFFFFFFull)
                {
                    return Fail(error, "icns too large");
                }
                total += size;
            }
            Collections::List<Byte> bytes;
            bytes.PushBack('i'); bytes.PushBack('c'); bytes.PushBack('n'); bytes.PushBack('s');
            AppendUInt32BE(bytes, static_cast<UInt32>(total));
            for (const IcnsEntry& entry : document.Entries)
            {
                for (SizeType i = 0; i < 4; ++i)
                {
                    bytes.PushBack(static_cast<Byte>(entry.Type[i]));
                }
                AppendUInt32BE(bytes, static_cast<UInt32>(8u + entry.Data.Count()));
                bytes.AddRange(entry.Data);
            }
            output = std::move(bytes);
            return true;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt32 ReadUInt32BE(const Byte* bytes)
        {
            return (static_cast<UInt32>(bytes[0]) << 24) |
                   (static_cast<UInt32>(bytes[1]) << 16) |
                   (static_cast<UInt32>(bytes[2]) << 8) |
                   static_cast<UInt32>(bytes[3]);
        }

        static void AppendUInt32BE(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>((value >> 24) & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>(value & 0xFFu));
        }
    };
}  // namespace ASL::Formats
#endif
