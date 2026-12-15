#pragma once

// ============================================================================
//  ASL/ReverseEngineering/MachOSections.h
//  Mach-O 文件布局视图：段（segment）、节（section）、符号表、字符串表
//
//  与 PeSections.h / ElfSections.h 的关系
//  --------------------------------------------------------------------------
//  本头补齐三大可执行格式的第三块。三者坐标模型不同，保持三份独立实现：
//    | 概念      | PE                | ELF                | Mach-O            |
//    | 定位      | RVA（加载后）     | 文件偏移 + 虚拟地址 | 文件偏移 + 虚拟地址（双套，同 ELF）|
//    | 组织      | 节表 + 数据目录   | 节头表 + 程序头表  | **加载命令**（load command）串行排列 |
//    | 符号      | 导出/导入目录     | .symtab 节         | LC_SYMTAB 加载命令（不是节）|
//  Mach-O 的独特点：**没有节头表**——节是 LC_SEGMENT/LC_SEGMENT_64 加载
//  命令的子结构，"遍历节" = 遍历加载命令再遍历段内 nsects 个条目。把
//  ELF 的节头表思路套过来会完全找不到东西。
//
//  支持范围与模型化简
//  --------------------------------------------------------------------------
//  * 只支持 **小端** Mach-O32 / Mach-O64（x86/x86-64/ARM64 的原生形态）；
//    字节交换魔数（MH_CIGAM 系）在 Parse 阶段即拒绝——大端读出的是一堆
//    "看起来合法"的字段；
//  * 不处理 Fat/Universal 二进制（0xCAFEBABE 大端聚合魔数）——那是容器，
//    先切出架构切片再交本类；
//  * 只解 LC_SEGMENT / LC_SEGMENT_64（段与节）与 LC_SYMTAB（符号），其余
//    加载命令（UUID/DYLD_INFO/CODE_SIGNATURE……）按 cmdsize 跳过并计数；
//  * 不解压缩、不做签名校验、不跟 LC_DYSYMTAB 的间接符号表——布局视图
//    只回答"段/节/符号在哪"。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::ReverseEngineering
{
    /// <summary>Mach-O 文件类型（filetype 字段的常见值）。</summary>
    enum class MachOFileType : UInt32
    {
        /// <summary>可重定位目标文件（.o）。</summary>
        Object = 1,
        /// <summary>可执行文件。</summary>
        Executable = 2,
        /// <summary>固定 VM 共享库（旧式）。</summary>
        FixedVm = 3,
        /// <summary>核心转储。</summary>
        Core = 4,
        /// <summary>动态库（.dylib）。</summary>
        Dylib = 6,
        /// <summary>动态链接器。</summary>
        Dylinker = 7,
        /// <summary>Bundle（插件）。</summary>
        Bundle = 8,
    };

    /// <summary>Mach-O CPU 类型（cputype 字段；64 位变体带 0x01000000 位）。</summary>
    enum class MachOCpuType : UInt32
    {
        /// <summary>i386。</summary>
        X86 = 7,
        /// <summary>x86_64。</summary>
        X86_64 = 7u | 0x01000000u,
        /// <summary>ARM。</summary>
        Arm = 12,
        /// <summary>ARM64。</summary>
        Arm64 = 12u | 0x01000000u,
        /// <summary>PowerPC（历史）。</summary>
        PowerPc = 18,
    };

    /// <summary>本类识别并展开的加载命令（其余按 cmdsize 跳过）。</summary>
    enum class MachOLoadCommand : UInt32
    {
        /// <summary>LC_SEGMENT（32 位段）。</summary>
        Segment = 0x1,
        /// <summary>LC_SYMTAB（符号表）。</summary>
        Symtab = 0x2,
        /// <summary>LC_SEGMENT_64（64 位段）。</summary>
        Segment64 = 0x19,
        /// <summary>LC_UUID（构建 UUID，仅计数跳过）。</summary>
        Uuid = 0x1B,
    };

    /// <summary>一条 Mach-O 节（LC_SEGMENT(_64) 的子结构）。</summary>
    struct MachOSection final
    {
        /// <summary>节名（sectname，最多 16 字节，已去尾部 NUL）。</summary>
        String Name;

        /// <summary>所属段名（segname，最多 16 字节）。</summary>
        String SegmentName;

        /// <summary>加载后的虚拟地址。</summary>
        UInt64 Address = 0;

        /// <summary>大小（字节）。</summary>
        UInt64 Size = 0;

        /// <summary>文件内偏移。</summary>
        UInt32 Offset = 0;

        /// <summary>节 flags（S_ATTR_* 原样保留）。</summary>
        UInt32 Flags = 0;

        /// <summary>对齐（2 的幂）。</summary>
        UInt32 Alignment = 0;

        /// <summary>该节是否占用文件字节（offset+size 有意义）。</summary>
        [[nodiscard]] bool HasFileData() const noexcept
        {
            return Size != 0;
        }

        /// <summary>是否可执行节（S_ATTR_PURE_INSTRUCTIONS / SOME_INSTRUCTIONS）。</summary>
        [[nodiscard]] bool IsExecutable() const noexcept
        {
            // S_ATTR_PURE_INSTRUCTIONS = 0x80000000，S_ATTR_SOME_INSTRUCTIONS = 0x00000400
            constexpr UInt32 executableMask = 0x80000000u | 0x400u;
            return (Flags & executableMask) != 0;
        }
    };

    /// <summary>一个 Mach-O 段（LC_SEGMENT / LC_SEGMENT_64）。</summary>
    struct MachOSegment final
    {
        /// <summary>段名（segname，最多 16 字节，已去尾部 NUL）。</summary>
        String Name;

        /// <summary>加载后的虚拟地址。</summary>
        UInt64 VmAddress = 0;

        /// <summary>虚拟大小。</summary>
        UInt64 VmSize = 0;

        /// <summary>文件内偏移。</summary>
        UInt64 FileOffset = 0;

        /// <summary>文件内大小。</summary>
        UInt64 FileSize = 0;

        /// <summary>段内节数。</summary>
        UInt32 SectionCount = 0;

        /// <summary>段 flags。</summary>
        UInt32 Flags = 0;
    };

    /// <summary>一个 Mach-O 符号（LC_SYMTAB 的 nlist 条目）。</summary>
    struct MachOSymbol final
    {
        /// <summary>符号名（已从字符串表解出）。</summary>
        String Name;

        /// <summary>值（函数/对象的虚拟地址）。</summary>
        UInt64 Value = 0;

        /// <summary>n_type 原始字节（N_EXT=0x01 / N_TYPE=0x0E，N_SECT=0x0E）。</summary>
        UInt8 RawType = 0;

        /// <summary>所在节下标（1 起；0 = 无节，如未定义符号）。</summary>
        UInt8 SectionIndex = 0;

        /// <summary>n_desc 原始 16 位。</summary>
        UInt16 RawDesc = 0;

        /// <summary>是否外部符号（N_EXT = 0x01 置位）。</summary>
        [[nodiscard]] bool IsExternal() const noexcept
        {
            return (RawType & 0x01u) != 0u;
        }

        /// <summary>是否有定义（N_TYPE == N_SECT 且节下标非 0）。</summary>
        [[nodiscard]] bool IsDefined() const noexcept
        {
            return (RawType & 0x0Eu) == 0x0Eu && SectionIndex != 0u;
        }

        /// <summary>是否未定义（需要外部提供；N_TYPE == N_UNDF）。</summary>
        [[nodiscard]] bool IsUndefined() const noexcept
        {
            return (RawType & 0x0Eu) == 0u;
        }
    };

    /// <summary>Mach-O 布局解析结果。</summary>
    struct MachOLayoutResult final
    {
        /// <summary>是否为合法的小端 Mach-O32 / Mach-O64。</summary>
        bool Valid = false;

        /// <summary>是否 64 位（魔数 0xFEEDFACF）。</summary>
        bool Is64Bit = false;

        /// <summary>CPU 类型（cputype 原始值）。</summary>
        UInt32 CpuType = 0;

        /// <summary>文件类型（filetype 原始值）。</summary>
        UInt32 FileType = 0;

        /// <summary>头 flags（MH_ 位组合原样保留）。</summary>
        UInt32 Flags = 0;

        /// <summary>实际遍历到的加载命令条数（含被跳过的未知命令）。</summary>
        UInt32 LoadCommandCount = 0;

        /// <summary>段列表（按加载命令顺序）。</summary>
        Collections::List<MachOSegment> Segments;

        /// <summary>节列表（按加载命令顺序，跨段展平）。</summary>
        Collections::List<MachOSection> Sections;

        /// <summary>符号列表（存在 LC_SYMTAB 时按符号表顺序）。</summary>
        Collections::List<MachOSymbol> Symbols;

        /// <summary>错误说明（Valid=false 时非空）。</summary>
        String Error;
    };

    /// <summary>
    /// 以只读视图方式解析 Mach-O 文件结构。
    /// </summary>
    /// <remarks>
    /// 只支持**小端** Mach-O32 / Mach-O64（魔数 0xFEEDFACE / 0xFEEDFACF，
    /// 即常见 macOS 产物的前四字节 CE FA ED FE / CF FA ED FE）。
    /// 不分配整个文件的副本，全部数据来自调用方提供的 `Span`。
    /// </remarks>
    class MachOLayout final
    {
    public:
        /// <summary>无效下标（与查找函数的返回值同类型）。</summary>
        static constexpr SizeType NPos = static_cast<SizeType>(-1);

        /// <summary>禁止实例化。</summary>
        MachOLayout() = delete;

        // ------------------------------------------------------------------
        //  基础读取
        // ------------------------------------------------------------------

        /// <summary>在指定偏移读 16 位小端；越界返回 0。</summary>
        [[nodiscard]] static UInt16 Read16(Collections::Span<const Byte> image, UInt64 offset)
        {
            if (!InRange(image, offset, 2))
            {
                return 0;
            }
            const SizeType base = static_cast<SizeType>(offset);
            return static_cast<UInt16>(image[base] |
                                       (static_cast<UInt16>(image[base + 1]) << 8));
        }

        /// <summary>在指定偏移读 32 位小端；越界返回 0。</summary>
        [[nodiscard]] static UInt32 Read32(Collections::Span<const Byte> image, UInt64 offset)
        {
            if (!InRange(image, offset, 4))
            {
                return 0;
            }
            const SizeType base = static_cast<SizeType>(offset);
            return static_cast<UInt32>(image[base]) |
                   (static_cast<UInt32>(image[base + 1]) << 8) |
                   (static_cast<UInt32>(image[base + 2]) << 16) |
                   (static_cast<UInt32>(image[base + 3]) << 24);
        }

        /// <summary>在指定偏移读 64 位小端；越界返回 0。</summary>
        [[nodiscard]] static UInt64 Read64(Collections::Span<const Byte> image, UInt64 offset)
        {
            if (!InRange(image, offset, 8))
            {
                return 0;
            }
            const SizeType base = static_cast<SizeType>(offset);
            UInt64 value = 0;
            for (SizeType i = 0; i < 8; ++i)
            {
                value |= static_cast<UInt64>(image[base + i]) << (8u * i);
            }
            return value;
        }

        // ------------------------------------------------------------------
        //  解析入口
        // ------------------------------------------------------------------

        /// <summary>解析 Mach-O 头、加载命令、段/节与符号表。</summary>
        /// <param name="image">完整文件映像。</param>
        /// <param name="result">解析结果；失败时 Valid=false 且 Error 说明原因。</param>
        /// <returns>解析成功返回 true（与 result.Valid 一致）。</returns>
        /// <remarks>
        /// 任何结构性异常（魔数不对、cmdsize 过小、命令区越界、符号/字符串
        /// 表越界）都以 false + Error 结束，绝不越界读、绝不把部分结果交给
        /// 调用方。未知加载命令按 cmdsize 跳过并计入 LoadCommandCount。
        /// </remarks>
        [[nodiscard]] static bool Parse(Collections::Span<const Byte> image,
                                        MachOLayoutResult& result)
        {
            result.Valid = false;
            result.Is64Bit = false;
            result.CpuType = 0;
            result.FileType = 0;
            result.Flags = 0;
            result.LoadCommandCount = 0;
            result.Segments.Clear();
            result.Sections.Clear();
            result.Symbols.Clear();
            result.Error.Clear();

            if (image.Count() < 28)
            {
                result.Error = String("文件太小，装不下 Mach-O 头");
                return false;
            }
            const UInt32 magic = Read32(image, 0);
            if (magic != 0xFEEDFACEu && magic != 0xFEEDFACFu)
            {
                result.Error = String("魔数不是 MH_MAGIC / MH_MAGIC_64（不支持字节交换或 Fat 容器）");
                return false;
            }
            result.Is64Bit = magic == 0xFEEDFACFu;

            const UInt64 headerSize = result.Is64Bit ? 32u : 28u;
            if (!InRange(image, 0, headerSize))
            {
                result.Error = String("文件太小，装不下完整 Mach-O 头");
                return false;
            }
            result.CpuType = Read32(image, 4);
            result.FileType = Read32(image, 12);
            const UInt32 commandCount = Read32(image, 16);
            const UInt32 commandsSize = Read32(image, 20);
            result.Flags = Read32(image, 24);

            if (commandsSize < 8u || static_cast<UInt64>(commandsSize) >
                                     image.Count() - headerSize)
            {
                result.Error = String("加载命令区越界");
                return false;
            }

            // ---- 遍历加载命令 ----
            UInt64 cursor = headerSize;
            const UInt64 commandsEnd = headerSize + commandsSize;
            UInt32 seen = 0;
            UInt64 symbolOffset = 0;
            UInt64 symbolCount = 0;
            UInt64 stringOffset = 0;
            UInt64 stringSize = 0;
            while (seen < commandCount && cursor + 8 <= commandsEnd)
            {
                const UInt32 command = Read32(image, cursor);
                const UInt32 commandSize = Read32(image, cursor + 4);
                if (commandSize < 8u || cursor + commandSize > commandsEnd)
                {
                    result.Error = String("加载命令 cmdsize 越界或过小");
                    return false;
                }
                ++seen;
                if (command == static_cast<UInt32>(MachOLoadCommand::Segment64) &&
                    result.Is64Bit)
                {
                    if (!ReadSegment64(image, cursor, commandSize, result))
                    {
                        return false;
                    }
                }
                else if (command == static_cast<UInt32>(MachOLoadCommand::Segment) &&
                         !result.Is64Bit)
                {
                    if (!ReadSegment32(image, cursor, commandSize, result))
                    {
                        return false;
                    }
                }
                else if (command == static_cast<UInt32>(MachOLoadCommand::Symtab) &&
                         commandSize >= 24u)
                {
                    symbolOffset = Read32(image, cursor + 8);
                    symbolCount = Read32(image, cursor + 12);
                    stringOffset = Read32(image, cursor + 16);
                    stringSize = Read32(image, cursor + 20);
                }
                cursor += commandSize;
            }
            result.LoadCommandCount = seen;

            // ---- 符号表（存在 LC_SYMTAB 时）----
            if (symbolCount != 0)
            {
                if (!ReadSymbols(image, result.Is64Bit, symbolOffset, symbolCount,
                                 stringOffset, stringSize, result))
                {
                    return false;
                }
            }

            result.Valid = true;
            return true;
        }

        // ------------------------------------------------------------------
        //  查找助手
        // ------------------------------------------------------------------

        /// <summary>按名字查节（大小写敏感，Mach-O 节名本就区分）。</summary>
        /// <param name="result">已解析的结果。</param>
        /// <param name="name">节名（如 "__text"）。</param>
        /// <returns>下标或 NPos。</returns>
        [[nodiscard]] static SizeType FindSection(const MachOLayoutResult& result,
                                                  const StringView& name)
        {
            for (SizeType i = 0; i < result.Sections.Count(); ++i)
            {
                if (result.Sections[i].Name.Equals(name))
                {
                    return i;
                }
            }
            return NPos;
        }

        /// <summary>按名字查段。</summary>
        /// <param name="result">已解析的结果。</param>
        /// <param name="name">段名（如 "__TEXT"）。</param>
        /// <returns>下标或 NPos。</returns>
        [[nodiscard]] static SizeType FindSegment(const MachOLayoutResult& result,
                                                  const StringView& name)
        {
            for (SizeType i = 0; i < result.Segments.Count(); ++i)
            {
                if (result.Segments[i].Name.Equals(name))
                {
                    return i;
                }
            }
            return NPos;
        }

        /// <summary>取第一个可执行节的下标；没有返回 NPos。</summary>
        /// <param name="result">已解析的结果。</param>
        /// <returns>下标或 NPos。</returns>
        [[nodiscard]] static SizeType FirstExecutableSection(const MachOLayoutResult& result)
        {
            for (SizeType i = 0; i < result.Sections.Count(); ++i)
            {
                if (result.Sections[i].IsExecutable())
                {
                    return i;
                }
            }
            return NPos;
        }

    private:
        /// <summary>读一段定长字节为 String（截断到首个 NUL，最多 maxBytes）。</summary>
        /// <param name="image">完整文件映像。</param>
        /// <param name="offset">起点。</param>
        /// <param name="maxBytes">字段宽度（16）。</param>
        /// <returns>去尾部 NUL 的名字。</returns>
        [[nodiscard]] static String ReadName(Collections::Span<const Byte> image,
                                             UInt64 offset, UInt64 maxBytes)
        {
            if (!InRange(image, offset, 1))
            {
                return String();
            }
            SizeType length = 0;
            while (length < maxBytes &&
                   InRange(image, offset + static_cast<UInt64>(length), 1) &&
                   image[static_cast<SizeType>(offset) + length] != 0)
            {
                ++length;
            }
            if (length == 0)
            {
                return String();
            }
            String text(reinterpret_cast<const char*>(&image[static_cast<SizeType>(offset)]),
                        static_cast<SizeType>(length));
            return text;
        }

        /// <summary>解析 LC_SEGMENT_64（段 + 内嵌节条目）。</summary>
        /// <param name="image">完整文件映像。</param>
        /// <param name="cursor">命令起点。</param>
        /// <param name="commandSize">cmdsize。</param>
        /// <param name="result">结果容器。</param>
        /// <returns>失败（内嵌节越界）返回 false（Error 已写）。</returns>
        [[nodiscard]] static bool ReadSegment64(Collections::Span<const Byte> image,
                                                UInt64 cursor, UInt32 commandSize,
                                                MachOLayoutResult& result)
        {
            // 固定部分 72 字节（cmd 8 + 段字段 64）
            if (commandSize < 72u)
            {
                result.Error = String("LC_SEGMENT_64 命令过小");
                return false;
            }
            MachOSegment segment;
            segment.Name = ReadName(image, cursor + 8, 16);
            segment.VmAddress = Read64(image, cursor + 24);
            segment.VmSize = Read64(image, cursor + 32);
            segment.FileOffset = Read64(image, cursor + 40);
            segment.FileSize = Read64(image, cursor + 48);
            const UInt32 sectionCount = Read32(image, cursor + 64);
            segment.SectionCount = sectionCount;
            segment.Flags = Read32(image, cursor + 68);
            result.Segments.PushBack(std::move(segment));

            // 内嵌节条目：每条 80 字节，从 cursor+72 开始
            const UInt64 sectionBase = cursor + 72;
            const UInt64 sectionBytes = static_cast<UInt64>(commandSize) - 72u;
            if (static_cast<UInt64>(sectionCount) * 80u > sectionBytes)
            {
                result.Error = String("LC_SEGMENT_64 内嵌节数越界");
                return false;
            }
            for (UInt32 i = 0; i < sectionCount; ++i)
            {
                const UInt64 base = sectionBase + static_cast<UInt64>(i) * 80u;
                MachOSection section;
                section.Name = ReadName(image, base, 16);
                section.SegmentName = ReadName(image, base + 16, 16);
                section.Address = Read64(image, base + 32);
                section.Size = Read64(image, base + 40);
                section.Offset = Read32(image, base + 48);
                section.Alignment = Read32(image, base + 52);
                section.Flags = Read32(image, base + 64);
                result.Sections.PushBack(std::move(section));
            }
            return true;
        }

        /// <summary>解析 LC_SEGMENT（32 位段 + 内嵌节条目）。</summary>
        [[nodiscard]] static bool ReadSegment32(Collections::Span<const Byte> image,
                                                UInt64 cursor, UInt32 commandSize,
                                                MachOLayoutResult& result)
        {
            // 固定部分 56 字节（cmd 8 + 段字段 48）
            if (commandSize < 56u)
            {
                result.Error = String("LC_SEGMENT 命令过小");
                return false;
            }
            MachOSegment segment;
            segment.Name = ReadName(image, cursor + 8, 16);
            segment.VmAddress = Read32(image, cursor + 24);
            segment.VmSize = Read32(image, cursor + 28);
            segment.FileOffset = Read32(image, cursor + 32);
            segment.FileSize = Read32(image, cursor + 36);
            const UInt32 sectionCount = Read32(image, cursor + 48);
            segment.SectionCount = sectionCount;
            segment.Flags = Read32(image, cursor + 52);
            result.Segments.PushBack(std::move(segment));

            const UInt64 sectionBase = cursor + 56;
            const UInt64 sectionBytes = static_cast<UInt64>(commandSize) - 56u;
            if (static_cast<UInt64>(sectionCount) * 68u > sectionBytes)
            {
                result.Error = String("LC_SEGMENT 内嵌节数越界");
                return false;
            }
            for (UInt32 i = 0; i < sectionCount; ++i)
            {
                const UInt64 base = sectionBase + static_cast<UInt64>(i) * 68u;
                MachOSection section;
                section.Name = ReadName(image, base, 16);
                section.SegmentName = ReadName(image, base + 16, 16);
                section.Address = Read32(image, base + 32);
                section.Size = Read32(image, base + 36);
                section.Offset = Read32(image, base + 40);
                section.Alignment = Read32(image, base + 44);
                section.Flags = Read32(image, base + 56);
                result.Sections.PushBack(std::move(section));
            }
            return true;
        }

        /// <summary>解析 LC_SYMTAB 的符号数组（名字从字符串表解出）。</summary>
        /// <param name="image">完整文件映像。</param>
        /// <param name="is64Bit">nlist 条目宽度。</param>
        /// <param name="symbolOffset">symoff。</param>
        /// <param name="symbolCount">nsyms。</param>
        /// <param name="stringOffset">stroff。</param>
        /// <param name="stringSize">strsize。</param>
        /// <param name="result">结果容器。</param>
        /// <returns>越界返回 false（Error 已写）。</returns>
        [[nodiscard]] static bool ReadSymbols(Collections::Span<const Byte> image,
                                              bool is64Bit, UInt64 symbolOffset,
                                              UInt64 symbolCount, UInt64 stringOffset,
                                              UInt64 stringSize, MachOLayoutResult& result)
        {
            const UInt64 entrySize = is64Bit ? 16u : 12u;
            if (symbolCount > image.Count() ||
                symbolOffset > image.Count() ||
                symbolCount * entrySize > image.Count() - symbolOffset)
            {
                result.Error = String("符号表越界");
                return false;
            }
            if (stringOffset > image.Count() || stringSize > image.Count() - stringOffset)
            {
                result.Error = String("字符串表越界");
                return false;
            }
            for (UInt64 i = 0; i < symbolCount; ++i)
            {
                const UInt64 base = symbolOffset + i * entrySize;
                MachOSymbol symbol;
                const UInt32 nameIndex = Read32(image, base);
                symbol.RawType = image[static_cast<SizeType>(base + 4)];
                symbol.SectionIndex = image[static_cast<SizeType>(base + 5)];
                symbol.RawDesc = Read16(image, base + 6);
                symbol.Value = is64Bit ? Read64(image, base + 8)
                                       : Read32(image, base + 8);
                // 名字 = 字符串表内偏移处的 C 字符串；n_strx 0 指向空串
                if (nameIndex != 0u && nameIndex < stringSize)
                {
                    symbol.Name = ReadCString(image, stringOffset + nameIndex,
                                              stringOffset + stringSize);
                }
                result.Symbols.PushBack(std::move(symbol));
            }
            return true;
        }

        /// <summary>在 [begin, end) 内读 C 字符串（无 NUL 则取到边界）。</summary>
        [[nodiscard]] static String ReadCString(Collections::Span<const Byte> image,
                                                UInt64 begin, UInt64 end)
        {
            if (begin >= end || !InRange(image, begin, 1))
            {
                return String();
            }
            SizeType length = 0;
            while (begin + static_cast<UInt64>(length) < end &&
                   InRange(image, begin + static_cast<UInt64>(length), 1) &&
                   image[static_cast<SizeType>(begin) + length] != 0)
            {
                ++length;
            }
            if (length == 0)
            {
                return String();
            }
            return String(reinterpret_cast<const char*>(&image[static_cast<SizeType>(begin)]),
                          static_cast<SizeType>(length));
        }

        /// <summary>偏移区间是否完全在映像内。</summary>
        [[nodiscard]] static bool InRange(Collections::Span<const Byte> image,
                                          UInt64 offset, UInt64 size) noexcept
        {
            return offset <= image.Count() && size <= image.Count() - offset;
        }
    };
}  // namespace ASL::ReverseEngineering
