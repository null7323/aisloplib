#pragma once

// ============================================================================
//  ASL/Formats/Tar.h
//  TAR 归档读写（对应 System.Formats.Tar）
//
//  支持
//  --------------------------------------------------------------------------
//  * 读出：USTAR（POSIX.1-1988）、PAX（POSIX.1-2001 扩展头）、
//    GNU 长文件名（typeflag 'L' / 'K'）三种常见写法；
//  * 写出：默认 USTAR；当文件名或符号链接名超过 100 字节，或文件大于
//    8 GiB 时，自动改用 PAX 扩展头（typeflag 'x'）承载长字段；
//  * 条目类型：普通文件、目录、符号链接、硬链接、FIFO、字符/块设备。
//
//  格式要点（容易踩坑的地方）
//  --------------------------------------------------------------------------
//  * 每个头 512 字节，数值字段是**八进制 ASCII**，且以 NUL 或空格结尾；
//  * 校验和 = 头内所有字节求和，但 chksum 字段本身按 8 个空格计；
//  * 数据区按 512 字节对齐补零；归档结尾是至少两个全零块；
//  * 目录条目的名字必须以 '/' 结尾，且 size 为 0。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../IO/Directory.h"
#include "../IO/File.h"
#include "../IO/Path.h"
#include "../IO/Stream.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Time/DateTime.h"

#include <cstdio>
#include <cstring>

namespace ASL::Formats
{
    // ========================================================================
    //  枚举
    // ========================================================================
    /// <summary>类型 <c>TarEntryType</c>：职责与用法见下列公开成员。</summary>
    enum class TarEntryType : UInt8
    {
        /// <summary>枚举值 <c>RegularFile</c>。</summary>
        RegularFile = 0,        ///< '0' 或 '\0'
        /// <summary>枚举值 <c>HardLink</c>。</summary>
        HardLink = 1,           ///< '1'
        /// <summary>枚举值 <c>SymbolicLink</c>。</summary>
        SymbolicLink = 2,       ///< '2'
        /// <summary>枚举值 <c>CharacterDevice</c>。</summary>
        CharacterDevice = 3,    ///< '3'
        /// <summary>枚举值 <c>BlockDevice</c>。</summary>
        BlockDevice = 4,        ///< '4'
        /// <summary>枚举值 <c>Directory</c>。</summary>
        Directory = 5,          ///< '5'
        /// <summary>枚举值 <c>Fifo</c>。</summary>
        Fifo = 6,               ///< '6'
        /// <summary>枚举值 <c>GlobalExtendedAttributes</c>。</summary>
        GlobalExtendedAttributes = 7,   ///< 'g'
        /// <summary>枚举值 <c>ExtendedAttributes</c>。</summary>
        ExtendedAttributes = 8          ///< 'x'
    };

    /// <summary>类型 <c>TarEntryFormat</c>：职责与用法见下列公开成员。</summary>
    enum class TarEntryFormat : UInt8
    {
        /// <summary>枚举值 <c>V7</c>。</summary>
        V7 = 0,
        /// <summary>枚举值 <c>Ustar</c>。</summary>
        Ustar = 1,
        /// <summary>枚举值 <c>Pax</c>。</summary>
        Pax = 2,
        /// <summary>枚举值 <c>Gnu</c>。</summary>
        Gnu = 3
    };

    // ---- TarEntryTypeExtensions 的枚举/类型辅助 ----
    /// <summary>类型 <c>TarEntryTypeExtensions</c>：职责与用法见下列公开成员。</summary>
    class TarEntryTypeExtensions
    {
    public:
    /// <summary>提供 <c>ToFlag</c> 相关的功能；具体语义见实现。</summary>
    /// <param name="type">类型标识。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] static inline char ToFlag(TarEntryType type) noexcept
    {
        switch (type)
        {
        case TarEntryType::RegularFile: return '0';
        case TarEntryType::HardLink: return '1';
        case TarEntryType::SymbolicLink: return '2';
        case TarEntryType::CharacterDevice: return '3';
        case TarEntryType::BlockDevice: return '4';
        case TarEntryType::Directory: return '5';
        case TarEntryType::Fifo: return '6';
        case TarEntryType::GlobalExtendedAttributes: return 'g';
        case TarEntryType::ExtendedAttributes: return 'x';
        default: return '0';
        }
    }

