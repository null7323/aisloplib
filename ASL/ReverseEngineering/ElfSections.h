#pragma once

// ============================================================================
//  ASL/ReverseEngineering/ElfSections.h
//  ELF 文件布局视图：节区、程序段、符号表、重定位、字符串表
//
//  为什么不复用 PeSections.h
//  --------------------------------------------------------------------------
//  PE 与 ELF 的**寻址模型根本不同**，共用一套接口只会制造错误：
//
//    | 概念        | PE                         | ELF                      |
//    | 段/节的坐标 | RVA（加载后）              | 文件偏移 + 虚拟地址两套  |
//    | 代码入口    | 节属性 MEM_EXECUTE         | 节类型+标志 SHF_EXECINSTR |
//    | 导出        | 导出目录（一个数据结构）   | 符号表里 STB_GLOBAL 项   |
//    | 重定位      | 基址重定位表（.reloc）     | 按节的 .rela/.rel 表     |
//    | 字符串      | 独立 C 字符串，散落各处    | 统一 strtab + 下标引用    |
//
//  最关键的一条：**ELF 的符号名是「字符串表下标」，不是指针**。
//  把 `st_name` 当偏移去加基址，得到的是一个看似合法但完全无意义的字符串 ——
//  这类错误在单个符号上看不出来，只有把整张符号表打出来才会发现错位。
//
//  32 位与 64 位必须分别处理
//  --------------------------------------------------------------------------
//  ELF32 与 ELF64 的头部/节头/符号表字段**宽度不同且顺序不同**：
//  `Elf32_Sym` 是 16 字节（value/name 顺序与 64 位相反），
//  `Elf64_Sym` 是 24 字节。用同一个结构体读两种文件会把 size 与 info 弄混,
//  进而把「局部函数」读成「全局对象」。所以这里按 `EI_CLASS` 分支，
//  两条路径各自算偏移。
//
//  字节序
//  --------------------------------------------------------------------------
//  按 `EI_DATA`（偏移 5）判断。**只支持小端**（ELFCLASS 的绝大多数实例与
//  全部常见目标都是小端）；大端文件在 `Parse` 阶段就被拒绝，
//  而不是按小端读出一堆垃圾后「看起来解析成功」。
//
//  输入是不可信数据
//  --------------------------------------------------------------------------
//  所有读取都做范围检查：越界返回 0 / false。节头表、符号表、字符串表
//  的索引都不信任，逐个校验。宁可判为畸形，也不要越界读。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::ReverseEngineering
{
    /// <summary>ELF 节类型（常用子集）。</summary>
    enum class ElfSectionType : UInt32
    {
        /// <summary>枚举值 <c>Null</c>。</summary>
        Null = 0,        ///< SHT_NULL
        /// <summary>枚举值 <c>ProgBits</c>。</summary>
        ProgBits = 1,    ///< SHT_PROGBITS（代码/数据）
        /// <summary>枚举值 <c>SymbolTable</c>。</summary>
        SymbolTable = 2, ///< SHT_SYMTAB
        /// <summary>枚举值 <c>StringTable</c>。</summary>
        StringTable = 3, ///< SHT_STRTAB
        /// <summary>枚举值 <c>Rela</c>。</summary>
        Rela = 4,        ///< SHT_RELA（带显式加数）
        /// <summary>枚举值 <c>Hash</c>。</summary>
        Hash = 5,        ///< SHT_HASH
        /// <summary>枚举值 <c>Dynamic</c>。</summary>
        Dynamic = 6,     ///< SHT_DYNAMIC
        /// <summary>枚举值 <c>Note</c>。</summary>
        Note = 7,        ///< SHT_NOTE
        /// <summary>枚举值 <c>NoBits</c>。</summary>
        NoBits = 8,      ///< SHT_NOBITS（.bss：文件里不占字节）
        /// <summary>枚举值 <c>Rel</c>。</summary>
        Rel = 9,         ///< SHT_REL（加数在目标处）
        /// <summary>枚举值 <c>DynamicSymbolTable</c>。</summary>
        DynamicSymbolTable = 11, ///< SHT_DYNSYM
        /// <summary>枚举值 <c>InitArray</c>。</summary>
        InitArray = 14,  ///< SHT_INIT_ARRAY
        /// <summary>枚举值 <c>FiniArray</c>。</summary>
        FiniArray = 15,  ///< SHT_FINI_ARRAY
        /// <summary>枚举值 <c>Other</c>。</summary>
        Other = 0xFFFFFFFFu, ///< 其它（未解码）
    };

    /// <summary>ELF 节标志位（<c>sh_flags</c>）。</summary>
    enum class ElfSectionFlags : UInt64
    {
        /// <summary>枚举值 <c>Write</c>。</summary>
        Write = 0x1,      ///< SHF_WRITE
        /// <summary>枚举值 <c>Alloc</c>。</summary>
        Alloc = 0x2,      ///< SHF_ALLOC（占用内存映像）
        /// <summary>枚举值 <c>Executable</c>。</summary>
        Executable = 0x4, ///< SHF_EXECINSTR（可执行）
        /// <summary>枚举值 <c>Merge</c>。</summary>
        Merge = 0x10,     ///< SHF_MERGE
        /// <summary>枚举值 <c>Strings</c>。</summary>
        Strings = 0x20,   ///< SHF_STRINGS
        /// <summary>枚举值 <c>Tls</c>。</summary>
        Tls = 0x400,      ///< SHF_TLS
    };

    /// <summary>ELF 符号绑定类型。</summary>
    enum class ElfSymbolBinding : UInt8
    {
        /// <summary>枚举值 <c>Local</c>。</summary>
        Local = 0,  ///< STB_LOCAL
        /// <summary>枚举值 <c>Global</c>。</summary>
        Global = 1, ///< STB_GLOBAL
        /// <summary>枚举值 <c>Weak</c>。</summary>
        Weak = 2,   ///< STB_WEAK
        /// <summary>枚举值 <c>Other</c>。</summary>
        Other = 0xFF,
    };

    /// <summary>ELF 符号类型。</summary>
    enum class ElfSymbolType : UInt8
    {
        /// <summary>枚举值 <c>NoType</c>。</summary>
        NoType = 0,  ///< STT_NOTYPE
        /// <summary>枚举值 <c>Object</c>。</summary>
        Object = 1,  ///< STT_OBJECT（数据）
        /// <summary>枚举值 <c>Function</c>。</summary>
        Function = 2,///< STT_FUNC（代码）
        /// <summary>枚举值 <c>Section</c>。</summary>
        Section = 3, ///< STT_SECTION
        /// <summary>枚举值 <c>File</c>。</summary>
        File = 4,    ///< STT_FILE
        /// <summary>枚举值 <c>Common</c>。</summary>
        Common = 5,  ///< STT_COMMON
        /// <summary>枚举值 <c>Tls</c>。</summary>
        Tls = 6,     ///< STT_TLS
        /// <summary>枚举值 <c>Other</c>。</summary>
        Other = 0xFF,
    };

    /// <summary>一个 ELF 节。</summary>
    struct ElfSection final
    {
        /// <summary>节名（已从字符串表解出）。</summary>
        String Name;

        /// <summary>节类型（未识别的归入 <c>Other</c>）。</summary>
        ElfSectionType Type = ElfSectionType::Null;

        /// <summary>原始类型字段（保留给 <c>Other</c> 的情形）。</summary>
        UInt32 RawType = 0;

        /// <summary>原始标志位。</summary>
        UInt64 Flags = 0;

        /// <summary>加载后的虚拟地址。</summary>
        UInt64 Address = 0;

        /// <summary>文件内偏移（<c>SHT_NOBITS</c> 时无意义）。</summary>
        UInt64 Offset = 0;

        /// <summary>大小（字节）。</summary>
        UInt64 Size = 0;

        /// <summary>链接目标（例如符号表指向其字符串表的节下标）。</summary>
        UInt32 Link = 0;

        /// <summary>实体项大小。</summary>
        UInt64 EntrySize = 0;

        /// <summary>该节在文件里是否真的有字节（<c>NOBITS</c> 为 false）。</summary>
        [[nodiscard]] bool HasFileData() const noexcept
        {
            return Type != ElfSectionType::NoBits && RawType != 8u;
        }

        /// <summary>该节是否可执行。</summary>
        [[nodiscard]] bool IsExecutable() const noexcept
        {
            return (Flags & static_cast<UInt64>(ElfSectionFlags::Executable)) != 0;
        }

        /// <summary>该节是否占用内存映像。</summary>
        [[nodiscard]] bool IsAllocated() const noexcept
        {
            return (Flags & static_cast<UInt64>(ElfSectionFlags::Alloc)) != 0;
        }

        /// <summary>该节是否可写。</summary>
        [[nodiscard]] bool IsWritable() const noexcept
        {
            return (Flags & static_cast<UInt64>(ElfSectionFlags::Write)) != 0;
        }
    };

    /// <summary>一个 ELF 符号。</summary>
    struct ElfSymbol final
    {
        /// <summary>符号名（已从字符串表解出）。</summary>
        String Name;

        /// <summary>值（函数/对象的虚拟地址，或常量）。</summary>
        UInt64 Value = 0;

        /// <summary>大小。</summary>
        UInt64 Size = 0;

        /// <summary>所在节下标（<c>SHN_UNDEF</c> = 0 表示未定义）。</summary>
        UInt32 SectionIndex = 0;

        /// <summary>绑定类型。</summary>
        ElfSymbolBinding Binding = ElfSymbolBinding::Local;

        /// <summary>符号类型。</summary>
        ElfSymbolType Type = ElfSymbolType::NoType;

        /// <summary>可见性（低 2 位）。</summary>
        UInt8 Visibility = 0;

        /// <summary>是否为未定义符号（需要外部提供）。</summary>
        [[nodiscard]] bool IsUndefined() const noexcept { return SectionIndex == 0; }

        /// <summary>是否为函数。</summary>
        [[nodiscard]] bool IsFunction() const noexcept
        {
            return Type == ElfSymbolType::Function;
        }

        /// <summary>是否对外可见（全局或弱绑定）。</summary>
        [[nodiscard]] bool IsExported() const noexcept
        {
            return Binding == ElfSymbolBinding::Global || Binding == ElfSymbolBinding::Weak;
        }
    };

    /// <summary>一条 ELF 重定位。</summary>
    struct ElfRelocation final
    {
        /// <summary>重定位所在节的虚拟地址（<c>r_offset</c>）。</summary>
        UInt64 Offset = 0;

        /// <summary>符号表下标（0 表示无符号）。</summary>
        UInt32 SymbolIndex = 0;

        /// <summary>重定位类型（<c>r_type</c>，已从 info 里拆出）。</summary>
        UInt32 Type = 0;

        /// <summary>加数（<c>RELA</c> 显式给出；<c>REL</c> 时为 0）。</summary>
        Int64 Addend = 0;

        /// <summary>是否来自带显式加数的 <c>SHT_RELA</c>。</summary>
        bool HasExplicitAddend = false;
    };

    /// <summary>ELF 布局解析结果。</summary>
    struct ElfLayoutResult final
    {
        /// <summary>是否为合法的 ELF（小端、ELF32 或 ELF64）。</summary>
        bool Valid = false;

        /// <summary>是否 64 位（<c>ELFCLASS64</c>）。</summary>
        bool Is64Bit = false;

        /// <summary>目标机器码（<c>e_machine</c>，未解码的原始值）。</summary>
        UInt16 Machine = 0;

        /// <summary>文件类型（<c>e_type</c>：1 = 可重定位, 2 = 可执行, 3 = 共享）。</summary>
        UInt16 FileType = 0;

        /// <summary>入口点虚拟地址。</summary>
        UInt64 Entry = 0;

        /// <summary>节区列表（按节头表顺序，含下标 0 的空节）。</summary>
        Collections::List<ElfSection> Sections;

        /// <summary>错误说明。</summary>
        String Error;
    };

    /// <summary>
    /// 以只读视图方式解析 ELF 文件结构。
    /// </summary>
    /// <remarks>
    /// 只支持**小端** ELF32 / ELF64。大端文件在 <c>Parse</c> 阶段即被拒绝。
    /// 不分配整个文件的副本，全部数据来自调用方提供的 `Span`。
    /// </remarks>
    class ElfLayout final
    {
    public:
        /// <summary>无效下标（与各查找函数的 <c>SizeType</c> 返回值同类型）。</summary>
        /// <remarks>
        /// 必须是 <c>SizeType</c> 而不是 <c>UInt32</c>：`FindSection` 与
        /// `FirstExecutableSection` 都返回 <c>SizeType</c>，哨兵若用窄类型，
        /// 在 64 位平台 `result == NPos` 恒为假 —— 调用方的「找不到」分支永远不进。
        /// </remarks>
        static constexpr SizeType NPos = static_cast<SizeType>(-1);

        /// <summary>禁止实例化。</summary>
        ElfLayout() = delete;

        // ------------------------------------------------------------------
        //  基础读取
        // ------------------------------------------------------------------

        /// <summary>在指定偏移读 16 位小端；越界返回 0。</summary>
        /// <param name="image">完整文件映像。</param>
        /// <param name="offset">文件偏移。</param>
        /// <returns>读到的值，或 0。</returns>
        [[nodiscard]] static UInt16 Read16(Collections::Span<const Byte> image, UInt64 offset)
        {
            if (!InRange(image, offset, 2))
            {
                return 0;
            }
            const SizeType base = static_cast<SizeType>(offset);
            return static_cast<UInt16>(image[base] | (static_cast<UInt16>(image[base + 1]) << 8));
        }

        /// <summary>在指定偏移读 32 位小端；越界返回 0。</summary>
        /// <param name="image">完整文件映像。</param>
        /// <param name="offset">文件偏移。</param>
        /// <returns>读到的值，或 0。</returns>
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
        /// <param name="image">完整文件映像。</param>
        /// <param name="offset">文件偏移。</param>
        /// <returns>读到的值，或 0。</returns>
        [[nodiscard]] static UInt64 Read64(Collections::Span<const Byte> image, UInt64 offset)
        {
            if (!InRange(image, offset, 8))
            {
                return 0;
            }
            const UInt64 low = Read32(image, offset);
            const UInt64 high = Read32(image, offset + 4);
            return low | (high << 32);
        }

        // ------------------------------------------------------------------
        //  布局解析
        // ------------------------------------------------------------------

        /// <summary>解析 ELF 头与节头表。</summary>
        /// <param name="image">完整文件映像。</param>
        /// <param name="result">输出：布局信息。</param>
        /// <returns>合法 ELF 返回 true。</returns>
        /// <remarks>
        /// 校验链：魔数 <c>0x7F 'E' 'L' 'F'</c> → <c>EI_CLASS</c> 是 1 或 2 →
        /// <c>EI_DATA</c> 是 1（小端）→ <c>e_shoff</c> 非 0 → 节头表落在文件内 →
        /// 节名字符串表可用。
        ///
        /// 支持 ELF 扩展编号：<c>e_shnum == 0</c> 时真实节数取自
        /// <c>section[0].sh_size</c>，<c>e_shstrndx == SHN_XINDEX</c>（0xFFFF）时
        /// 真实节名表下标取自 <c>section[0].sh_link</c>。
        /// 节头表步长取自 <c>e_shentsize</c>（大于自然大小时按它走）。
        ///
        /// **不做**的校验：`e_version`、`e_flags`、节头 `sh_addralign`。
        /// 这些字段在真实样本里常年不规范（尤其固件与手写链接脚本产物），
        /// 用它们做门禁会把正常文件判死，而它们对「读节区」毫无影响。
        /// </remarks>
        [[nodiscard]] static bool Parse(Collections::Span<const Byte> image, ElfLayoutResult& result)
        {
            result.Valid = false;
            result.Is64Bit = false;
            result.Machine = 0;
            result.FileType = 0;
            result.Entry = 0;
            result.Sections.Clear();
            result.Error.Clear();

            if (image.Count() < 16)
            {
                result.Error = String("文件太小，装不下 ELF 标识");
                return false;
            }
            if (image[0] != 0x7F || image[1] != 'E' || image[2] != 'L' || image[3] != 'F')
            {
                result.Error = String("缺少 ELF 魔数");
                return false;
            }
            const Byte elfClass = image[4];
            const Byte elfData = image[5];
            if (elfClass != 1 && elfClass != 2)
            {
                result.Error = String("EI_CLASS 必须是 1（32 位）或 2（64 位）");
                return false;
            }
            if (elfData != 1)
            {
                // 大端文件在这里就拒绝：按小端读会得到一堆"看起来合法"的字段
                result.Error = String("只支持小端 ELF（EI_DATA 必须为 1）");
                return false;
            }
            result.Is64Bit = (elfClass == 2);

            const UInt64 headerSize = result.Is64Bit ? 64 : 52;
            if (!InRange(image, 0, headerSize))
            {
                result.Error = String("文件太小，装不下 ELF 头");
                return false;
            }
            result.FileType = Read16(image, 16);
            result.Machine = Read16(image, 18);
            UInt64 sectionTableOffset = 0;
            UInt64 rawSectionCount = 0;
            UInt64 rawNameIndex = 0;
            if (result.Is64Bit)
            {
                result.Entry = Read64(image, 24);
                sectionTableOffset = Read64(image, 40);
                rawSectionCount = Read16(image, 60);
                rawNameIndex = Read16(image, 62);
            }
            else
            {
                result.Entry = Read32(image, 24);
                sectionTableOffset = Read32(image, 32);
                rawSectionCount = Read16(image, 48);
                rawNameIndex = Read16(image, 50);
            }
            if (sectionTableOffset == 0)
            {
                // e_shoff == 0 按规范就是「没有节头表」（剥离过的文件）
                result.Error = String("没有节头表");
                return false;
            }

            // 步长必须取自 e_shentsize，不能硬编码「32 位 40 / 64 位 64」。
            // 链接脚本与固件工具常把 e_shentsize 填得比自然大小更大（留填充），
            // 按自然大小步进会把每一节读成前一节的尾部填充 —— 节名与类型全错，
            // 而节数、总大小这些「看起来对」的量仍然自洽，所以很难被发现。
            // e_shentsize 小于自然大小时视为未填，退回自然大小。
            const UInt64 naturalEntrySize = result.Is64Bit ? 64 : 40;
            const UInt64 declaredEntrySize =
                result.Is64Bit ? Read16(image, 58) : Read16(image, 46);
            const UInt64 entrySize =
                declaredEntrySize >= naturalEntrySize ? declaredEntrySize : naturalEntrySize;
            if (!InRange(image, sectionTableOffset, naturalEntrySize))
            {
                result.Error = String("节头表越界");
                return false;
            }

            // ELF 扩展编号（两者都要走 section[0] 里的替身字段）：
            //   e_shnum    == 0      → 真实节数在 section[0].sh_size
            //   e_shstrndx == 0xFFFF → 真实节名表下标在 section[0].sh_link
            // 把 0 直接当成「没有节区」会把完全合法的文件判死：
            // llvm-readobj 对这类文件能正常列出全部节。
            UInt64 sectionCount = rawSectionCount;
            UInt64 nameIndex = rawNameIndex;
            if (rawSectionCount == 0)
            {
                sectionCount = result.Is64Bit ? Read64(image, sectionTableOffset + 32)
                                              : Read32(image, sectionTableOffset + 20);
            }
            if (rawNameIndex == ShnXIndex)
            {
                nameIndex = Read32(image, result.Is64Bit ? sectionTableOffset + 40
                                                         : sectionTableOffset + 24);
            }
            if (sectionCount == 0)
            {
                result.Error = String("节头表为空");
                return false;
            }
            // 先挡乘溢出，再验范围：sectionCount 来自不可信数据
            if (sectionCount > static_cast<UInt64>(image.Count()) / entrySize)
            {
                result.Error = String("节头表越界");
                return false;
            }
            if (!InRange(image, sectionTableOffset, sectionCount * entrySize))
            {
                result.Error = String("节头表越界");
                return false;
            }

            // 先读出所有节的原始字段（此时名字还是下标）
            Collections::List<UInt32> rawNames;
            for (UInt64 index = 0; index < sectionCount; ++index)
            {
                const UInt64 base = sectionTableOffset + index * entrySize;
                ElfSection section;
                const UInt32 rawName = Read32(image, base);
                rawNames.Add(rawName);
                section.RawType = Read32(image, base + 4);
                section.Type = DecodeType(section.RawType);
                if (result.Is64Bit)
                {
                    section.Flags = Read64(image, base + 8);
                    section.Address = Read64(image, base + 16);
                    section.Offset = Read64(image, base + 24);
                    section.Size = Read64(image, base + 32);
                    section.Link = Read32(image, base + 40);
                    section.EntrySize = Read64(image, base + 56);
                }
                else
                {
                    section.Flags = Read32(image, base + 8);
                    section.Address = Read32(image, base + 12);
                    section.Offset = Read32(image, base + 16);
                    section.Size = Read32(image, base + 20);
                    section.Link = Read32(image, base + 24);
                    section.EntrySize = Read32(image, base + 36);
                }
                result.Sections.Add(section);
            }

            // 用节名表解出所有名字
            if (nameIndex < result.Sections.Count())
            {
                const ElfSection& names = result.Sections[nameIndex];
                if (names.HasFileData() && InRange(image, names.Offset, names.Size))
                {
                    for (SizeType index = 0; index < result.Sections.Count(); ++index)
                    {
                        const UInt32 rawName = rawNames[index];
                        if (rawName >= names.Size)
                        {
                            continue; // 下标越界：留空名，不猜
                        }
                        result.Sections[index].Name =
                            ReadString(image, names.Offset, names.Size, rawName);
                    }
                }
            }
            result.Valid = true;
            return true;
        }

        // ------------------------------------------------------------------
        //  符号表
        // ------------------------------------------------------------------

        /// <summary>解析符号表（优先 <c>SHT_SYMTAB</c>，退回 <c>SHT_DYNSYM</c>）。</summary>
        /// <param name="image">完整文件映像。</param>
        /// <param name="layout">已解析的布局。</param>
        /// <param name="symbols">输出：符号列表（含索引 0 的空符号）。</param>
        /// <returns>找到符号表且解析成功返回 true。</returns>
        /// <remarks>
        /// 字段布局随 32/64 位变化，**且顺序不同**：
        /// <list type="bullet">
        /// <item>Elf64_Sym：name(4) info(1) other(1) shndx(2) value(8) size(8)，共 24 字节</item>
        /// <item>Elf32_Sym：name(4) value(4) size(4) info(1) other(1) shndx(2)，共 16 字节</item>
        /// </list>
        /// 用同一个结构体读两种文件会把 `size` 与 `info` 对调，
        /// 于是「局部函数」被读成「全局对象」。这里按类分支，各自算偏移。
        /// </remarks>
        [[nodiscard]] static bool ReadSymbols(Collections::Span<const Byte> image,
                                              const ElfLayoutResult& layout,
                                              Collections::List<ElfSymbol>& symbols)
        {
            symbols.Clear();
            if (!layout.Valid)
            {
                return false;
            }
            SizeType tableIndex = static_cast<SizeType>(-1);
            for (SizeType index = 0; index < layout.Sections.Count(); ++index)
            {
                if (layout.Sections[index].Type == ElfSectionType::SymbolTable)
                {
                    tableIndex = index;
                    break;
                }
            }
            if (tableIndex == static_cast<SizeType>(-1))
            {
                for (SizeType index = 0; index < layout.Sections.Count(); ++index)
                {
                    if (layout.Sections[index].Type == ElfSectionType::DynamicSymbolTable)
                    {
                        tableIndex = index;
                        break;
                    }
                }
            }
            if (tableIndex == static_cast<SizeType>(-1))
            {
                return false;
            }
            const ElfSection& table = layout.Sections[tableIndex];
            if (!InRange(image, table.Offset, table.Size))
            {
                return false;
            }
            const UInt64 symbolSize = layout.Is64Bit ? 24 : 16;
            if (table.EntrySize != 0 && table.EntrySize != symbolSize)
            {
                // 实体大小不符：宁可拒绝，也不要按猜测的步长错位遍历
                return false;
            }
            const UInt64 count = table.Size / symbolSize;

            // 取出该符号表链接的字符串表
            UInt64 stringOffset = 0;
            UInt64 stringSize = 0;
            if (table.Link < layout.Sections.Count())
            {
                const ElfSection& strings = layout.Sections[table.Link];
                if (strings.HasFileData() && InRange(image, strings.Offset, strings.Size))
                {
                    stringOffset = strings.Offset;
                    stringSize = strings.Size;
                }
            }
            for (UInt64 index = 0; index < count; ++index)
            {
                const UInt64 base = table.Offset + index * symbolSize;
                const UInt32 rawName = Read32(image, base);
                ElfSymbol symbol;
                Byte info = 0;
                if (layout.Is64Bit)
                {
                    info = image[static_cast<SizeType>(base + 4)];
                    symbol.Visibility = static_cast<UInt8>(image[static_cast<SizeType>(base + 5)] & 0x3u);
                    symbol.SectionIndex = Read16(image, base + 6);
                    symbol.Value = Read64(image, base + 8);
                    symbol.Size = Read64(image, base + 16);
                }
                else
                {
                    symbol.Value = Read32(image, base + 4);
                    symbol.Size = Read32(image, base + 8);
                    info = image[static_cast<SizeType>(base + 12)];
                    symbol.Visibility = static_cast<UInt8>(image[static_cast<SizeType>(base + 13)] & 0x3u);
                    symbol.SectionIndex = Read16(image, base + 14);
                }
                symbol.Binding = DecodeBinding(static_cast<UInt8>((info >> 4) & 0xFu));
                symbol.Type = DecodeSymbolType(static_cast<UInt8>(info & 0xFu));
                if (stringSize != 0 && rawName < stringSize)
                {
                    symbol.Name = ReadString(image, stringOffset, stringSize, rawName);
                }
                symbols.Add(symbol);
            }
            return true;
        }

        // ------------------------------------------------------------------
        //  重定位
        // ------------------------------------------------------------------

        /// <summary>解析全部重定位节（<c>SHT_RELA</c> 与 <c>SHT_REL</c>）。</summary>
        /// <param name="image">完整文件映像。</param>
        /// <param name="layout">已解析的布局。</param>
        /// <param name="relocations">输出：重定位列表（按节顺序、节内升序）。</param>
        /// <returns>至少解析出一个重定位节返回 true。</returns>
        /// <remarks>
        /// 64 位与 32 位的 `r_info` **打包方式不同**：
        /// <list type="bullet">
        /// <item>Elf64_Rela：offset(8) info(8) addend(8)；符号下标 = info &gt;&gt; 32，类型 = info &amp; 0xFFFFFFFF</item>
        /// <item>Elf32_Rel：offset(4) info(4)；符号下标 = info &gt;&gt; 8，类型 = info &amp; 0xFF</item>
        /// </list>
        /// 把 32 位的拆法用到 64 位上会让符号下标变成 0，于是每条重定位
        /// 都「指向第一个符号」，看起来像解析成功。
        /// </remarks>
        [[nodiscard]] static bool ReadRelocations(Collections::Span<const Byte> image,
                                                  const ElfLayoutResult& layout,
                                                  Collections::List<ElfRelocation>& relocations)
        {
            relocations.Clear();
            if (!layout.Valid)
            {
                return false;
            }
            bool found = false;
            for (SizeType index = 0; index < layout.Sections.Count(); ++index)
            {
                const ElfSection& section = layout.Sections[index];
                const bool rela = section.Type == ElfSectionType::Rela;
                const bool rel = section.Type == ElfSectionType::Rel;
                if (!rela && !rel)
                {
                    continue;
                }
                if (!InRange(image, section.Offset, section.Size))
                {
                    continue;
                }
                // 步长同样以 sh_entsize 为准（与节头表同一类问题）：
                // 重定位节的 sh_entsize 正常等于自然大小，但被工具改写或留填充时
                // 按自然大小步进会把条目读串。小于自然大小时视为未填。
                const UInt64 naturalSize = layout.Is64Bit ? (rela ? 24 : 16) : (rela ? 12 : 8);
                const UInt64 relocationEntrySize =
                    section.EntrySize >= naturalSize ? section.EntrySize : naturalSize;
                const UInt64 count = section.Size / relocationEntrySize;
                for (UInt64 step = 0; step < count; ++step)
                {
                    const UInt64 base = section.Offset + step * relocationEntrySize;
                    ElfRelocation relocation;
                    relocation.HasExplicitAddend = rela;
                    if (layout.Is64Bit)
                    {
                        relocation.Offset = Read64(image, base);
                        const UInt64 info = Read64(image, base + 8);
                        relocation.SymbolIndex = static_cast<UInt32>(info >> 32);
                        relocation.Type = static_cast<UInt32>(info & 0xFFFFFFFFull);
                        if (rela)
                        {
                            relocation.Addend = static_cast<Int64>(Read64(image, base + 16));
                        }
                    }
                    else
                    {
                        relocation.Offset = Read32(image, base);
                        const UInt32 info = Read32(image, base + 4);
                        relocation.SymbolIndex = info >> 8;
                        relocation.Type = info & 0xFFu;
                        if (rela)
                        {
                            relocation.Addend = static_cast<Int32>(Read32(image, base + 8));
                        }
                    }
                    relocations.Add(relocation);
                }
                found = true;
            }
            return found;
        }

        // ------------------------------------------------------------------
        //  辅助
        // ------------------------------------------------------------------

        /// <summary>按名字查节下标。</summary>
        /// <param name="layout">已解析的布局。</param>
        /// <param name="name">节名。</param>
        /// <returns>节下标，或 <c>NPos</c>。</returns>
        [[nodiscard]] static SizeType FindSection(const ElfLayoutResult& layout, const String& name)
        {
            for (SizeType index = 0; index < layout.Sections.Count(); ++index)
            {
                if (layout.Sections[index].Name == name)
                {
                    return index;
                }
            }
            return static_cast<SizeType>(-1);
        }

        /// <summary>找第一个可执行的已分配节（代码节）。</summary>
        /// <param name="layout">已解析的布局。</param>
        /// <returns>节下标，或 <c>NPos</c>。</returns>
        /// <remarks>
        /// 判据是「SHF_EXECINSTR 且 SHF_ALLOC」。只看 EXECINSTR 会命中
        /// 某些链接脚本里的元数据节；只看 ALLOC 会命中 .data。
        /// </remarks>
        [[nodiscard]] static SizeType FirstExecutableSection(const ElfLayoutResult& layout)
        {
            for (SizeType index = 0; index < layout.Sections.Count(); ++index)
            {
                const ElfSection& section = layout.Sections[index];
                if (section.IsExecutable() && section.IsAllocated() && section.Size != 0)
                {
                    return index;
                }
            }
            for (SizeType index = 0; index < layout.Sections.Count(); ++index)
            {
                if (layout.Sections[index].IsExecutable() && layout.Sections[index].Size != 0)
                {
                    return index;
                }
            }
            return static_cast<SizeType>(-1);
        }

        /// <summary>列出全部导出（全局或弱绑定、已定义、非文件符号）。</summary>
        /// <param name="symbols">已解析的符号表。</param>
        /// <param name="exports">输出：导出符号。</param>
        /// <returns>有导出返回 true。</returns>
        /// <remarks>
        /// 排除条件必须写全：
        /// <list type="bullet">
        /// <item><c>IsUndefined()</c>（<c>shndx == 0</c>）表示需要外部提供，不是导出；</item>
        /// <item><c>STT_FILE</c> 只是源文件名，不是代码或数据；</item>
        /// <item><c>STT_SECTION</c> 是节占位符，通常没有名字。</item>
        /// </list>
        /// 漏掉任何一条都会让导出列表里混进「未定义的 printf」这类项。
        /// </remarks>
        [[nodiscard]] static bool CollectExports(const Collections::List<ElfSymbol>& symbols,
                                                 Collections::List<ElfSymbol>& exports)
        {
            exports.Clear();
            for (SizeType index = 0; index < symbols.Count(); ++index)
            {
                const ElfSymbol& symbol = symbols[index];
                if (!symbol.IsExported() || symbol.IsUndefined())
                {
                    continue;
                }
                if (symbol.Type == ElfSymbolType::File || symbol.Type == ElfSymbolType::Section)
                {
                    continue;
                }
                if (symbol.Name.IsEmpty())
                {
                    continue;
                }
                exports.Add(symbol);
            }
            return !exports.IsEmpty();
        }

    private:
        /// <summary><c>SHN_XINDEX</c>：<c>e_shstrndx</c> 的「看 section[0].sh_link」标记。</summary>
        static constexpr UInt64 ShnXIndex = 0xFFFFull;

        /// <summary>判断一段范围是否在映像内。</summary>
        /// <param name="image">完整文件映像。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="length">长度。</param>
        /// <returns>全在范围内返回 true。</returns>
        [[nodiscard]] static bool InRange(Collections::Span<const Byte> image, UInt64 offset,
                                          UInt64 length)
        {
            return offset <= image.Count() && length <= static_cast<UInt64>(image.Count()) - offset;
        }

        /// <summary>从字符串表读一个以 0 结尾的串。</summary>
        /// <param name="image">完整文件映像。</param>
        /// <param name="tableOffset">字符串表在文件内的偏移。</param>
        /// <param name="tableSize">字符串表大小。</param>
        /// <param name="index">串在表内的下标。</param>
        /// <returns>解出的字符串（找不到结尾 0 时返回已读到的部分）。</returns>
        /// <remarks>
        /// **下标是相对字符串表的**，不是文件偏移。把它们混用是 ELF 解析里
        /// 最常见的错误：得到的字符串看似合法（因为表后面常常紧跟别的可打印
        /// 数据），只有把整张表打出来才会发现错位。
        /// </remarks>
        [[nodiscard]] static String ReadString(Collections::Span<const Byte> image,
                                               UInt64 tableOffset, UInt64 tableSize, UInt64 index)
        {
            if (index >= tableSize)
            {
                return String();
            }
            const UInt64 start = tableOffset + index;
            const UInt64 limit = tableSize - index;
            String text;
            for (UInt64 step = 0; step < limit; ++step)
            {
                const UInt64 position = start + step;
                if (position >= image.Count())
                {
                    break;
                }
                const Byte value = image[static_cast<SizeType>(position)];
                if (value == 0)
                {
                    break;
                }
                text += static_cast<char>(value);
            }
            return text;
        }

        /// <summary>把原始节类型解码成枚举。</summary>
        /// <param name="raw">原始值。</param>
        /// <returns>节类型。</returns>
        [[nodiscard]] static ElfSectionType DecodeType(UInt32 raw)
        {
            switch (raw)
            {
            case 0: return ElfSectionType::Null;
            case 1: return ElfSectionType::ProgBits;
            case 2: return ElfSectionType::SymbolTable;
            case 3: return ElfSectionType::StringTable;
            case 4: return ElfSectionType::Rela;
            case 5: return ElfSectionType::Hash;
            case 6: return ElfSectionType::Dynamic;
            case 7: return ElfSectionType::Note;
            case 8: return ElfSectionType::NoBits;
            case 9: return ElfSectionType::Rel;
            case 11: return ElfSectionType::DynamicSymbolTable;
            case 14: return ElfSectionType::InitArray;
            case 15: return ElfSectionType::FiniArray;
            default: return ElfSectionType::Other;
            }
        }

        /// <summary>把原始绑定值解码成枚举。</summary>
        /// <param name="raw">原始值（<c>info</c> 高 4 位）。</param>
        /// <returns>绑定类型。</returns>
        [[nodiscard]] static ElfSymbolBinding DecodeBinding(UInt8 raw)
        {
            switch (raw)
            {
            case 0: return ElfSymbolBinding::Local;
            case 1: return ElfSymbolBinding::Global;
            case 2: return ElfSymbolBinding::Weak;
            default: return ElfSymbolBinding::Other;
            }
        }

        /// <summary>把原始符号类型解码成枚举。</summary>
        /// <param name="raw">原始值（<c>info</c> 低 4 位）。</param>
        /// <returns>符号类型。</returns>
        [[nodiscard]] static ElfSymbolType DecodeSymbolType(UInt8 raw)
        {
            switch (raw)
            {
            case 0: return ElfSymbolType::NoType;
            case 1: return ElfSymbolType::Object;
            case 2: return ElfSymbolType::Function;
            case 3: return ElfSymbolType::Section;
            case 4: return ElfSymbolType::File;
            case 5: return ElfSymbolType::Common;
            case 6: return ElfSymbolType::Tls;
            default: return ElfSymbolType::Other;
            }
        }
    };
} // namespace ASL::ReverseEngineering
