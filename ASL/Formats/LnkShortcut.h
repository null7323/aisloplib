// ASL/Formats/LnkShortcut.h
// Windows 快捷方式（Shell Link）头部与字符串
#ifndef ASL_FORMATS_LNKSHORTCUT_H
#define ASL_FORMATS_LNKSHORTCUT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>快捷方式信息。</summary>
    struct LnkShortcutInfo
    {
        /// <summary>头部是否有效。</summary>
        bool Valid = false;
        /// <summary>LinkFlags 位域。</summary>
        UInt32 Flags = 0;
        /// <summary>NAME_STRING（描述）。</summary>
        String Name;
        /// <summary>RELATIVE_PATH（相对路径）。</summary>
        String RelativePath;
        /// <summary>WORKING_DIR（工作目录）。</summary>
        String WorkingDirectory;
        /// <summary>COMMAND_LINE_ARGUMENTS（命令行参数）。</summary>
        String Arguments;
        /// <summary>ICON_LOCATION（图标位置）。</summary>
        String IconLocation;
    };

    /// <summary>Shell Link 解析器。</summary>
    class LnkShortcut final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LnkShortcut() = delete;
        /// <summary>头部固定大小（0x4C）。</summary>
        static constexpr SizeType HeaderSize = 0x4C;
        /// <summary>解析快捷方式。</summary>
        /// <param name="data">文件数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>头部合法返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, LnkShortcutInfo& info) noexcept
        {
            info = LnkShortcutInfo();
            if (data == nullptr || count < HeaderSize) { return false; }
            if (Read32(data) != HeaderSize) { return false; }
            if (Read32(data + 4) != 0x00021401u) { return false; }
            info.Valid = true;
            info.Flags = Read32(data + 20);
            SizeType offset = HeaderSize;
            if ((info.Flags & 0x1u) != 0)
            {
                if (offset + 2 > count) { return false; }
                const UInt16 idListSize = static_cast<UInt16>(data[offset] | (data[offset + 1] << 8));
                offset += 2 + idListSize;
            }
            const bool unicode = (info.Flags & 0x80u) != 0;
            if ((info.Flags & 0x4u) != 0 && !ReadString(data, count, offset, unicode, info.Name))
            {
                return false;
            }
            if ((info.Flags & 0x8u) != 0
                && !ReadString(data, count, offset, unicode, info.RelativePath))
            {
                return false;
            }
            if ((info.Flags & 0x10u) != 0
                && !ReadString(data, count, offset, unicode, info.WorkingDirectory))
            {
                return false;
            }
            if ((info.Flags & 0x20u) != 0
                && !ReadString(data, count, offset, unicode, info.Arguments))
            {
                return false;
            }
            if ((info.Flags & 0x40u) != 0
                && !ReadString(data, count, offset, unicode, info.IconLocation))
            {
                return false;
            }
            return true;
        }
        /// <summary>判断是否包含链接目标 IDList。</summary>
        /// <param name="info">信息。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool HasIdList(const LnkShortcutInfo& info) noexcept
        {
            return (info.Flags & 0x1u) != 0;
        }
        /// <summary>判断是否为 Unicode 字符串段。</summary>
        /// <param name="info">信息。</param>
        /// <returns>Unicode 返回 true。</returns>
        [[nodiscard]] static bool IsUnicode(const LnkShortcutInfo& info) noexcept
        {
            return (info.Flags & 0x80u) != 0;
        }
    private:
        /// <summary>读 32 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                | (static_cast<UInt32>(source[2]) << 16) | (static_cast<UInt32>(source[3]) << 24);
        }
        /// <summary>读取 CountedString（16 位计数 + 字符）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">游标（就地推进）。</param>
        /// <param name="unicode">是否 UTF-16LE。</param>
        /// <param name="value">输出字符串（转 UTF-8）。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadString(const Byte* data, SizeType count, SizeType& offset, bool unicode,
                               String& value) noexcept
        {
            if (offset + 2 > count) { return false; }
            const UInt16 characters = static_cast<UInt16>(data[offset] | (data[offset + 1] << 8));
            offset += 2;
            const SizeType bytes = unicode ? static_cast<SizeType>(characters) * 2u
                                           : static_cast<SizeType>(characters);
            if (offset + bytes > count) { return false; }
            value.Clear();
            value.Reserve(count);
            if (!unicode)
            {
                for (SizeType i = 0; i < bytes; ++i) { value.PushBack(static_cast<char>(data[offset + i])); }
            }
            else
            {
                for (SizeType i = 0; i < characters; ++i)
                {
                    const UInt32 code = static_cast<UInt32>(data[offset + i * 2])
                        | (static_cast<UInt32>(data[offset + i * 2 + 1]) << 8);
                    if (code < 0x80)
                    {
                        value.PushBack(static_cast<char>(code));
                    }
                    else if (code < 0x800)
                    {
                        value.PushBack(static_cast<char>(0xC0 | (code >> 6)));
                        value.PushBack(static_cast<char>(0x80 | (code & 0x3F)));
                    }
                    else
                    {
                        value.PushBack(static_cast<char>(0xE0 | (code >> 12)));
                        value.PushBack(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                        value.PushBack(static_cast<char>(0x80 | (code & 0x3F)));
                    }
                }
            }
            offset += bytes;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_LNKSHORTCUT_H