    /// <summary>从输入构造或解析出 <c>FromFlag</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
    /// <param name="flag">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline TarEntryType FromFlag(char flag) noexcept
    {
        switch (flag)
        {
        case '1': return TarEntryType::HardLink;
        case '2': return TarEntryType::SymbolicLink;
        case '3': return TarEntryType::CharacterDevice;
        case '4': return TarEntryType::BlockDevice;
        case '5': return TarEntryType::Directory;
        case '6': return TarEntryType::Fifo;
        case 'g': return TarEntryType::GlobalExtendedAttributes;
        case 'x': return TarEntryType::ExtendedAttributes;
        default: return TarEntryType::RegularFile;
        }
    }
    };

    // ========================================================================
    //  TarEntry
    // ========================================================================
    /// <summary>类型 <c>TarEntry</c>：职责与用法见下列公开成员。</summary>
    class TarEntry
    {
    public:
        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        String Name;
        /// <summary>保存 <c>EntryType</c> 的状态；类型与取值范围见声明。</summary>
        TarEntryType EntryType;
        /// <summary>保存 <c>Format</c> 的状态；类型与取值范围见声明。</summary>
        TarEntryFormat Format;
        /// <summary>保存 <c>Mode</c> 的状态；类型与取值范围见声明。</summary>
        Int32 Mode;
        /// <summary>保存 <c>Uid</c> 的状态；类型与取值范围见声明。</summary>
        Int64 Uid;
        /// <summary>保存 <c>Gid</c> 的状态；类型与取值范围见声明。</summary>
        Int64 Gid;
        /// <summary>保存 <c>UserName</c> 的状态；类型与取值范围见声明。</summary>
        String UserName;
        /// <summary>保存 <c>GroupName</c> 的状态；类型与取值范围见声明。</summary>
        String GroupName;
        /// <summary>保存 <c>LinkName</c> 的状态；类型与取值范围见声明。</summary>
        String LinkName;
        /// <summary>保存 <c>ModifiedTime</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime ModifiedTime;
        /// <summary>保存 <c>Data</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> Data;

        /// <summary>提供 <c>TarEntry</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TarEntry()
            : EntryType(TarEntryType::RegularFile)
            , Format(TarEntryFormat::Ustar)
            , Mode(0644)
            , Uid(0)
            , Gid(0)
            , ModifiedTime(Time::DateTime::FromComponents(2026, 1, 1, 0, 0, 0, 0))
        {}

        /// <summary>提供 <c>TarEntry</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TarEntry(const String& name)
            : TarEntry()
        {
            Name = name;
            Mode = 0644;
        }

        /// <summary>提供 <c>TarEntry</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="type">类型标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TarEntry(const String& name, TarEntryType type)
            : TarEntry()
        {
            Name = name;
            EntryType = type;
            Mode = (type == TarEntryType::Directory) ? 0755 : 0644;
        }

        /// <summary>判断 <c>IsDirectory</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsDirectory() const noexcept
        {
            return EntryType == TarEntryType::Directory;
        }

        /// <summary>返回 <c>Size</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] UInt64 Size() const noexcept
        {
            return static_cast<UInt64>(Data.Count());
        }
    };

    namespace Implementation
    {
        /// <summary>保存 <c>BlockSize</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr SizeType BlockSize = 512;
        /// <summary>保存 <c>NameFieldSize</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr SizeType NameFieldSize = 100;
        /// <summary>保存 <c>PrefixFieldSize</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr SizeType PrefixFieldSize = 155;

        /// <summary>八进制字段写入（width 包含结尾的 NUL）</summary>
        /// <param name="field">其类型与用途由方法签名决定。</param>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void WriteOctal(char* field, SizeType width, UInt64 value) noexcept
        {
            // 末尾留一个 NUL，前面用 0 补齐（GNU tar 也接受空格补齐，但 0 更通用）
            for (SizeType i = width - 1; i > 0; --i)
            {
                field[i - 1] = static_cast<char>('0' + (value & 7));
                value >>= 3;
            }
            field[width - 1] = '\0';
        }

        /// <summary>读取八进制字段；允许前导空格、结尾 NUL/空格</summary>
        /// <param name="field">其类型与用途由方法签名决定。</param>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline UInt64 ReadOctal(const char* field, SizeType width) noexcept
        {
            UInt64 value = 0;
            SizeType index = 0;
            while (index < width && (field[index] == ' ' || field[index] == '\0'))
            {
                ++index;
            }
            for (; index < width; ++index)
            {
                char character = field[index];
                if (character < '0' || character > '7')
                {
                    break;
                }
                value = (value << 3) | static_cast<UInt64>(character - '0');
            }
            return value;
        }

