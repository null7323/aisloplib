// ============================================================================
//  第 137 轮：Mach-O 布局视图（补全 ELF / PE / Mach-O 三大可执行格式）
//  测试镜像逐字节手工构建（与真实 macOS 产物同构：CF FA ED FE 起头）；
//  期望值按 Apple mach-o/loader.h 的字段偏移逐项推演。
// ============================================================================
#include "../ASL/ReverseEngineering/MachOSections.h"

namespace Round137Detail
{
    namespace RE = ReverseEngineering;
    using RE::MachOLayout;
    using RE::MachOLayoutResult;
    using RE::MachOSection;
    using RE::MachOSymbol;

    /// <summary>字节缓冲构建器（LE 写入）。</summary>
    struct ImageBuilder final
    {
        Collections::List<Byte> Buffer;

        void Put8(Byte value) { Buffer.PushBack(value); }

        void Put32(UInt32 value)
        {
            for (int i = 0; i < 4; ++i)
            {
                Put8(static_cast<Byte>((value >> (8 * i)) & 0xFFu));
            }
        }

        void Put64(UInt64 value)
        {
            for (int i = 0; i < 8; ++i)
            {
                Put8(static_cast<Byte>((value >> (8 * i)) & 0xFFu));
            }
        }

        void PutName(const char* name, SizeType width)
        {
            const SizeType length = static_cast<SizeType>(strlen(name));
            for (SizeType i = 0; i < width; ++i)
            {
                Put8(i < length ? static_cast<Byte>(name[i]) : static_cast<Byte>(0));
            }
        }

        void Patch32(SizeType offset, UInt32 value)
        {
            for (int i = 0; i < 4; ++i)
            {
                Buffer.Data()[offset + static_cast<SizeType>(i)] =
                    static_cast<Byte>((value >> (8 * i)) & 0xFFu);
            }
        }

        [[nodiscard]] Collections::Span<const Byte> AsSpan() const
        {
            return Collections::Span<const Byte>(Buffer.Data(), Buffer.Count());
        }
    };

    /// <summary>
    /// 构建一个 64 位 Mach-O：LC_SEGMENT_64(__TEXT, 两节) [+ LC_UUID]
    /// [+ LC_SYMTAB(3 符号)]。withSymbols 时返回符号表布局参数。
    /// </summary>
    struct BuiltImage final
    {
        Collections::List<Byte> Image;
        SizeType SymtabOffset = 0;   // LC_SYMTAB 命令在映像中的位置（便于改坏它）
    };

