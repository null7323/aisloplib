// ============================================================================
//  ASL/Formats/ArArchive.h
//  Unix ar 归档读写（短文件名格式）
//
//    * 解析 !<arch>\\n 全局头与 60 字节成员头；
//    * 时间戳/UID/GID/模式/大小采用十进制空格填充字段；
//    * 数据按偶数边界用 '\\n' 填充；非法头或截断报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_ARARCHIVE_H
#define ASL_FORMATS_ARARCHIVE_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>ar 归档成员。</summary>
    struct ArMember final
    {
        /// <summary>成员名（最长 15 字符）。</summary>
        String Name;
        /// <summary>修改时间（Unix 秒）。</summary>
        UInt32 ModificationTime = 0;
        /// <summary>用户 ID。</summary>
        UInt32 UserId = 0;
        /// <summary>组 ID。</summary>
        UInt32 GroupId = 0;
        /// <summary>文件模式（八进制数值的十进制写法）。</summary>
        UInt32 Mode = 0;
        /// <summary>成员数据。</summary>
        Collections::List<Byte> Data;
    };

    /// <summary>ar 归档。</summary>
    struct ArArchiveDocument final
    {
        /// <summary>成员列表。</summary>
        Collections::List<ArMember> Members;
    };

    /// <summary>ar 归档解析与写出。</summary>
    class ArArchive final
    {
    public:
        /// <summary>解析 ar 二进制。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">输入字节数。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const void* data, SizeType length,
                                        ArArchiveDocument& output, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const Byte* bytes = static_cast<const Byte*>(data);
            if (bytes == nullptr || length < 8) { return Fail(error, "truncated global header"); }
            if (bytes[0] != '!' || bytes[1] != '<' || bytes[2] != 'a' || bytes[3] != 'r' ||
                bytes[4] != 'c' || bytes[5] != 'h' || bytes[6] != '>' || bytes[7] != '\n')
            {
                return Fail(error, "bad ar magic");
            }
            ArArchiveDocument archive;
            SizeType offset = 8;
            while (offset < length)
            {
                if (length - offset < 60) { return Fail(error, "truncated member header"); }
                if (bytes[offset + 58] != '`' || bytes[offset + 59] != '\n')
                {
                    return Fail(error, "bad member footer");
                }
                const StringView nameField(reinterpret_cast<const char*>(bytes + offset), 16);
                StringView name = nameField.Trim(' ');
                if (name.EndsWith(StringView("/")))
                {
                    name = StringView(name.Data(), name.Length() - 1);
                }
                if (name.IsEmpty() || name[0] == '/')
                {
                    return Fail(error, "unsupported member name");
                }
                UInt32 modified = 0;
                UInt32 userId = 0;
                UInt32 groupId = 0;
                UInt32 mode = 0;
                UInt32 size = 0;
                if (!ParseDecimal(StringView(reinterpret_cast<const char*>(bytes + offset + 16), 12), modified) ||
                    !ParseDecimal(StringView(reinterpret_cast<const char*>(bytes + offset + 28), 6), userId) ||
                    !ParseDecimal(StringView(reinterpret_cast<const char*>(bytes + offset + 34), 6), groupId) ||
                    !ParseDecimal(StringView(reinterpret_cast<const char*>(bytes + offset + 40), 8), mode) ||
                    !ParseDecimal(StringView(reinterpret_cast<const char*>(bytes + offset + 48), 10), size))
                {
                    return Fail(error, "invalid numeric field");
                }
                const SizeType dataStart = offset + 60;
                if (static_cast<UInt64>(dataStart) + size > length)
                {
                    return Fail(error, "truncated member data");
                }
                ArMember member;
                member.Name = String(name);
                member.ModificationTime = modified;
                member.UserId = userId;
                member.GroupId = groupId;
                member.Mode = mode;
                for (UInt32 i = 0; i < size; ++i) { member.Data.PushBack(bytes[dataStart + i]); }
                archive.Members.PushBack(std::move(member));
                SizeType next = dataStart + static_cast<SizeType>(size);
                if ((size & 1u) != 0u)
                {
                    if (next >= length) { return Fail(error, "missing pad byte"); }
                    if (bytes[next] != '\n') { return Fail(error, "bad pad byte"); }
                    ++next;
                }
                offset = next;
            }
            if (offset != length) { return Fail(error, "trailing bytes"); }
            output = std::move(archive);
            return true;
        }

        /// <summary>写出 ar 二进制。</summary>
        /// <param name="archive">归档。</param>
        /// <param name="output">输出字节（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>写出成功返回 true。</returns>
        [[nodiscard]] static bool Write(const ArArchiveDocument& archive,
                                        Collections::List<Byte>& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<Byte> bytes;
            const char magic[] = "!<arch>\n";
            for (SizeType i = 0; i < 8; ++i) { bytes.PushBack(static_cast<Byte>(magic[i])); }
            for (const ArMember& member : archive.Members)
            {
                if (member.Name.IsEmpty() || member.Name.Length() > 15)
                {
                    return Fail(error, "invalid member name");
                }
                AppendField(bytes, member.Name + String("/"), 16);
                AppendField(bytes, FormatDecimal(member.ModificationTime), 12);
                AppendField(bytes, FormatDecimal(member.UserId), 6);
                AppendField(bytes, FormatDecimal(member.GroupId), 6);
                AppendField(bytes, FormatDecimal(member.Mode), 8);
                AppendField(bytes, FormatDecimal(static_cast<UInt32>(member.Data.Count())), 10);
                bytes.PushBack('`'); bytes.PushBack('\n');
                bytes.AddRange(member.Data);
                if ((member.Data.Count() & 1u) != 0u) { bytes.PushBack('\n'); }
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

        [[nodiscard]] static bool ParseDecimal(StringView text, UInt32& output)
        {
            const StringView trimmed = text.Trim();
            if (trimmed.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                const char ch = trimmed[i];
                if (ch < '0' || ch > '9') { return false; }
                value = value * 10ull + static_cast<UInt64>(ch - '0');
                if (value > 4294967295ull) { return false; }
            }
            output = static_cast<UInt32>(value);
            return true;
        }

        [[nodiscard]] static String FormatDecimal(UInt32 value)
        {
            char buffer[16];
            int length = 0;
            if (value == 0) { buffer[length++] = '0'; }
            while (value > 0)
            {
                buffer[length++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            }
            String output;
            while (length > 0) { output.PushBack(buffer[--length]); }
            return output;
        }

        static void AppendField(Collections::List<Byte>& bytes, const String& value,
                                SizeType width)
        {
            for (SizeType i = value.Length(); i < width; ++i) { bytes.PushBack(' '); }
            for (SizeType i = 0; i < value.Length() && i < width; ++i)
            {
                bytes.PushBack(static_cast<Byte>(value[i]));
            }
        }
    };
}  // namespace ASL::Formats
#endif