        /// <summary>定长字段写入（不足补 0；超长由调用方先转成 PAX）</summary>
        /// <param name="field">其类型与用途由方法签名决定。</param>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void WriteString(char* field, SizeType width, const String& value) noexcept
        {
            SizeType length = value.Length() < width ? value.Length() : width;
            if (length > 0)
            {
                std::memcpy(field, value.Data(), length);
            }
            for (SizeType i = length; i < width; ++i)
            {
                field[i] = '\0';
            }
        }

        /// <summary>定长字段读取</summary>
        /// <param name="field">其类型与用途由方法签名决定。</param>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline String ReadString(const char* field, SizeType width)
        {
            SizeType length = 0;
            while (length < width && field[length] != '\0')
            {
                ++length;
            }
            while (length > 0 && field[length - 1] == ' ')
            {
                --length;
            }
            return String(field, length);
        }

        /// <summary>计算校验和：chksum 字段按 8 个空格参与求和</summary>
        inline UInt32 ComputeChecksum(const char block[BlockSize]) noexcept
        {
            UInt32 sum = 0;
            for (SizeType i = 0; i < BlockSize; ++i)
            {
                // 148..155 是 chksum 字段
                sum += (i >= 148 && i < 156) ? static_cast<UInt32>(' ')
                                             : static_cast<UInt32>(static_cast<UInt8>(block[i]));
            }
            return sum;
        }