    [[nodiscard]] inline BuiltImage Build64(bool withUuid, bool withSymbols)
    {
        BuiltImage built;
        ImageBuilder builder;
        const UInt32 commandCount = 1u + (withUuid ? 1u : 0u) + (withSymbols ? 1u : 0u);
        // 头（32 字节）+ 命令区大小先算：
        const UInt32 segmentSize = 72u + 2u * 80u;   // LC_SEGMENT_64 + 2 节
        const UInt32 uuidSize = 24u;                 // LC_UUID
        const UInt32 symtabSize = 24u;               // LC_SYMTAB
        UInt32 commandsSize = segmentSize + (withUuid ? uuidSize : 0u) +
                              (withSymbols ? symtabSize : 0u);
        const UInt32 headerSize = 32u;
        const UInt32 segmentOffset = headerSize;
        const UInt32 uuidOffset = segmentOffset + segmentSize;
        const UInt32 symtabOffset = uuidOffset + (withUuid ? uuidSize : 0u);
        // 符号表数据区跟在命令区之后
        const UInt32 nlistSize = withSymbols ? 3u * 16u : 0u;
        const UInt32 dataStart = headerSize + commandsSize;
        const UInt32 symEntryOffset = dataStart;
        const UInt32 strtabOffset = symEntryOffset + nlistSize;
        const UInt32 strtabSize = withSymbols ? 22u : 0u;
        // "\0" "_main\0"(6) "_global\0"(8) "_undef\0"(7) = 1+6+8+7 = 22

        builder.Put32(0xFEEDFACFu);      // MH_MAGIC_64
        builder.Put32(0x01000007u);      // cputype = x86_64
        builder.Put32(3u);               // cpusubtype
        builder.Put32(1u);               // filetype = MH_OBJECT
        builder.Put32(commandCount);
        builder.Put32(commandsSize);
        builder.Put32(0u);               // flags
        builder.Put32(0u);               // reserved

        // LC_SEGMENT_64
        builder.Put32(0x19u);            // LC_SEGMENT_64
        builder.Put32(segmentSize);
        builder.PutName("__TEXT", 16);
        builder.Put64(0x1000u);          // vmaddr
        builder.Put64(0x3000u);          // vmsize
        builder.Put64(0u);               // fileoff
        builder.Put64(0x100u);           // filesize
        builder.Put32(7u);               // maxprot
        builder.Put32(5u);               // initprot
        builder.Put32(2u);               // nsects
        builder.Put32(0u);               // flags
        // __text（可执行）
        builder.PutName("__text", 16);
        builder.PutName("__TEXT", 16);
        builder.Put64(0x1000u);          // addr
        builder.Put64(0x40u);            // size
        builder.Put32(0u);               // offset
        builder.Put32(4u);               // align = 2^4
        builder.Put32(0u);               // reloff
        builder.Put32(0u);               // nreloc
        builder.Put32(0x80000400u);      // S_ATTR_PURE_INSTRUCTIONS | SOME_INSTRUCTIONS
        builder.Put32(0u);
        builder.Put32(0u);
        builder.Put32(0u);
        // __data
        builder.PutName("__data", 16);
        builder.PutName("__TEXT", 16);
        builder.Put64(0x1100u);
        builder.Put64(0x20u);
        builder.Put32(64u);
        builder.Put32(3u);
        builder.Put32(0u);
        builder.Put32(0u);
        builder.Put32(0u);
        builder.Put32(0u);
        builder.Put32(0u);
        builder.Put32(0u);

        if (withUuid)
        {
            builder.Put32(0x1Bu);        // LC_UUID
            builder.Put32(uuidSize);
            for (int i = 0; i < 16; ++i)
            {
                builder.Put8(static_cast<Byte>(i + 1));
            }
        }

        if (withSymbols)
        {
            builder.Put32(0x2u);         // LC_SYMTAB
            builder.Put32(symtabSize);
            builder.Put32(symEntryOffset);   // symoff
            builder.Put32(3u);               // nsyms
            builder.Put32(strtabOffset);     // stroff
            builder.Put32(strtabSize);       // strsize
        }
        CHECK(builder.Buffer.Count() == symtabOffset + (withSymbols ? symtabSize : 0u));

        if (withSymbols)
        {
            // nlist64 #0：外部已定义 _main（n_type = N_EXT|N_SECT = 0x0F，节 1）
            builder.Put32(1u);               // n_strx → "_main"
            builder.Put8(0x0Fu);
            builder.Put8(1u);                // n_sect
            builder.Put8(0u);
            builder.Put8(0u);
            builder.Put64(0x1000u);          // n_value
            // nlist64 #1：本地已定义 _global（n_type = N_SECT = 0x0E，节 1）
            builder.Put32(7u);               // n_strx → "_global"
            builder.Put8(0x0Eu);
            builder.Put8(1u);
            builder.Put8(0u);
            builder.Put8(0u);
            builder.Put64(0x1100u);
            // nlist64 #2：未定义外部 _undef（n_type = N_EXT = 0x01，节 0）
            builder.Put32(15u);              // n_strx → "_undef"
            builder.Put8(0x01u);
            builder.Put8(0u);
            builder.Put8(0u);
            builder.Put8(0u);
            builder.Put64(0u);               // n_value = 0
            // 字符串表："\0_main\0_global\0_undef\0"
            builder.Put8(0x00);
            for (const char* name : {"_main", "_global", "_undef"})
            {
                for (const char* p = name; *p != '\0'; ++p)
                {
                    builder.Put8(static_cast<Byte>(*p));
                }
                builder.Put8(0x00);
            }
        }

        built.Image = std::move(builder.Buffer);
        built.SymtabOffset = symtabOffset;
        return built;
    }

    /// <summary>把映像包成只读 Span。</summary>
    inline Collections::Span<const Byte> AsSpan(const Collections::List<Byte>& buffer)
    {
        return Collections::Span<const Byte>(buffer.Data(), buffer.Count());
    }

    // ------------------------------------------------------------------
    //  64 位基本布局：段/节/查找助手
    // ------------------------------------------------------------------

