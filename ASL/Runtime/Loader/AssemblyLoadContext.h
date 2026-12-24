#pragma once

// ============================================================================
//  ASL/Runtime/Loader/AssemblyLoadContext.h
//  程序集装载上下文 —— 对应 System.Runtime.Loader.AssemblyLoadContext
//
//  本库运行在 C++ 进程里，没有 CLR，因此"装载程序集"指的是：
//  **读取磁盘上的托管 PE，解析 CLI 头与元数据根，暴露程序集身份与元数据流**。
//  不会执行 IL（要执行请交给 .NET 运行时）。
//
//  支持
//  --------------------------------------------------------------------------
//  * AssemblyName：Name / Version / CultureName / PublicKeyToken，
//    Parse("Name, Version=1.0.0.0, Culture=neutral") 与 ToString()
//  * PeImage：DOS/PE/COFF/Optional 头 → CLI 头（data directory 14）→
//    "BSJB" 元数据根 → 版本字符串 + 五个流的偏移与大小
//  * AssemblyLoadContext：Default()、LoadFromAssemblyPath、LoadFromStream、
//    LoadFromAssemblyName、Assemblies()、Resolving 回调、Unload
//
//  边界
//  --------------------------------------------------------------------------
//  * 不解析类型表（要看类型请用 Reflection::Metadata 的读者，或直接读 #~ 流）
//  * 不加载依赖（Resolving 回调收到名字后由调用方自行返回程序集）
//  * 不执行静态构造函数、不做 JIT
// ============================================================================

#include "../../Collections/Dictionary.h"
#include "../../Collections/List.h"
#include "../../Core/Delegate.h"
#include "../../Core/Types.h"
#include "../../IO/File.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../Convert.h"

#include <cstdlib>
#include <functional>

namespace ASL::Runtime::Loader
{
    // ========================================================================
    //  AssemblyName
    // ========================================================================
    /// <summary>类型 <c>AssemblyName</c>：职责与用法见下列公开成员。</summary>
    class AssemblyName
    {
    public:
        /// <summary>提供 <c>AssemblyName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        AssemblyName() = default;

        /// <summary>提供 <c>AssemblyName</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit AssemblyName(const String& name) : assemblyName(name) {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept { return assemblyName; }
        /// <summary>设置 <c>SetName</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetName(const String& value) { assemblyName = value; }

        /// <summary>提供 <c>Major</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Major() const noexcept { return versionMajor; }
        /// <summary>提供 <c>Minor</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Minor() const noexcept { return versionMinor; }
        /// <summary>构造并返回 <c>Build</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Build() const noexcept { return versionBuild; }
        /// <summary>提供 <c>Revision</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Revision() const noexcept { return versionRevision; }

        /// <summary>设置 <c>SetVersion</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="major">其类型与用途由方法签名决定。</param>
        /// <param name="minor">其类型与用途由方法签名决定。</param>
        /// <param name="build">其类型与用途由方法签名决定。</param>
        /// <param name="revision">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetVersion(Int32 major, Int32 minor, Int32 build, Int32 revision) noexcept
        {
            versionMajor = major;
            versionMinor = minor;
            versionBuild = build;
            versionRevision = revision;
        }

        /// <summary>提供 <c>CultureName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& CultureName() const noexcept { return culture; }
        /// <summary>设置 <c>SetCultureName</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetCultureName(const String& value) { culture = value; }

        /// <summary>提供 <c>PublicKeyToken</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& PublicKeyToken() const noexcept { return publicKeyToken; }
        /// <summary>设置 <c>SetPublicKeyToken</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPublicKeyToken(const String& value) { publicKeyToken = value; }

        /// <summary>"Name, Version=1.2.3.4, Culture=neutral, PublicKeyToken=..."</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append(assemblyName.CStr());
            builder.Append(", Version=");
            builder.Append(Runtime::Convert::ToString(static_cast<Int64>(versionMajor)));
            builder.Append('.');
            builder.Append(Runtime::Convert::ToString(static_cast<Int64>(versionMinor)));
            builder.Append('.');
            builder.Append(Runtime::Convert::ToString(static_cast<Int64>(versionBuild)));
            builder.Append('.');
            builder.Append(Runtime::Convert::ToString(static_cast<Int64>(versionRevision)));
            builder.Append(", Culture=");
            builder.Append(culture.IsEmpty() ? "neutral" : culture.CStr());
            if (!publicKeyToken.IsEmpty())
            {
                builder.Append(", PublicKeyToken=");
                builder.Append(publicKeyToken.CStr());
            }
            return builder.ToStringMove();
        }