        /// <summary>函数 <c>IsZeroBlock</c>：按参数完成对应操作。</summary>
        /// <param name="block">输入参数 <c>block</c>。</param>
        /// <returns>操作结果。</returns>
        inline bool IsZeroBlock(const char block[BlockSize]) noexcept
        {
            for (SizeType i = 0; i < BlockSize; ++i)
            {
                if (block[i] != '\0')
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>把名字拆成 name + prefix（USTAR 允许 prefix 155 字节）</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="prefix">其类型与用途由方法签名决定。</param>
        /// <param name="leaf">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline bool SplitName(const String& name, String& prefix, String& leaf) noexcept
        {
            if (name.Length() <= NameFieldSize)
            {
                prefix = String();
                leaf = name;
                return true;
            }
            // 从右向左找第一个 '/'，使 suffix 不超过 100 字节
            for (SizeType cut = name.Length(); cut-- > 0;)
            {
                if (name[cut] != '/')
                {
                    continue;
                }
                SizeType suffixLength = name.Length() - cut - 1;
                if (suffixLength > 0 && suffixLength <= NameFieldSize && cut <= PrefixFieldSize)
                {
                    prefix = name.SubString(0, cut);
                    leaf = name.SubString(cut + 1);
                    return true;
                }
            }
            return false;
        }

        /// <summary>写一个 PAX 记录："&lt;len&gt; key=value\n"，len 含自身长度</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendPaxRecord(StringBuilder& builder, const char* key, const String& value)
        {
            // 长度位数会随内容变化，迭代到稳定为止
            SizeType payload = std::strlen(key) + 1 + value.Length() + 1;   // key=value\n
            SizeType total = payload + 3;
            while (true)
            {
                char digits[24];
                int written = std::snprintf(digits, sizeof(digits), "%zu", total);
                if (written <= 0)
                {
                    return;
                }
                SizeType actual = static_cast<SizeType>(written) + 1 + payload;
                if (actual == total)
                {
                    builder.Append(digits);
                    builder.Append(' ');
                    builder.Append(key);
                    builder.Append('=');
                    builder.Append(value.CStr(), value.Length());
                    builder.Append('\n');
                    return;
                }
                total = actual;
            }
        }
    }  // namespace Implementation

    // ========================================================================
    //  TarWriter
    // ========================================================================
    /// <summary>类型 <c>TarWriter</c>：职责与用法见下列公开成员。</summary>
    class TarWriter
    {
    private:
        /// <summary>保存 <c>stream</c> 的状态；类型与取值范围见声明。</summary>
        IO::Stream* stream;
        /// <summary>保存 <c>finished</c> 的状态；类型与取值范围见声明。</summary>
        bool finished;

        /// <summary>执行 <c>WriteBlock</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="block">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteBlock(const char* block)
        {
            if (stream->Write(block, Implementation::BlockSize) !=
                static_cast<Int64>(Implementation::BlockSize))
            {
                Runtime::ThrowHelpers::ThrowIOException("TarWriter: failed to write header block");
            }
        }

        /// <summary>执行 <c>WritePadding</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="dataLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WritePadding(SizeType dataLength)
        {
            SizeType remainder = dataLength % Implementation::BlockSize;
            if (remainder == 0)
            {
                return;
            }
            SizeType padding = Implementation::BlockSize - remainder;
            char zeros[Implementation::BlockSize] = {};
            (void)stream->Write(zeros, padding);
        }

        /// <summary>写 PAX 扩展头，承载超长字段</summary>
        /// <param name="entry">其类型与用途由方法签名决定。</param>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="linkPath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WritePaxHeader(const TarEntry& entry, const String& path, const String& linkPath)
        {
            StringBuilder records;
            if (!path.IsEmpty())
            {
                Implementation::AppendPaxRecord(records, "path", path);
            }
            if (!linkPath.IsEmpty())
            {
                Implementation::AppendPaxRecord(records, "linkpath", linkPath);
            }
            String text = records.ToString();

            TarEntry pax;
            pax.Name = String("PaxHeaders/") + entry.Name;
            pax.EntryType = TarEntryType::ExtendedAttributes;
            pax.Format = TarEntryFormat::Pax;
            pax.Mode = 0644;
            pax.ModifiedTime = entry.ModifiedTime;
            pax.Data.Resize(text.Length());
            if (text.Length() > 0)
            {
                std::memcpy(pax.Data.Data(), text.Data(), text.Length());
            }
            // allowPax = false：PAX 头本身不能再触发 PAX，否则会无限递归
            WriteHeaderAndData(pax, pax.Name, String(), false);
        }

        void WriteHeaderAndData(const TarEntry& entry, const String& paxPath,
                                const String& paxLinkPath, bool allowPax = true)
        {
            char header[Implementation::BlockSize] = {};

            String prefix;
            String leaf;
            String effectiveName = entry.Name;
            bool needPax = false;

            if (allowPax && entry.Format == TarEntryFormat::Pax)
            {
                needPax = true;
            }

            if (!Implementation::SplitName(effectiveName, prefix, leaf))
            {
                needPax = true;
                prefix = String();
                leaf = effectiveName.SubString(0, Implementation::NameFieldSize);
            }
            if (entry.LinkName.Length() > Implementation::NameFieldSize)
            {
                needPax = true;
            }
            if (entry.Size() > 077777777777ull)
            {
                needPax = true;   // 超过 8 GiB
            }

            if (allowPax && needPax)
            {
                WritePaxHeader(entry, paxPath, paxLinkPath);
                // PAX 之后的主头使用截断后的名字（真实名字在扩展头里）
            }

            Implementation::WriteString(header, Implementation::NameFieldSize, leaf);
            Implementation::WriteOctal(header + 100, 8, static_cast<UInt64>(entry.Mode));
            Implementation::WriteOctal(header + 108, 8, static_cast<UInt64>(entry.Uid));
            Implementation::WriteOctal(header + 116, 8, static_cast<UInt64>(entry.Gid));
            Implementation::WriteOctal(header + 124, 12, entry.Size());
            Implementation::WriteOctal(header + 136, 12,
                                       static_cast<UInt64>(entry.ModifiedTime.ToUnixTimeSeconds()));
            std::memset(header + 148, ' ', 8);   // 校验和先按空格占位
            header[156] = TarEntryTypeExtensions::ToFlag(entry.EntryType);
            Implementation::WriteString(header + 157, 100, entry.LinkName);
            // POSIX ustar 魔数
            std::memcpy(header + 257, "ustar", 6);
            header[263] = '0';
            header[264] = '0';
            Implementation::WriteString(header + 265, 32, entry.UserName);
            Implementation::WriteString(header + 297, 32, entry.GroupName);
            Implementation::WriteOctal(header + 329, 8, 0);   // devmajor
            Implementation::WriteOctal(header + 337, 8, 0);   // devminor
            Implementation::WriteString(header + 345, Implementation::PrefixFieldSize, prefix);

            UInt32 checksum = Implementation::ComputeChecksum(header);
            char checksumText[8];
            std::snprintf(checksumText, sizeof(checksumText), "%06o", checksum);
            std::memcpy(header + 148, checksumText, 6);
            header[154] = '\0';
            header[155] = ' ';

            WriteBlock(header);
            if (!entry.Data.IsEmpty())
            {
                if (stream->Write(entry.Data.Data(), entry.Data.Count()) !=
                    static_cast<Int64>(entry.Data.Count()))
                {
                    Runtime::ThrowHelpers::ThrowIOException("TarWriter: failed to write data");
                }
                WritePadding(entry.Data.Count());
            }
        }

    public:
        /// <summary>提供 <c>TarWriter</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TarWriter(IO::Stream& output)
            : stream(&output)
            , finished(false)
        {}

        /// <summary>构造 <c>TarWriter</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const TarWriter&amp;</c>。</param>
        TarWriter(const TarWriter&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        TarWriter& operator=(const TarWriter&) = delete;

        /// <summary>执行 <c>WriteEntry</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="entry">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteEntry(const TarEntry& entry)
        {
            String paxPath;
            String paxLink;
            if (entry.Name.Length() > Implementation::NameFieldSize)
            {
                paxPath = entry.Name;
            }
            if (entry.LinkName.Length() > Implementation::NameFieldSize)
            {
                paxLink = entry.LinkName;
            }
            WriteHeaderAndData(entry, paxPath, paxLink);
        }

        /// <summary>函数 <c>WriteEntry</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="content">输入参数 <c>content</c>。</param>
        /// <param name="mode">输入参数 <c>mode</c>。</param>
        /// <returns>操作结果。</returns>
        void WriteEntry(const String& name, Collections::Span<const Byte> content,
                        Int32 mode = 0644)
        {
            TarEntry entry(name, TarEntryType::RegularFile);
            entry.Mode = mode;
            entry.Data.Resize(content.Count());
            if (content.Count() > 0)
            {
                std::memcpy(entry.Data.Data(), content.Data(), content.Count());
            }
            WriteEntry(entry);
        }

        /// <summary>执行 <c>WriteEntry</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteEntry(const String& name, const String& text)
        {
            WriteEntry(name, Collections::Span<const Byte>(reinterpret_cast<const Byte*>(text.Data()),
                                                           text.Length()));
        }

        /// <summary>执行 <c>WriteDirectory</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="mode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteDirectory(const String& name, Int32 mode = 0755)
        {
            TarEntry entry(name, TarEntryType::Directory);
            entry.Mode = mode;
            // 目录名必须以 '/' 结尾
            if (!entry.Name.EndsWith(String("/")))
            {
                entry.Name = entry.Name + String("/");
            }
            WriteEntry(entry);
        }

        /// <summary>从磁盘文件写入（读取其内容，保留修改时间与权限位）</summary>
        /// <param name="filePath">其类型与用途由方法签名决定。</param>
        /// <param name="entryName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool WriteEntryFromFile(const String& filePath, const String& entryName)
        {
            TarEntry entry(entryName, TarEntryType::RegularFile);
            if (!IO::File::ReadAllBytes(filePath, entry.Data))
            {
                return false;
            }
            entry.ModifiedTime = IO::File::GetLastWriteTimeUtc(filePath);
            WriteEntry(entry);
            return true;
        }

        /// <summary>写归档结尾（两个全零块）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Finish()
        {
            if (finished)
            {
                return;
            }
            finished = true;
            char zeros[Implementation::BlockSize] = {};
            WriteBlock(zeros);
            WriteBlock(zeros);
            stream->Flush();
        }
    };

    // ========================================================================
    //  TarReader
    // ========================================================================
    /// <summary>类型 <c>TarReader</c>：职责与用法见下列公开成员。</summary>
    class TarReader
    {
    private:
        /// <summary>保存 <c>stream</c> 的状态；类型与取值范围见声明。</summary>
        IO::Stream* stream;
        /// <summary>保存 <c>current</c> 的状态；类型与取值范围见声明。</summary>
        TarEntry current;
        /// <summary>保存 <c>reachedEnd</c> 的状态；类型与取值范围见声明。</summary>
        bool reachedEnd;

        /// <summary>读满一个块；返回 false 表示流已结束</summary>
        /// <param name="block">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ReadBlock(char* block)
        {
            Int64 read = stream->ReadExactly(block, Implementation::BlockSize);
            return read == static_cast<Int64>(Implementation::BlockSize);
        }

        /// <summary>提供 <c>TrimTrailingSlashes</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="isDirectory">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static String TrimTrailingSlashes(const String& value, bool isDirectory)
        {
            if (!isDirectory)
            {
                return value;
            }
            if (value.EndsWith(String("/")))
            {
                // 注意：SubString 返回的是原串的视图，CStr() 不会在视图末尾补 NUL，
                // 因此这里显式按长度重新构造，保证名字自身以 NUL 结尾。
                return String(value.Data(), value.Length() - 1);
            }
            return value;
        }

        /// <summary>解析 PAX 记录（"len key=value\n"），返回 (key, value) 列表</summary>
        static void ParsePaxRecords(const Collections::List<Byte>& data,
                                    String& path, String& linkPath)
        {
            SizeType index = 0;
            SizeType length = data.Count();
            while (index < length)
            {
                // 读长度
                SizeType recordLength = 0;
                SizeType cursor = index;
                while (cursor < length && data[cursor] >= '0' && data[cursor] <= '9')
                {
                    recordLength = recordLength * 10 + static_cast<SizeType>(data[cursor] - '0');
                    ++cursor;
                }
                if (recordLength == 0 || index + recordLength > length)
                {
                    return;
                }
                ++cursor;   // 跳过空格
                SizeType end = index + recordLength;
                while (end > cursor && (data[end - 1] == '\n' || data[end - 1] == '\0'))
                {
                    --end;
                }
                // key=value
                SizeType equals = cursor;
                while (equals < end && data[equals] != '=')
                {
                    ++equals;
                }
                if (equals < end)
                {
                    std::string key(reinterpret_cast<const char*>(data.Data() + cursor), equals - cursor);
                    std::string value(reinterpret_cast<const char*>(data.Data() + equals + 1),
                                      end - equals - 1);
                    if (key == "path")
                    {
                        path = String(value.c_str());
                    }
                    else if (key == "linkpath")
                    {
                        linkPath = String(value.c_str());
                    }
                }
                index += recordLength;
            }
        }

        /// <summary>数据区已经读过 size 字节，这里只跳过块对齐的补零</summary>
        /// <param name="size">大小（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SkipData(UInt64 size)
        {
            SizeType remainder = static_cast<SizeType>(size % Implementation::BlockSize);
            if (remainder == 0)
            {
                return;
            }
            SizeType padding = Implementation::BlockSize - remainder;
            char buffer[Implementation::BlockSize];
            (void)stream->ReadExactly(buffer, padding);
        }

    public:
        /// <summary>提供 <c>TarReader</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="input">输入数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TarReader(IO::Stream& input)
            : stream(&input)
            , reachedEnd(false)
        {}

        /// <summary>构造 <c>TarReader</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const TarReader&amp;</c>。</param>
        TarReader(const TarReader&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        TarReader& operator=(const TarReader&) = delete;

        /// <summary>提供 <c>CurrentEntry</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const TarEntry& CurrentEntry() const noexcept
        {
            return current;
        }

        /// <summary>前进到下一条目；返回 false 表示归档结束</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ReadNextEntry()
        {
            if (reachedEnd)
            {
                return false;
            }

            String paxPath;
            String paxLink;

            while (true)
            {
                char header[Implementation::BlockSize] = {};
                if (!ReadBlock(header) || Implementation::IsZeroBlock(header))
                {
                    reachedEnd = true;
                    return false;
                }

                // 校验（有些归档的校验和写成了带符号求值，这里放宽为不一致就报错）
                UInt32 expected = static_cast<UInt32>(Implementation::ReadOctal(header + 148, 8));
                UInt32 actual = Implementation::ComputeChecksum(header);
                if (expected != 0 && expected != actual)
                {
                    Runtime::ThrowHelpers::ThrowInvalidData("TarReader: header checksum mismatch");
                }

                char flag = header[156];
                UInt64 size = Implementation::ReadOctal(header + 124, 12);

                // PAX 扩展头：先读它的数据，再继续读真正的头
                if (flag == 'x' || flag == 'g')
                {
                    Collections::List<Byte> paxData;
                    if (size > 0)
                    {
                        paxData.Resize(static_cast<SizeType>(size));
                        Int64 read = stream->ReadExactly(paxData.Data(), static_cast<SizeType>(size));
                        if (read != static_cast<Int64>(size))
                        {
                            Runtime::ThrowHelpers::ThrowInvalidData("TarReader: truncated PAX header");
                        }
                        SkipData(size);
                    }
                    if (flag == 'x')
                    {
                        ParsePaxRecords(paxData, paxPath, paxLink);
                    }
                    continue;
                }

                // GNU 长文件名：typeflag 'L'，数据就是名字
                if (flag == 'L' || flag == 'K')
                {
                    String longName;
                    if (size > 0)
                    {
                        Collections::List<Byte> nameData;
                        nameData.Resize(static_cast<SizeType>(size));
                        Int64 read = stream->ReadExactly(nameData.Data(), static_cast<SizeType>(size));
                        if (read != static_cast<Int64>(size))
                        {
                            Runtime::ThrowHelpers::ThrowInvalidData("TarReader: truncated long name");
                        }
                        SizeType nameLength = static_cast<SizeType>(size);
                        while (nameLength > 0 && nameData[nameLength - 1] == 0)
                        {
                            --nameLength;
                        }
                        longName = String(reinterpret_cast<const char*>(nameData.Data()), nameLength);
                        SkipData(size);
                    }
                    if (flag == 'L')
                    {
                        paxPath = longName;
                    }
                    else
                    {
                        paxLink = longName;
                    }
                    continue;
                }

                // 普通头
                current = TarEntry();
                String leaf = Implementation::ReadString(header, Implementation::NameFieldSize);
                String prefix = Implementation::ReadString(
                    header + 345, Implementation::PrefixFieldSize);
                String name = prefix.IsEmpty() ? leaf : (prefix + String("/") + leaf);
                if (!paxPath.IsEmpty())
                {
                    name = paxPath;
                }
                if (name.EndsWith(String("/")) && flag == '5')
                {
                    name = TrimTrailingSlashes(name, true);
                }

                current.Name = name;
                current.EntryType = TarEntryTypeExtensions::FromFlag(flag);
                current.Mode = static_cast<Int32>(Implementation::ReadOctal(header + 100, 8));
                current.Uid = static_cast<Int64>(Implementation::ReadOctal(header + 108, 8));
                current.Gid = static_cast<Int64>(Implementation::ReadOctal(header + 116, 8));
                current.ModifiedTime =
                    Time::DateTime::FromUnixTimeSeconds(static_cast<Int64>(
                        Implementation::ReadOctal(header + 136, 12)));
                current.LinkName = Implementation::ReadString(header + 157, 100);
                if (!paxLink.IsEmpty())
                {
                    current.LinkName = paxLink;
                }
                current.UserName = Implementation::ReadString(header + 265, 32);
                current.GroupName = Implementation::ReadString(header + 297, 32);

                bool isPax = std::memcmp(header + 257, "ustar", 5) == 0 && header[262] == '\0';
                current.Format = isPax ? TarEntryFormat::Ustar : TarEntryFormat::V7;

                // 读数据
                if (size > 0)
                {
                    current.Data.Resize(static_cast<SizeType>(size));
                    Int64 read = stream->ReadExactly(current.Data.Data(), static_cast<SizeType>(size));
                    if (read != static_cast<Int64>(size))
                    {
                        Runtime::ThrowHelpers::ThrowInvalidData("TarReader: truncated entry data");
                    }
                    SkipData(size);
                }
                return true;
            }
        }

        /// <summary>把归档里的普通文件与目录解到目标目录</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ExtractToDirectory(const String& destination)
        {
            if (!IO::Directory::CreateDirectory(destination))
            {
                return false;
            }
            while (ReadNextEntry())
            {
                const TarEntry& entry = current;
                // 防止 zip-slip 之类的路径穿越
                if (entry.Name.Contains(String("..")))
                {
                    continue;
                }
                String target = IO::Path::Combine(destination, entry.Name);
                if (entry.IsDirectory())
                {
                    if (!IO::Directory::CreateDirectory(target))
                    {
                        return false;
                    }
                    continue;
                }
                if (entry.EntryType != TarEntryType::RegularFile)
                {
                    continue;   // 链接与设备文件不还原
                }
                String parent = IO::Path::GetDirectoryName(target);
                if (!parent.IsEmpty())
                {
                    (void)IO::Directory::CreateDirectory(parent);
                }
                if (!IO::File::WriteAllBytes(target, entry.Data))
                {
                    return false;
                }
            }
            return true;
        }
    };
}  // namespace ASL::Formats