    inline void TestMachO64Basic()
    {
        const BuiltImage built = Build64(false, false);
        MachOLayoutResult result;
        CHECK(MachOLayout::Parse(AsSpan(built.Image), result));
        CHECK(result.Valid);
        CHECK(result.Is64Bit);
        CHECK(result.CpuType == 0x01000007u);
        CHECK(result.FileType == 1u);
        CHECK(result.Error.IsEmpty());

        // 命令计数与段/节展开
        CHECK(result.LoadCommandCount == 1);
        CHECK(result.Segments.Count() == 1);
        CHECK(result.Sections.Count() == 2);
        CHECK(result.Segments[0].Name == String("__TEXT"));
        CHECK(result.Segments[0].VmAddress == 0x1000u);
        CHECK(result.Segments[0].VmSize == 0x3000u);
        CHECK(result.Segments[0].FileSize == 0x100u);
        CHECK(result.Segments[0].SectionCount == 2);

        // 节字段与可执行判定
        const SizeType text = MachOLayout::FindSection(result, StringView("__text"));
        CHECK(text != MachOLayout::NPos);
        CHECK(result.Sections[text].Address == 0x1000u);
        CHECK(result.Sections[text].Size == 0x40u);
        CHECK(result.Sections[text].Offset == 0u);
        CHECK(result.Sections[text].Alignment == 4u);
        CHECK(result.Sections[text].IsExecutable());
        CHECK(result.Sections[text].SegmentName == String("__TEXT"));
        const SizeType data = MachOLayout::FindSection(result, StringView("__data"));
        CHECK(data != MachOLayout::NPos);
        CHECK(!result.Sections[data].IsExecutable());

        // 查找助手
        CHECK(MachOLayout::FindSegment(result, StringView("__TEXT")) == 0);
        CHECK(MachOLayout::FindSection(result, StringView("__bss")) ==
              MachOLayout::NPos);
        CHECK(MachOLayout::FirstExecutableSection(result) == text);
        CHECK(result.Symbols.IsEmpty());
    }

    // ------------------------------------------------------------------
    //  LC_UUID 跳过 + LC_SYMTAB 符号解析
    // ------------------------------------------------------------------

    inline void TestMachOSymbols()
    {
        const BuiltImage built = Build64(true, true);
        MachOLayoutResult result;
        CHECK(MachOLayout::Parse(AsSpan(built.Image), result));
        CHECK(result.Valid);
        CHECK(result.LoadCommandCount == 3);  // segment + uuid + symtab
        CHECK(result.Segments.Count() == 1);
        CHECK(result.Sections.Count() == 2);

        CHECK(result.Symbols.Count() == 3);
        CHECK(result.Symbols[0].Name == String("_main"));
        CHECK(result.Symbols[0].Value == 0x1000u);
        CHECK(result.Symbols[0].IsExternal());
        CHECK(result.Symbols[0].IsDefined());
        CHECK(!result.Symbols[0].IsUndefined());

        CHECK(result.Symbols[1].Name == String("_global"));
        CHECK(result.Symbols[1].Value == 0x1100u);
        CHECK(!result.Symbols[1].IsExternal());
        CHECK(result.Symbols[1].IsDefined());

        CHECK(result.Symbols[2].Name == String("_undef"));
        CHECK(result.Symbols[2].Value == 0u);
        CHECK(result.Symbols[2].IsExternal());
        CHECK(result.Symbols[2].IsUndefined());
        CHECK(!result.Symbols[2].IsDefined());
    }

    // ------------------------------------------------------------------
    //  32 位变体（LC_SEGMENT + nlist32）
    // ------------------------------------------------------------------

    inline void TestMachO32()
    {
        ImageBuilder builder;
        builder.Put32(0xFEEDFACEu);      // MH_MAGIC（32 位）
        builder.Put32(7u);               // cputype = i386
        builder.Put32(3u);
        builder.Put32(1u);               // MH_OBJECT
        builder.Put32(1u);               // ncmds
        builder.Put32(56u + 68u);        // sizeofcmds = segment + 1 节
        builder.Put32(0u);               // flags
        // LC_SEGMENT（32 位）
        builder.Put32(0x1u);
        builder.Put32(56u + 68u);
        builder.PutName("__TEXT", 16);
        builder.Put32(0x2000u);          // vmaddr
        builder.Put32(0x1000u);          // vmsize
        builder.Put32(0u);               // fileoff
        builder.Put32(0x80u);            // filesize
        builder.Put32(7u);
        builder.Put32(5u);
        builder.Put32(1u);               // nsects
        builder.Put32(0u);
        builder.PutName("__text", 16);
        builder.PutName("__TEXT", 16);
        builder.Put32(0x2000u);          // addr
        builder.Put32(0x10u);            // size
        builder.Put32(0u);               // offset
        builder.Put32(2u);               // align
        builder.Put32(0u);
        builder.Put32(0u);
        builder.Put32(0x80000400u);
        builder.Put32(0u);
        builder.Put32(0u);

        MachOLayoutResult result;
        CHECK(MachOLayout::Parse(AsSpan(builder.Buffer), result));
        CHECK(result.Valid);
        CHECK(!result.Is64Bit);
        CHECK(result.CpuType == 7u);
        CHECK(result.Segments.Count() == 1);
        CHECK(result.Segments[0].VmAddress == 0x2000u);
        CHECK(result.Sections.Count() == 1);
        CHECK(result.Sections[0].Name == String("__text"));
        CHECK(result.Sections[0].Size == 0x10u);
        CHECK(result.Sections[0].IsExecutable());
    }