        /// <summary>解析 "Name, Version=x.y.z.w, Culture=..., PublicKeyToken=..."</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static AssemblyName Parse(const String& text)
        {
            AssemblyName result;
            Collections::List<String> parts;
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType comma = text.IndexOf(',', start);
                const String part = comma == InvalidIndex
                                        ? text.SubString(start, text.Length() - start)
                                        : text.SubString(start, comma - start);
                parts.PushBack(Trim(part));
                if (comma == InvalidIndex)
                {
                    break;
                }
                start = comma + 1;
            }
            if (parts.IsEmpty())
            {
                return result;
            }
            result.assemblyName = parts[0];
            for (SizeType i = 1; i < parts.Count(); ++i)
            {
                const SizeType equals = parts[i].IndexOf('=');
                if (equals == InvalidIndex)
                {
                    continue;
                }
                const String key = Trim(parts[i].SubString(0, equals));
                const String value = Trim(parts[i].SubString(equals + 1,
                                                            parts[i].Length() - equals - 1));
                if (key.CompareTo(String("Version")) == 0)
                {
                    Int32 numbers[4] = { 0, 0, 0, 0 };
                    Int32 index = 0;
                    SizeType position = 0;
                    while (position < value.Length() && index < 4)
                    {
                        SizeType dot = value.IndexOf('.', position);
                        const String piece = dot == InvalidIndex
                                                 ? value.SubString(position, value.Length() - position)
                                                 : value.SubString(position, dot - position);
                        const char* begin = piece.CStr();
                        char* end = nullptr;
                        const long long parsed = std::strtoll(begin, &end, 10);
                        if (end != begin)
                        {
                            numbers[index] = static_cast<Int32>(parsed);
                        }
                        ++index;
                        if (dot == InvalidIndex)
                        {
                            break;
                        }
                        position = dot + 1;
                    }
                    result.SetVersion(numbers[0], numbers[1], numbers[2], numbers[3]);
                }
                else if (key.CompareTo(String("Culture")) == 0)
                {
                    result.culture = value.CompareTo(String("neutral")) == 0 ? String() : value;
                }
                else if (key.CompareTo(String("PublicKeyToken")) == 0)
                {
                    result.publicKeyToken = value;
                }
            }
            return result;
        }

    private:
        /// <summary>提供 <c>Trim</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType begin = 0;
            SizeType end = text.Length();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t'))
            {
                ++begin;
            }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t'))
            {
                --end;
            }
            return text.SubString(begin, end - begin);
        }

        /// <summary>保存 <c>assemblyName</c> 的状态；类型与取值范围见声明。</summary>
        String assemblyName;
        /// <summary>保存 <c>culture</c> 的状态；类型与取值范围见声明。</summary>
        String culture;
        /// <summary>保存 <c>publicKeyToken</c> 的状态；类型与取值范围见声明。</summary>
        String publicKeyToken;
        /// <summary>保存 <c>versionMajor</c> 的状态；类型与取值范围见声明。</summary>
        Int32 versionMajor = 0;
        /// <summary>保存 <c>versionMinor</c> 的状态；类型与取值范围见声明。</summary>
        Int32 versionMinor = 0;
        /// <summary>保存 <c>versionBuild</c> 的状态；类型与取值范围见声明。</summary>
        Int32 versionBuild = 0;
        /// <summary>保存 <c>versionRevision</c> 的状态；类型与取值范围见声明。</summary>
        Int32 versionRevision = 0;
    };

    // ========================================================================
    //  PeImage —— 托管 PE 的结构读取
    // ========================================================================
    /// <summary>类型 <c>PeImage</c>：职责与用法见下列公开成员。</summary>
    class PeImage
    {
    public:
        /// <summary>类型 <c>MetadataStream</c>：职责与用法见下列公开成员。</summary>
        struct MetadataStream
        {
            /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
            String name;
            /// <summary>字段 <c>offset</c>：保存所属类型的状态。</summary>
            UInt32 offset = 0;   // 相对元数据根
            /// <summary>保存 <c>size</c> 的状态；类型与取值范围见声明。</summary>
            UInt32 size = 0;
        };

        /// <summary>判断 <c>IsManaged</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsManaged() const noexcept { return metadataOffset != 0; }
        /// <summary>提供 <c>MetadataVersion</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& MetadataVersion() const noexcept { return metadataVersion; }
        /// <summary>提供 <c>MetadataOffset</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 MetadataOffset() const noexcept { return metadataOffset; }
        /// <summary>提供 <c>MetadataSize</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 MetadataSize() const noexcept { return metadataSize; }
        /// <summary>提供 <c>Streams</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<MetadataStream>& Streams() const noexcept
        {
            return streams;
        }
        /// <summary>判断 <c>IsPe32Plus</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsPe32Plus() const noexcept { return pe32Plus; }
        /// <summary>提供 <c>Machine</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt16 Machine() const noexcept { return machine; }
        /// <summary>提供 <c>Bytes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Byte>& Bytes() const noexcept { return data; }

        /// <summary>某个流在缓冲区里的绝对偏移</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 StreamAbsoluteOffset(const String& name) const
        {
            const SizeType streamsCount = streams.Count();
            for (SizeType i = 0; i < streamsCount; ++i)
            {
                if (streams[i].name.CompareTo(name) == 0)
                {
                    return metadataOffset + streams[i].offset;
                }
            }
            return 0;
        }

        /// <summary>执行 <c>Load</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Load(const Byte* bytes, SizeType length)
        {
            data.Clear();
            if (bytes == nullptr || length < 0x40)
            {
                return false;
            }
            data.PushRange(bytes, length);

            if (data[0] != 'M' || data[1] != 'Z')
            {
                return false;
            }
            const UInt32 peOffset = ReadU32(0x3C);
            if (peOffset + 24 > length ||
                data[peOffset] != 'P' || data[peOffset + 1] != 'E')
            {
                return false;
            }
            machine = static_cast<UInt16>(ReadU16(peOffset + 4));
            const UInt16 optionalHeaderSize = static_cast<UInt16>(ReadU16(peOffset + 20));
            if (optionalHeaderSize < 96)
            {
                return false;
            }
            const UInt32 optionalHeader = peOffset + 24;
            const UInt16 magic = static_cast<UInt16>(ReadU16(optionalHeader));
            pe32Plus = magic == 0x20B;
            const UInt32 dataDirectoryOffset = optionalHeader +
                                               (pe32Plus ? 112u : 96u);
            // data directory[14] = CLI 头
            const UInt32 directories = pe32Plus ? ReadU32(optionalHeader + 108)
                                                : ReadU32(optionalHeader + 92);
            if (directories <= 14)
            {
                return false;
            }
            const UInt32 cliRva = ReadU32(dataDirectoryOffset + 14 * 8);
            const UInt32 cliSize = ReadU32(dataDirectoryOffset + 14 * 8 + 4);
            if (cliRva == 0 || cliSize < 16)
            {
                return false;
            }
            const UInt32 cliOffset = RvaToOffset(cliRva, peOffset, optionalHeaderSize);
            if (cliOffset == 0 || cliOffset + 72 > length)
            {
                return false;
            }
            // IMAGE_COR20_HEADER: cb(4) MajorRuntimeVersion(2) Minor(2)
            //   MetaData RVA(4) Size(4) Flags(4) EntryPointToken(4) ...
            const UInt32 metadataRva = ReadU32(cliOffset + 8);
            metadataSize = ReadU32(cliOffset + 12);
            entryPointToken = ReadU32(cliOffset + 20);
            flags = ReadU32(cliOffset + 16);
            if (metadataRva == 0 || metadataSize < 16)
            {
                return false;
            }
            metadataOffset = RvaToOffset(metadataRva, peOffset, optionalHeaderSize);
            if (metadataOffset == 0 || metadataOffset + metadataSize > length)
            {
                return false;
            }
            if (ReadU32(metadataOffset) != 0x424A5342)   // "BSJB"
            {
                metadataOffset = 0;
                return false;
            }
            // 版本字符串：偏移 12 起，长度 4 字节，之后是 NUL 结尾的字符串
            const UInt32 versionLength = ReadU32(metadataOffset + 12);
            if (versionLength > 256 || metadataOffset + 16 + versionLength > length)
            {
                return false;
            }
            {
                StringBuilder versionBuilder;
                const char* versionText =
                    reinterpret_cast<const char*>(data.Data() + metadataOffset + 16);
                for (UInt32 i = 0; i < versionLength && versionText[i] != '\0'; ++i)
                {
                    versionBuilder.Append(versionText[i]);
                }
                metadataVersion = versionBuilder.ToString();
            }

            // 流头：版本字符串之后（4 字节对齐）→ flags(2) streams(2)
            UInt32 position = metadataOffset + 16 + versionLength;
            position = (position + 3) & ~3u;
            if (position + 4 > length)
            {
                return false;
            }
            const UInt16 streamCount = static_cast<UInt16>(ReadU16(position + 2));
            position += 4;
            for (UInt16 i = 0; i < streamCount && position + 8 <= length; ++i)
            {
                const UInt32 streamOffset = ReadU32(position);
                const UInt32 streamSize = ReadU32(position + 4);
                position += 8;
                // 流名：NUL 结尾，4 字节对齐
                StringBuilder nameBuilder;
                while (position < length && data[position] != 0)
                {
                    nameBuilder.Append(static_cast<char>(data[position]));
                    ++position;
                }
                ++position;
                position = (position + 3) & ~3u;
                MetadataStream stream;
                stream.name = nameBuilder.ToString();
                stream.offset = streamOffset;
                stream.size = streamSize;
                streams.PushBack(stream);
            }
            return true;
        }

        /// <summary>提供 <c>EntryPointToken</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 EntryPointToken() const noexcept { return entryPointToken; }
        /// <summary>提供 <c>Flags</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 Flags() const noexcept { return flags; }

    private:
        /// <summary>执行 <c>ReadU16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 ReadU16(SizeType offset) const noexcept
        {
            if (offset + 2 > data.Count())
            {
                return 0;
            }
            return static_cast<UInt32>(data[offset]) |
                   (static_cast<UInt32>(data[offset + 1]) << 8);
        }

        /// <summary>执行 <c>ReadU32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 ReadU32(SizeType offset) const noexcept
        {
            if (offset + 4 > data.Count())
            {
                return 0;
            }
            return static_cast<UInt32>(data[offset]) |
                   (static_cast<UInt32>(data[offset + 1]) << 8) |
                   (static_cast<UInt32>(data[offset + 2]) << 16) |
                   (static_cast<UInt32>(data[offset + 3]) << 24);
        }

        /// <summary>RVA → 文件偏移（遍历节表）</summary>
        [[nodiscard]] UInt32 RvaToOffset(UInt32 rva, UInt32 peOffset,
                                          UInt16 optionalHeaderSize) const noexcept
        {
            const UInt16 sectionCount = static_cast<UInt16>(ReadU16(peOffset + 6));
            const SizeType sectionTable = peOffset + 24 + optionalHeaderSize;
            for (UInt16 i = 0; i < sectionCount; ++i)
            {
                const SizeType entry = sectionTable + static_cast<SizeType>(i) * 40;
                if (entry + 40 > data.Count())
                {
                    break;
                }
                const UInt32 virtualSize = ReadU32(entry + 8);
                const UInt32 virtualAddress = ReadU32(entry + 12);
                const UInt32 rawSize = ReadU32(entry + 16);
                const UInt32 rawPointer = ReadU32(entry + 20);
                const UInt32 span = virtualSize > rawSize ? virtualSize : rawSize;
                if (rva >= virtualAddress && rva < virtualAddress + span)
                {
                    return rawPointer + (rva - virtualAddress);
                }
            }
            return 0;
        }

        /// <summary>保存 <c>data</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> data;
        /// <summary>保存 <c>streams</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<MetadataStream> streams;
        /// <summary>保存 <c>metadataVersion</c> 的状态；类型与取值范围见声明。</summary>
        String metadataVersion;
        /// <summary>保存 <c>metadataOffset</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 metadataOffset = 0;
        /// <summary>保存 <c>metadataSize</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 metadataSize = 0;
        /// <summary>保存 <c>entryPointToken</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 entryPointToken = 0;
        /// <summary>保存 <c>flags</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 flags = 0;
        /// <summary>保存 <c>machine</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 machine = 0;
        /// <summary>保存 <c>pe32Plus</c> 的状态；类型与取值范围见声明。</summary>
        bool pe32Plus = false;
    };

    // ========================================================================
    //  Assembly
    // ========================================================================
    /// <summary>类型 <c>Assembly</c>：职责与用法见下列公开成员。</summary>
    class Assembly
    {
    public:
        /// <summary>提供 <c>Assembly</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Assembly() = default;

        /// <summary>获取 <c>GetName</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const AssemblyName& GetName() const noexcept { return name; }
        /// <summary>提供 <c>FullName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& FullName() const { return fullName; }
        /// <summary>提供 <c>Location</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Location() const noexcept { return location; }
        /// <summary>提供 <c>Image</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const PeImage& Image() const noexcept { return image; }
        /// <summary>判断 <c>IsDynamic</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsDynamic() const noexcept { return false; }
        /// <summary>提供 <c>EntryPointToken</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 EntryPointToken() const noexcept { return image.EntryPointToken(); }

        /// <summary>判断 <c>IsLoaded</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsLoaded() const noexcept { return loaded; }

    private:
        friend class AssemblyLoadContext;

        /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
        AssemblyName name;
        /// <summary>保存 <c>fullName</c> 的状态；类型与取值范围见声明。</summary>
        String fullName;
        /// <summary>保存 <c>location</c> 的状态；类型与取值范围见声明。</summary>
        String location;
        /// <summary>保存 <c>image</c> 的状态；类型与取值范围见声明。</summary>
        PeImage image;
        /// <summary>保存 <c>loaded</c> 的状态；类型与取值范围见声明。</summary>
        bool loaded = false;
    };

    // ========================================================================
    //  AssemblyLoadContext
    // ========================================================================
    /// <summary>类型 <c>AssemblyLoadContext</c>：职责与用法见下列公开成员。</summary>
    class AssemblyLoadContext
    {
    public:
        /// <summary>别名 <c>ResolvingHandler</c>：等价于声明中的目标类型。</summary>
        using ResolvingHandler = Delegate<Assembly*(const AssemblyName&)>;

        /// <summary>提供 <c>AssemblyLoadContext</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit AssemblyLoadContext(String name = String())
            : contextName(std::move(name))
        {}

        /// <summary>提供 <c>~AssemblyLoadContext</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~AssemblyLoadContext() = default;

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept { return contextName; }

        /// <summary>提供 <c>Default</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static AssemblyLoadContext& Default()
        {
            static AssemblyLoadContext instance(String("Default"));
            return instance;
        }

        /// <summary>从路径装载（读取 PE + 元数据根，不执行 IL）</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Assembly* LoadFromAssemblyPath(const String& path)
        {
            Collections::List<Byte> bytes;
            if (!IO::File::ReadAllBytes(path, bytes))
            {
                return nullptr;
            }
            Assembly* assembly = LoadFromBytes(bytes.Data(), bytes.Count(), path);
            return assembly;
        }

        /// <summary>函数 <c>LoadFromStream</c>：按参数完成对应操作。</summary>
        /// <param name="bytes">输入参数 <c>bytes</c>。</param>
        /// <param name="nameHint">输入参数 <c>nameHint</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Assembly* LoadFromStream(const Collections::List<Byte>& bytes,
                                                const String& nameHint = String())
        {
            return LoadFromBytes(bytes.Data(), bytes.Count(), nameHint);
        }

        /// <summary>按名字装载：先查已装，再走 Resolving 回调</summary>
        /// <param name="requested">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Assembly* LoadFromAssemblyName(const AssemblyName& requested)
        {
            for (SizeType i = 0; i < loaded.Count(); ++i)
            {
                if (loaded[i].name.Name().CompareTo(requested.Name()) == 0)
                {
                    return &loaded[i];
                }
            }
            if (resolving)
            {
                Assembly* resolved = resolving(requested);
                if (resolved != nullptr)
                {
                    return resolved;
                }
            }
            return nullptr;
        }

        /// <summary>设置 <c>SetResolving</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="handler">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetResolving(ResolvingHandler handler) { resolving = std::move(handler); }

        /// <summary>提供 <c>Assemblies</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Assembly>& Assemblies() const noexcept
        {
            return loaded;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return loaded.Count(); }

        /// <summary>卸载：这里只是丢弃引用（真正的卸载由 GC 完成）</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        void Unload()
        {
            loaded.Clear();
        }

    private:
        /// <summary>执行 <c>LoadFromBytes</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="hint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Assembly* LoadFromBytes(const Byte* bytes, SizeType length, const String& hint)
        {
            loaded.PushBack(Assembly());
            Assembly& assembly = loaded[loaded.Count() - 1];
            if (!assembly.image.Load(bytes, length))
            {
                loaded.PopBack();
                return nullptr;
            }
            assembly.location = hint;
            assembly.loaded = true;

            // 程序集名取自元数据的 Assembly 表
            AssemblyName name;
            {
                const TableLayout layout = ReadTableLayout(assembly.image);
                const AssemblyRow row = ReadAssemblyRow(assembly.image, layout);
                name.SetName(row.name);
                name.SetVersion(row.major, row.minor, row.build, row.revision);
            }
            if (name.Name().IsEmpty())
            {
                // 退化为文件名
                String baseName = hint;
                const SizeType slash = baseName.LastIndexOf('\\');
                const SizeType forward = baseName.LastIndexOf('/');
                SizeType cut = slash == InvalidIndex ? forward
                                                 : (forward == InvalidIndex ? slash
                                                                            : (slash > forward ? slash
                                                                                               : forward));
                if (cut != InvalidIndex)
                {
                    baseName = baseName.SubString(cut + 1, baseName.Length() - cut - 1);
                }
                const SizeType dot = baseName.LastIndexOf('.');
                if (dot != InvalidIndex)
                {
                    baseName = baseName.SubString(0, dot);
                }
                name.SetName(baseName);
            }
            assembly.name = name;
            assembly.fullName = name.ToString();
            return &assembly;
        }


        // ---- 元数据表布局（ECMA-335 II.22）------------------------------
        /// <summary>类型 <c>TableLayout</c>：职责与用法见下列公开成员。</summary>
        struct TableLayout
        {
            /// <summary>字段 <c>rowCounts</c>：保存所属类型的状态。</summary>
            UInt32 rowCounts[64] = { 0 };
            /// <summary>字段 <c>rowSizes</c>：保存所属类型的状态。</summary>
            UInt32 rowSizes[64] = { 0 };
            /// <summary>保存 <c>dataStart</c> 的状态；类型与取值范围见声明。</summary>
            SizeType dataStart = 0;
            /// <summary>保存 <c>valid</c> 的状态；类型与取值范围见声明。</summary>
            bool valid = false;
        };

        /// <summary>编码索引的 tag 位数（用于判断 2 字节还是 4 字节）</summary>
        /// <param name="maxRows">其类型与用途由方法签名决定。</param>
        /// <param name="tagBits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 CodedIndexWidth(UInt32 maxRows, UInt32 tagBits) noexcept
        {
            const UInt32 limit = 1u << (16 - tagBits);
            return maxRows < limit ? 2u : 4u;
        }

        /// <summary>提供 <c>IndexWidth</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="rows">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 IndexWidth(UInt32 rows) noexcept
        {
            return rows < 0x10000u ? 2u : 4u;
        }

        /// <summary>执行 <c>ReadTableLayout</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="image">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static TableLayout ReadTableLayout(const PeImage& image)
        {
            TableLayout layout;
            const UInt32 tablesOffset = image.StreamAbsoluteOffset(String("#~"));
            if (tablesOffset == 0)
            {
                return layout;
            }
            const Collections::List<Byte>& bytes = image.Bytes();
            if (tablesOffset + 24 > bytes.Count())
            {
                return layout;
            }
            const Byte heapSizes = bytes[tablesOffset + 6];
            UInt64 valid = 0;
            for (int i = 7; i >= 0; --i)
            {
                valid = (valid << 8) | bytes[tablesOffset + 8 + static_cast<SizeType>(i)];
            }
            SizeType position = tablesOffset + 24;
            for (UInt32 table = 0; table < 64; ++table)
            {
                if ((valid & (static_cast<UInt64>(1) << table)) == 0)
                {
                    continue;
                }
                if (position + 4 > bytes.Count())
                {
                    return layout;
                }
                layout.rowCounts[table] = static_cast<UInt32>(
                    static_cast<UInt32>(bytes[position]) |
                    (static_cast<UInt32>(bytes[position + 1]) << 8) |
                    (static_cast<UInt32>(bytes[position + 2]) << 16) |
                    (static_cast<UInt32>(bytes[position + 3]) << 24));
                position += 4;
            }
            layout.dataStart = position;

            const UInt32 stringWidth = (heapSizes & 0x01) != 0 ? 4u : 2u;
            const UInt32 guidWidth = (heapSizes & 0x02) != 0 ? 4u : 2u;
            const UInt32 blobWidth = (heapSizes & 0x04) != 0 ? 4u : 2u;

            const TableLayout& counts = layout;
            auto rows = [&counts](UInt32 table) -> UInt32 { return counts.rowCounts[table]; };
            auto indexWidth = [&counts](UInt32 table) -> UInt32
            { return IndexWidth(counts.rowCounts[table]); };

            for (UInt32 table = 0; table <= 0x20; ++table)
            {
                if (layout.rowCounts[table] == 0)
                {
                    continue;
                }
                UInt32 size = 0;
                switch (table)
                {
                case 0x00:   // Module
                    size = 2 + stringWidth + guidWidth * 3;
                    break;
                case 0x01:   // TypeRef
                {
                    const UInt32 maxScope = rows(0x00) > rows(0x1A) ? rows(0x00) : rows(0x1A);
                    const UInt32 maxAll = maxScope > rows(0x23) ? (maxScope > rows(0x01) ? maxScope : rows(0x01))
                                                                : (rows(0x23) > rows(0x01) ? rows(0x23) : rows(0x01));
                    size = CodedIndexWidth(maxAll, 2) + stringWidth * 2;
                    break;
                }
                case 0x02:   // TypeDef
                {
                    const UInt32 maxTypeDefOrRef = rows(0x02) > rows(0x01)
                                                       ? (rows(0x02) > rows(0x1B) ? rows(0x02) : rows(0x1B))
                                                       : (rows(0x01) > rows(0x1B) ? rows(0x01) : rows(0x1B));
                    size = 4 + stringWidth * 2 + CodedIndexWidth(maxTypeDefOrRef, 2) +
                           indexWidth(0x04) + indexWidth(0x06);
                    break;
                }
                case 0x03:   // FieldPtr
                    size = indexWidth(0x04);
                    break;
                case 0x04:   // Field
                    size = 2 + stringWidth + blobWidth;
                    break;
                case 0x05:   // MethodPtr
                    size = indexWidth(0x06);
                    break;
                case 0x06:   // MethodDef
                    size = 8 + stringWidth + blobWidth + indexWidth(0x08);
                    break;
                case 0x07:   // ParamPtr
                    size = indexWidth(0x08);
                    break;
                case 0x08:   // Param
                    size = 4 + stringWidth;
                    break;
                case 0x09:   // InterfaceImpl
                {
                    const UInt32 maxTypeDefOrRef = rows(0x02) > rows(0x01)
                                                       ? (rows(0x02) > rows(0x1B) ? rows(0x02) : rows(0x1B))
                                                       : (rows(0x01) > rows(0x1B) ? rows(0x01) : rows(0x1B));
                    size = indexWidth(0x02) + CodedIndexWidth(maxTypeDefOrRef, 2);
                    break;
                }
                case 0x0A:   // MemberRef
                {
                    const UInt32 maxParent = rows(0x02) > rows(0x01)
                                                 ? (rows(0x02) > rows(0x1A) ? rows(0x02) : rows(0x1A))
                                                 : (rows(0x01) > rows(0x1A) ? rows(0x01) : rows(0x1A));
                    const UInt32 maxParent2 = maxParent > rows(0x06) ? (maxParent > rows(0x1B) ? maxParent : rows(0x1B))
                                                                     : (rows(0x06) > rows(0x1B) ? rows(0x06) : rows(0x1B));
                    size = CodedIndexWidth(maxParent2, 3) + stringWidth + blobWidth;
                    break;
                }
                case 0x0B:   // Constant
                {
                    const UInt32 maxParent = rows(0x04) > rows(0x08) ? rows(0x04) : rows(0x08);
                    const UInt32 maxParent2 = maxParent > rows(0x17) ? maxParent : rows(0x17);
                    size = 2 + CodedIndexWidth(maxParent2, 2) + blobWidth;
                    break;
                }
                case 0x0C:   // CustomAttribute
                {
                    const UInt32 maxParent = rows(0x02) > rows(0x04)
                                                 ? (rows(0x02) > rows(0x06) ? rows(0x02) : rows(0x06))
                                                 : (rows(0x04) > rows(0x06) ? rows(0x04) : rows(0x06));
                    size = CodedIndexWidth(maxParent, 5) + CodedIndexWidth(rows(0x06) > rows(0x0A) ? rows(0x06) : rows(0x0A), 3) + blobWidth;
                    break;
                }
                case 0x0D:   // FieldMarshal
                    size = CodedIndexWidth(rows(0x04) > rows(0x08) ? rows(0x04) : rows(0x08), 1) + blobWidth;
                    break;
                case 0x0E:   // DeclSecurity
                    size = 2 + CodedIndexWidth(rows(0x02) > rows(0x06) ? rows(0x02) : rows(0x06), 2) + blobWidth;
                    break;
                case 0x0F:   // ClassLayout
                    size = 6 + indexWidth(0x02);
                    break;
                case 0x10:   // FieldLayout
                    size = 4 + indexWidth(0x04);
                    break;
                case 0x11:   // StandAloneSig
                    size = blobWidth;
                    break;
                case 0x12:   // EventMap
                    size = indexWidth(0x02) + indexWidth(0x14);
                    break;
                case 0x13:   // EventPtr
                    size = indexWidth(0x14);
                    break;
                case 0x14:   // Event
                    size = 2 + stringWidth + CodedIndexWidth(rows(0x02) > rows(0x01) ? (rows(0x02) > rows(0x1B) ? rows(0x02) : rows(0x1B)) : (rows(0x01) > rows(0x1B) ? rows(0x01) : rows(0x1B)), 2);
                    break;
                case 0x15:   // PropertyMap
                    size = indexWidth(0x02) + indexWidth(0x17);
                    break;
                case 0x16:   // PropertyPtr
                    size = indexWidth(0x17);
                    break;
                case 0x17:   // Property
                    size = 2 + stringWidth + blobWidth;
                    break;
                case 0x18:   // MethodSemantics
                    size = 2 + indexWidth(0x06) + CodedIndexWidth(rows(0x14) > rows(0x17) ? rows(0x14) : rows(0x17), 1);
                    break;
                case 0x19:   // MethodImpl
                    size = indexWidth(0x02) + CodedIndexWidth(rows(0x06) > rows(0x0A) ? rows(0x06) : rows(0x0A), 1) * 2;
                    break;
                case 0x1A:   // ModuleRef
                    size = stringWidth;
                    break;
                case 0x1B:   // TypeSpec
                    size = blobWidth;
                    break;
                case 0x1C:   // ImplMap
                    size = 2 + CodedIndexWidth(rows(0x04) > rows(0x06) ? rows(0x04) : rows(0x06), 1) + stringWidth + indexWidth(0x1A);
                    break;
                case 0x1D:   // FieldRVA
                    size = 4 + indexWidth(0x04);
                    break;
                case 0x1E:   // EncLog
                case 0x1F:   // EncMap
                    size = 8;
                    break;
                case 0x20:   // Assembly
                    size = 16 + blobWidth + stringWidth * 2;
                    break;
                default:
                    layout.valid = false;
                    return layout;
                }
                layout.rowSizes[table] = size;
            }
            layout.valid = true;
            return layout;
        }

        /// <summary>程序集表中的一行：名字 / 版本</summary>
        struct AssemblyRow
        {
            /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
            String name;
            /// <summary>保存 <c>major</c> 的状态；类型与取值范围见声明。</summary>
            Int32 major = 0;
            /// <summary>保存 <c>minor</c> 的状态；类型与取值范围见声明。</summary>
            Int32 minor = 0;
            /// <summary>保存 <c>build</c> 的状态；类型与取值范围见声明。</summary>
            Int32 build = 0;
            /// <summary>保存 <c>revision</c> 的状态；类型与取值范围见声明。</summary>
            Int32 revision = 0;
            /// <summary>保存 <c>cultureIndex</c> 的状态；类型与取值范围见声明。</summary>
            UInt32 cultureIndex = 0;
        };

        [[nodiscard]] static AssemblyRow ReadAssemblyRow(const PeImage& image,
                                                          const TableLayout& layout)
        {
            AssemblyRow row;
            if (!layout.valid || layout.rowCounts[0x20] == 0)
            {
                return row;
            }
            SizeType position = layout.dataStart;
            for (UInt32 table = 0; table < 0x20; ++table)
            {
                position += static_cast<SizeType>(layout.rowSizes[table]) * layout.rowCounts[table];
            }
            const Collections::List<Byte>& bytes = image.Bytes();
            const UInt32 stringsOffset = image.StreamAbsoluteOffset(String("#Strings"));
            const UInt32 tablesOffset = image.StreamAbsoluteOffset(String("#~"));
            const Byte heapSizes = bytes[tablesOffset + 6];
            const UInt32 stringWidth = (heapSizes & 0x01) != 0 ? 4u : 2u;
            const UInt32 blobWidth = (heapSizes & 0x04) != 0 ? 4u : 2u;

            if (position + 16 > bytes.Count())
            {
                return row;
            }
            row.major = bytes[position + 4] | (bytes[position + 5] << 8);
            row.minor = bytes[position + 6] | (bytes[position + 7] << 8);
            row.build = bytes[position + 8] | (bytes[position + 9] << 8);
            row.revision = bytes[position + 10] | (bytes[position + 11] << 8);

            SizeType cursor = position + 16 + blobWidth;
            UInt32 nameIndex = 0;
            if (stringWidth == 4)
            {
                nameIndex = static_cast<UInt32>(bytes[cursor]) |
                            (static_cast<UInt32>(bytes[cursor + 1]) << 8) |
                            (static_cast<UInt32>(bytes[cursor + 2]) << 16) |
                            (static_cast<UInt32>(bytes[cursor + 3]) << 24);
            }
            else
            {
                nameIndex = static_cast<UInt32>(bytes[cursor]) |
                            (static_cast<UInt32>(bytes[cursor + 1]) << 8);
            }
            if (stringsOffset == 0 || stringsOffset + nameIndex >= bytes.Count())
            {
                return row;
            }
            StringBuilder builder;
            SizeType textPosition = stringsOffset + nameIndex;
            while (textPosition < bytes.Count() && bytes[textPosition] != 0)
            {
                builder.Append(static_cast<char>(bytes[textPosition]));
                ++textPosition;
            }
            row.name = builder.ToString();
            return row;
        }

        /// <summary>保存 <c>contextName</c> 的状态；类型与取值范围见声明。</summary>
        String contextName;
        /// <summary>保存 <c>loaded</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Assembly> loaded;
        /// <summary>保存 <c>resolving</c> 的状态；类型与取值范围见声明。</summary>
        ResolvingHandler resolving;
    };

}  // namespace ASL::Runtime::Loader