    // ------------------------------------------------------------------
    //  失败路径：魔数 / 命令区 / 内嵌节 / 符号表越界
    // ------------------------------------------------------------------

    inline void TestMachOFailures()
    {
        // (a) 字节交换魔数（大端 MH_CIGAM_64）拒绝
        {
            ImageBuilder builder;
            builder.Put32(0xCFFAEDFEu);
            for (int i = 0; i < 6; ++i)
            {
                builder.Put32(0u);   // 补齐 28 字节，避免先触发"文件太小"
            }
            MachOLayoutResult result;
            CHECK(!MachOLayout::Parse(AsSpan(builder.Buffer), result));
            CHECK(!result.Valid);
            CHECK(result.Error.Contains(StringView("魔数")));
        }

        // (b) Fat/Universal 容器魔数拒绝
        {
            ImageBuilder builder;
            builder.Put32(0xCAFEBABEu);
            MachOLayoutResult result;
            CHECK(!MachOLayout::Parse(AsSpan(builder.Buffer), result));
        }

        // (c) cmdsize 过小
        {
            ImageBuilder builder;
            builder.Put32(0xFEEDFACFu);
            builder.Put32(0x01000007u);
            builder.Put32(3u);
            builder.Put32(1u);
            builder.Put32(1u);               // ncmds
            builder.Put32(8u);               // sizeofcmds
            builder.Put32(0u);
            builder.Put32(0u);
            builder.Put32(0x19u);            // LC_SEGMENT_64
            builder.Put32(4u);               // cmdsize < 8 → 拒绝
            MachOLayoutResult result;
            CHECK(!MachOLayout::Parse(AsSpan(builder.Buffer), result));
            CHECK(result.Error.Contains(StringView("cmdsize")));
        }

        // (d) cmdsize 越出命令区
        {
            ImageBuilder builder;
            builder.Put32(0xFEEDFACFu);
            builder.Put32(0x01000007u);
            builder.Put32(3u);
            builder.Put32(1u);
            builder.Put32(1u);
            builder.Put32(16u);              // sizeofcmds
            builder.Put32(0u);
            builder.Put32(0u);
            builder.Put32(0x19u);
            builder.Put32(72u);              // cmdsize 超过 16 → 拒绝
            MachOLayoutResult result;
            CHECK(!MachOLayout::Parse(AsSpan(builder.Buffer), result));
        }

        // (e) LC_SEGMENT_64 内嵌节数越界（nsects×80 > cmdsize-72）
        {
            ImageBuilder builder;
            builder.Put32(0xFEEDFACFu);
            builder.Put32(0x01000007u);
            builder.Put32(3u);
            builder.Put32(1u);
            builder.Put32(1u);
            builder.Put32(72u);
            builder.Put32(0u);
            builder.Put32(0u);
            builder.Put32(0x19u);
            builder.Put32(72u);              // 恰好放下固定部分（含 maxprot/initprot）
            builder.PutName("__TEXT", 16);
            builder.Put64(0u);
            builder.Put64(0u);
            builder.Put64(0u);
            builder.Put64(0u);
            builder.Put32(7u);               // maxprot
            builder.Put32(5u);               // initprot
            builder.Put32(1u);               // nsects = 1，但 cmdsize 没给节留空间
            builder.Put32(0u);               // flags
            MachOLayoutResult result;
            CHECK(!MachOLayout::Parse(AsSpan(builder.Buffer), result));
            CHECK(result.Error.Contains(StringView("内嵌节")));
        }

        // (f) 符号表越界：symoff 指向映像外
        {
            BuiltImage built = Build64(true, true);
            built.Image.Data()[built.SymtabOffset + 8] = 0xFF;   // symoff 低字节
            built.Image.Data()[built.SymtabOffset + 9] = 0xFF;
            built.Image.Data()[built.SymtabOffset + 10] = 0xFF;
            built.Image.Data()[built.SymtabOffset + 11] = 0xFF;
            MachOLayoutResult result;
            CHECK(!MachOLayout::Parse(AsSpan(built.Image), result));
            CHECK(result.Error.Contains(StringView("符号表")));
        }

        // (g) 空映像
        {
            Collections::List<Byte> empty;
            MachOLayoutResult result;
            CHECK(!MachOLayout::Parse(AsSpan(empty), result));
        }
    }
}

/// <summary>
/// 第 137 轮测试入口：Mach-O 布局视图（64/32 位、符号表、未知命令、失败路径）。
/// </summary>
inline void TestRound137()
{
    Round137Detail::TestMachO64Basic();
    Round137Detail::TestMachOSymbols();
    Round137Detail::TestMachO32();
    Round137Detail::TestMachOFailures();
}
