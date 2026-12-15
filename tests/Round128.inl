// ============================================================================
//  第 128 轮：ELF 布局解析（节区 / 符号表 / 重定位）
//  断言的真值全部来自**手工按 ELF 规范拼装的字节**，
//  编码字段（e_shnum == 0 的扩展编号、SHN_XINDEX、e_shentsize 填充、
//  Elf32_Sym 与 Elf64_Sym 字段顺序差异、r_info 打包方式）都是规范原文，
//  与库内任何实现无关。
// ============================================================================
#include "../ASL/ReverseEngineering/ReverseEngineering.h"

namespace Round128Detail
{
    using ReverseEngineering::ElfLayout;
    using ReverseEngineering::ElfLayoutResult;
    using ReverseEngineering::ElfRelocation;
    using ReverseEngineering::ElfSection;
    using ReverseEngineering::ElfSectionType;
    using ReverseEngineering::ElfSymbol;
    using ReverseEngineering::ElfSymbolBinding;
    using ReverseEngineering::ElfSymbolType;

    template <typename TValue>
    using List = Collections::List<TValue>;

    // ------------------------------------------------------------------
    //  小端写字节
    /// <summary>确保缓冲区至少能容纳 offset + length 字节（只增长，绝不缩短）。</summary>
    /// <remarks>
    /// 必须写成「只增长」：构造器是先把整个文件 `Resize` 到最终大小、再往各处回填字段，
    /// 若这里无条件 `Resize(offset + length)`，每次往靠前的字段写值都会把后面
    /// 已经写好的内容截掉 —— 节名表与 .text 会被清零，最终文件长度也不对。
    /// </remarks>
    inline void Ensure(List<Byte>& buffer, SizeType needed)
    {
        if (buffer.Count() < needed)
        {
            buffer.Resize(needed);
        }
    }

    inline void Put16(List<Byte>& buffer, SizeType offset, UInt32 value)
    {
        Ensure(buffer, offset + 2u);
        buffer[offset] = static_cast<Byte>(value & 0xFFu);
        buffer[offset + 1] = static_cast<Byte>((value >> 8) & 0xFFu);
    }

    inline void Put32(List<Byte>& buffer, SizeType offset, UInt32 value)
    {
        Ensure(buffer, offset + 4u);
        for (SizeType index = 0; index < 4; ++index)
        {
            buffer[offset + index] = static_cast<Byte>((value >> (8 * index)) & 0xFFu);
        }
    }

    inline void Put64(List<Byte>& buffer, SizeType offset, UInt64 value)
    {
        Ensure(buffer, offset + 8u);
        for (SizeType index = 0; index < 8; ++index)
        {
            buffer[offset + index] = static_cast<Byte>((value >> (8 * index)) & 0xFFull);
        }
    }

    /// <summary>原样拷贝 length 个字节（字符串表里含内嵌 0，不能用 C 串拷贝）。</summary>
    inline void PutRaw(List<Byte>& buffer, SizeType offset, const char* data, SizeType length)
    {
        Ensure(buffer, offset + length);
        for (SizeType index = 0; index < length; ++index)
        {
            buffer[offset + index] = static_cast<Byte>(data[index]);
        }
    }

    // 节名字符串表（长度含末尾 0，共 59 字节）。
    // 偏移即各节名在表内的下标：
    //   1=.shstrtab 11=.text 17=.symtab 25=.strtab 33=.rela.text 44=.rel.text 54=.bss
    constexpr SizeType ShstrLength = 59;
    constexpr SizeType NameShstrtab = 1;
    constexpr SizeType NameText = 11;
    constexpr SizeType NameSymtab = 17;
    constexpr SizeType NameStrtab = 25;
    constexpr SizeType NameRelaText = 33;
    constexpr SizeType NameRelText = 44;
    constexpr SizeType NameBss = 54;

    /// <summary>节名字符串表内容（59 字节，含内嵌 0）。</summary>
    inline const char* ShstrData()
    {
        return "\0.shstrtab\0.text\0.symtab\0.strtab\0.rela.text\0.rel.text\0.bss";
    }

    // 符号字符串表（28 字节）：0="" 1="first_symbol" 14="second_symbol"
    constexpr SizeType StrtabLength = 28;
    inline const char* StrtabData()
    {
        return "\0first_symbol\0second_symbol";
    }

    // ------------------------------------------------------------------
    //  合成 ELF 构造器
    // ------------------------------------------------------------------

    /// <summary>
    /// 一个最小 ELF，用开关切换规范变体。
    /// 用来断言「读法必须按规范，而不是按常见布局」。
    /// </summary>
    struct Synthetic final
    {
        bool Is64 = true;
        UInt64 SectionHeaderPad = 0;  ///< e_shentsize 相对自然大小的额外填充
        bool UseExtendedCount = false;///< e_shnum = 0，真实节数在 section[0].sh_size
        bool UseExtendedNameIndex = false; ///< e_shstrndx = 0xFFFF，真实索引在 sh_link
        bool WithSymbols = false;     ///< 追加 .symtab（2 个符号）
        bool WithRelocations = false; ///< 追加 .rela.text（2 条重定位）
        UInt64 RelocationPad = 0;     ///< 重定位节 sh_entsize 的额外填充
        bool WithNoBits = false;      ///< 追加 .bss（SHT_NOBITS）

        [[nodiscard]] UInt64 NaturalHeaderSize() const noexcept { return Is64 ? 64 : 40; }
        [[nodiscard]] UInt64 ElfHeaderSize() const noexcept { return Is64 ? 64 : 52; }
        [[nodiscard]] UInt64 RelocationNaturalSize() const noexcept
        {
            if (Is64)
            {
                return 24;
            }
            return 12;
        }

        /// <summary>生成完整文件字节。</summary>
        [[nodiscard]] List<Byte> Build() const
        {
            List<Byte> buffer;

            // ---- 各块的固定布局 ----
            const SizeType headerLen = static_cast<SizeType>(ElfHeaderSize());
            const SizeType shstrOff = headerLen;
            const SizeType textOff = shstrOff + ShstrLength;
            const SizeType textLen = 8;
            const SizeType strtabOff = textOff + textLen;
            const SizeType symtabOff = strtabOff + StrtabLength;
            const SizeType symtabLen = Is64 ? 48 : 32; // 2 项
            const SizeType relaOff = symtabOff + symtabLen;
            const SizeType relaEntry = static_cast<SizeType>(RelocationNaturalSize() +
                                                             RelocationPad);
            const SizeType relaLen = relaEntry * 2;
            const SizeType afterRelocations = relaOff + relaLen;

            // ---- 收集节 -- 先声明类型再用 ----
            struct SectionSpec
            {
                UInt32 NameIndex = 0;
                UInt32 Type = 0;
                UInt64 Flags = 0;
                UInt64 Address = 0;
                UInt64 Offset = 0;
                UInt64 Size = 0;
                UInt32 Link = 0;
                UInt32 Info = 0;
                UInt64 Align = 0;
                UInt64 EntrySize = 0;
            };

            List<SectionSpec> specs;
            SectionSpec nullSection;
            specs.Add(nullSection);

            SectionSpec shstrSection;
            shstrSection.NameIndex = NameShstrtab;
            shstrSection.Type = 3; // SHT_STRTAB
            shstrSection.Offset = shstrOff;
            shstrSection.Size = ShstrLength;
            shstrSection.Align = 1;
            const SizeType shstrIndex = specs.Count();
            specs.Add(shstrSection);

            SectionSpec textSection;
            textSection.NameIndex = NameText;
            textSection.Type = 1; // SHT_PROGBITS
            textSection.Flags = 0x6; // SHF_ALLOC | SHF_EXECINSTR
            textSection.Address = 0x1000;
            textSection.Offset = textOff;
            textSection.Size = textLen;
            textSection.Align = 16;
            const SizeType textIndex = specs.Count();
            specs.Add(textSection);

            SizeType symtabIndex = ElfLayout::NPos;
            SizeType strtabIndex = ElfLayout::NPos;
            SizeType relaIndex = ElfLayout::NPos;

            if (WithSymbols || WithRelocations)
            {
                SectionSpec strtabSection;
                strtabSection.NameIndex = NameStrtab;
                strtabSection.Type = 3;
                strtabSection.Offset = strtabOff;
                strtabSection.Size = StrtabLength;
                strtabSection.Align = 1;
                strtabIndex = specs.Count();
                specs.Add(strtabSection);

                SectionSpec symtabSection;
                symtabSection.NameIndex = NameSymtab;
                symtabSection.Type = 2; // SHT_SYMTAB
                symtabSection.Offset = symtabOff;
                symtabSection.Size = symtabLen;
                symtabSection.Align = 8;
                symtabSection.EntrySize = Is64 ? 24 : 16;
                symtabSection.Info = 1; // 第一个全局符号在索引 1
                symtabIndex = specs.Count();
                specs.Add(symtabSection);
            }
            if (WithRelocations)
            {
                SectionSpec relaSection;
                relaSection.NameIndex = NameRelaText;
                relaSection.Type = 4; // SHT_RELA
                relaSection.Offset = relaOff;
                relaSection.Size = relaLen;
                relaSection.Link = static_cast<UInt32>(symtabIndex);
                relaSection.Info = static_cast<UInt32>(textIndex);
                relaSection.Align = 8;
                relaSection.EntrySize = relaEntry;
                relaIndex = specs.Count();
                specs.Add(relaSection);
            }
            if (WithNoBits)
            {
                SectionSpec bssSection;
                bssSection.NameIndex = NameBss;
                bssSection.Type = 8; // SHT_NOBITS：文件里没有字节
                bssSection.Flags = 0x3; // SHF_WRITE | SHF_ALLOC
                bssSection.Address = 0x2000;
                bssSection.Offset = afterRelocations;
                bssSection.Size = 64;
                bssSection.Align = 16;
                specs.Add(bssSection);
            }
            if (symtabIndex != ElfLayout::NPos)
            {
                specs[symtabIndex].Link = static_cast<UInt32>(strtabIndex);
            }
            if (relaIndex != ElfLayout::NPos)
            {
                specs[relaIndex].Info = static_cast<UInt32>(textIndex);
            }

            const SizeType sectionCount = specs.Count();
            const SizeType stride =
                static_cast<SizeType>(NaturalHeaderSize() + SectionHeaderPad);
            const SizeType sectionTableOff = afterRelocations;
            const SizeType nameTableIndex = shstrIndex; // = 1

            // ---- 开缓冲并清零 ----
            buffer.Resize(sectionTableOff + sectionCount * stride);
            for (SizeType index = 0; index < buffer.Count(); ++index)
            {
                buffer[index] = 0;
            }

            // ---- 写内容块 ----
            PutRaw(buffer, shstrOff, ShstrData(), ShstrLength);
            PutRaw(buffer, strtabOff, StrtabData(), StrtabLength);
            // .text：nop; nop; ret; 其余填 0
            buffer[textOff] = 0x90;
            buffer[textOff + 1] = 0x90;
            buffer[textOff + 2] = 0xC3;

            if (symtabIndex != ElfLayout::NPos)
            {
                // 符号 0 全 0；符号 1 = first_symbol（全局函数，定义在 .text，大小 8）
                const SizeType base = symtabOff + (Is64 ? 24u : 16u);
                Put32(buffer, base, 1); // st_name = 1 → "first_symbol"
                if (Is64)
                {
                    // Elf64_Sym: name(4) info(1) other(1) shndx(2) value(8) size(8)
                    buffer[base + 4] = 0x12; // STB_GLOBAL | STT_FUNC
                    buffer[base + 5] = 0x00;
                    Put16(buffer, base + 6, static_cast<UInt32>(textIndex));
                    Put64(buffer, base + 8, 0);
                    Put64(buffer, base + 16, textLen);
                }
                else
                {
                    // Elf32_Sym: name(4) value(4) size(4) info(1) other(1) shndx(2)
                    Put32(buffer, base + 4, 0);
                    Put32(buffer, base + 8, static_cast<UInt32>(textLen));
                    buffer[base + 12] = 0x12;
                    buffer[base + 13] = 0x00;
                    Put16(buffer, base + 14, static_cast<UInt32>(textIndex));
                }
            }
            if (relaIndex != ElfLayout::NPos)
            {
                for (SizeType step = 0; step < 2; ++step)
                {
                    const SizeType base = relaOff + step * relaEntry;
                    if (Is64)
                    {
                        // Elf64_Rela: offset(8) info(8) addend(8)
                        Put64(buffer, base, step * 4);
                        const UInt64 info = (1ull << 32) | 1ull; // sym = 1, type = 1
                        Put64(buffer, base + 8, info);
                        Put64(buffer, base + 16, static_cast<UInt64>(8 + step));
                    }
                    else
                    {
                        // Elf32_Rela: offset(4) info(4) addend(4)
                        Put32(buffer, base, static_cast<UInt32>(step * 4));
                        const UInt32 info = (1u << 8) | 1u; // sym = 1, type = 1
                        Put32(buffer, base + 4, info);
                        Put32(buffer, base + 8, static_cast<UInt32>(8 + step));
                    }
                }
            }

            // ---- 写 ELF 头 ----
            buffer[0] = 0x7F;
            buffer[1] = static_cast<Byte>('E');
            buffer[2] = static_cast<Byte>('L');
            buffer[3] = static_cast<Byte>('F');
            buffer[4] = static_cast<Byte>(Is64 ? 2 : 1); // EI_CLASS
            buffer[5] = 1; // EI_DATA：小端
            buffer[6] = 1; // EI_VERSION
            Put16(buffer, 16, 1); // e_type = ET_REL
            Put16(buffer, 18, static_cast<UInt32>(Is64 ? 62 : 3)); // e_machine
            Put32(buffer, 20, 1); // e_version
            const UInt32 declaredCount =
                UseExtendedCount ? 0u : static_cast<UInt32>(sectionCount);
            const UInt32 declaredNameIndex =
                UseExtendedNameIndex ? 0xFFFFu : static_cast<UInt32>(nameTableIndex);
            if (Is64)
            {
                Put64(buffer, 24, 0); // e_entry
                Put64(buffer, 32, 0); // e_phoff
                Put64(buffer, 40, sectionTableOff); // e_shoff
                Put32(buffer, 48, 0); // e_flags
                Put16(buffer, 52, 64); // e_ehsize
                Put16(buffer, 54, 0); // e_phentsize
                Put16(buffer, 56, 0); // e_phnum
                Put16(buffer, 58, static_cast<UInt32>(stride)); // e_shentsize
                Put16(buffer, 60, declaredCount); // e_shnum
                Put16(buffer, 62, declaredNameIndex); // e_shstrndx
            }
            else
            {
                Put32(buffer, 24, 0); // e_entry
                Put32(buffer, 28, 0); // e_phoff
                Put32(buffer, 32, static_cast<UInt32>(sectionTableOff)); // e_shoff
                Put32(buffer, 36, 0); // e_flags
                Put16(buffer, 40, 52); // e_ehsize
                Put16(buffer, 42, 0); // e_phentsize
                Put16(buffer, 44, 0); // e_phnum
                Put16(buffer, 46, static_cast<UInt32>(stride)); // e_shentsize
                Put16(buffer, 48, declaredCount); // e_shnum
                Put16(buffer, 50, declaredNameIndex); // e_shstrndx
            }

            // ---- 写节头表 ----
            for (SizeType index = 0; index < sectionCount; ++index)
            {
                const SectionSpec& spec = specs[index];
                const SizeType base = sectionTableOff + index * stride;
                Put32(buffer, base, spec.NameIndex);
                Put32(buffer, base + 4, spec.Type);
                if (Is64)
                {
                    // Elf64_Shdr: name type flags addr offset size link info addralign entsize
                    Put64(buffer, base + 8, spec.Flags);
                    Put64(buffer, base + 16, spec.Address);
                    Put64(buffer, base + 24, spec.Offset);
                    Put64(buffer, base + 32, spec.Size);
                    Put32(buffer, base + 40, spec.Link);
                    Put32(buffer, base + 44, spec.Info);
                    Put64(buffer, base + 48, spec.Align);
                    Put64(buffer, base + 56, spec.EntrySize);
                }
                else
                {
                    // Elf32_Shdr: name type flags addr offset size link info addralign entsize
                    Put32(buffer, base + 8, static_cast<UInt32>(spec.Flags));
                    Put32(buffer, base + 12, static_cast<UInt32>(spec.Address));
                    Put32(buffer, base + 16, static_cast<UInt32>(spec.Offset));
                    Put32(buffer, base + 20, static_cast<UInt32>(spec.Size));
                    Put32(buffer, base + 24, spec.Link);
                    Put32(buffer, base + 28, spec.Info);
                    Put32(buffer, base + 32, static_cast<UInt32>(spec.Align));
                    Put32(buffer, base + 36, static_cast<UInt32>(spec.EntrySize));
                }
                // 填充字节写成 0xA5：按自然大小步进时会被当成下一节的字段读出来
                for (SizeType pad = 0; pad < static_cast<SizeType>(SectionHeaderPad); ++pad)
                {
                    buffer[base + static_cast<SizeType>(NaturalHeaderSize()) + pad] =
                        static_cast<Byte>(0xA5);
                }
            }

            // ---- 扩展编号：真实节数 / 节名表下标放进 section[0] ----
            if (UseExtendedCount)
            {
                if (Is64)
                {
                    Put64(buffer, sectionTableOff + 32, sectionCount);
                }
                else
                {
                    Put32(buffer, sectionTableOff + 20, static_cast<UInt32>(sectionCount));
                }
            }
            if (UseExtendedNameIndex)
            {
                if (Is64)
                {
                    Put32(buffer, sectionTableOff + 40, static_cast<UInt32>(nameTableIndex));
                }
                else
                {
                    Put32(buffer, sectionTableOff + 24, static_cast<UInt32>(nameTableIndex));
                }
            }
            return buffer;
        }
    };

    /// <summary>把映像包成只读 Span。</summary>
    inline Collections::Span<const Byte> AsSpan(const List<Byte>& buffer)
    {
        return Collections::Span<const Byte>(buffer.Data(), buffer.Count());
    }

    // ------------------------------------------------------------------
    //  基本布局
    // ------------------------------------------------------------------

    inline void TestMinimalLayout64()
    {
        const Synthetic shape;
        const List<Byte> image = shape.Build();

        ElfLayoutResult layout;
        CHECK(ElfLayout::Parse(AsSpan(image), layout));
        CHECK(layout.Valid);
        CHECK(layout.Is64Bit);
        CHECK(layout.Machine == 62);
        CHECK(layout.FileType == 1);
        CHECK(layout.Entry == 0);
        CHECK(layout.Sections.Count() == 3);

        CHECK(layout.Sections[0].Name.IsEmpty());
        CHECK(layout.Sections[0].Type == ElfSectionType::Null);
        CHECK(layout.Sections[0].HasFileData());

        CHECK(layout.Sections[1].Name == String(".shstrtab"));
        CHECK(layout.Sections[1].Type == ElfSectionType::StringTable);
        CHECK(!layout.Sections[1].IsExecutable());
        CHECK(!layout.Sections[1].IsAllocated());

        CHECK(layout.Sections[2].Name == String(".text"));
        CHECK(layout.Sections[2].Type == ElfSectionType::ProgBits);
        CHECK(layout.Sections[2].IsExecutable());
        CHECK(layout.Sections[2].IsAllocated());
        CHECK(!layout.Sections[2].IsWritable());
        CHECK(layout.Sections[2].Address == 0x1000);
        CHECK(layout.Sections[2].Size == 8);

        CHECK(ElfLayout::FindSection(layout, String(".text")) == 2);
        CHECK(ElfLayout::FindSection(layout, String(".shstrtab")) == 1);
        CHECK(ElfLayout::FindSection(layout, String(".missing")) == ElfLayout::NPos);
        CHECK(ElfLayout::FirstExecutableSection(layout) == 2);
    }

    inline void TestMinimalLayout32()
    {
        Synthetic shape;
        shape.Is64 = false;
        const List<Byte> image = shape.Build();

        ElfLayoutResult layout;
        CHECK(ElfLayout::Parse(AsSpan(image), layout));
        CHECK(!layout.Is64Bit);
        CHECK(layout.Machine == 3);
        CHECK(layout.Sections.Count() == 3);
        CHECK(layout.Sections[2].Name == String(".text"));
        CHECK(layout.Sections[2].Size == 8);
        CHECK(layout.Sections[2].Address == 0x1000);
        CHECK(ElfLayout::FirstExecutableSection(layout) == 2);
    }

    // 缺陷回归 1：e_shnum == 0 时必须读 section[0].sh_size（ELF 扩展编号），
    // 不能当成「节头表为空」直接判死。
    inline void TestExtendedSectionCount()
    {
        for (int wide = 0; wide < 2; ++wide)
        {
            Synthetic shape;
            shape.Is64 = (wide == 0);
            shape.UseExtendedCount = true;
            const List<Byte> image = shape.Build();

            ElfLayoutResult layout;
            CHECK(ElfLayout::Parse(AsSpan(image), layout));
            CHECK(layout.Valid);
            CHECK(layout.Sections.Count() == 3);
            CHECK(layout.Sections[1].Name == String(".shstrtab"));
            CHECK(layout.Sections[2].Name == String(".text"));
            CHECK(layout.Sections[2].Size == 8);
        }
    }

    // 缺陷回归 2：e_shstrndx == SHN_XINDEX(0xFFFF) 时必须读 section[0].sh_link。
    inline void TestExtendedNameIndex()
    {
        for (int wide = 0; wide < 2; ++wide)
        {
            Synthetic shape;
            shape.Is64 = (wide == 0);
            shape.UseExtendedNameIndex = true;
            const List<Byte> image = shape.Build();

            ElfLayoutResult layout;
            CHECK(ElfLayout::Parse(AsSpan(image), layout));
            CHECK(layout.Valid);
            // 名字没解出来会是空串，这里必须是真名字
            CHECK(layout.Sections[1].Name == String(".shstrtab"));
            CHECK(layout.Sections[2].Name == String(".text"));
        }
    }

    // 缺陷回归 3：e_shentsize 大于自然大小时步长必须用它。
    // 填充是 0xA5；按自然大小步进会把 Name/RawType 读成 0xA5A5A5A5。
    inline void TestSectionHeaderPadding()
    {
        for (int wide = 0; wide < 2; ++wide)
        {
            Synthetic shape;
            shape.Is64 = (wide == 0);
            shape.SectionHeaderPad = 16;
            const List<Byte> image = shape.Build();

            ElfLayoutResult layout;
            CHECK(ElfLayout::Parse(AsSpan(image), layout));
            CHECK(layout.Valid);
            CHECK(layout.Sections.Count() == 3);
            CHECK(layout.Sections[1].Name == String(".shstrtab"));
            CHECK(layout.Sections[1].RawType == 3);
            CHECK(layout.Sections[2].Name == String(".text"));
            CHECK(layout.Sections[2].RawType == 1);
            CHECK(layout.Sections[2].Flags == 0x6);
            CHECK(layout.Sections[2].EntrySize == 0);
            CHECK(layout.Sections[2].Size == 8);
        }
    }

    // 组合变体：扩展编号 + 节头填充同时出现
    inline void TestExtendedAndPadded()
    {
        Synthetic shape;
        shape.SectionHeaderPad = 8;
        shape.UseExtendedCount = true;
        shape.UseExtendedNameIndex = true;
        const List<Byte> image = shape.Build();

        ElfLayoutResult layout;
        CHECK(ElfLayout::Parse(AsSpan(image), layout));
        CHECK(layout.Sections.Count() == 3);
        CHECK(layout.Sections[1].Name == String(".shstrtab"));
        CHECK(layout.Sections[2].Name == String(".text"));
        CHECK(ElfLayout::FirstExecutableSection(layout) == 2);
    }

    // 缺陷回归 4：NPos 必须能被查找函数的返回值匹配。
    inline void TestNoPositionSentinel()
    {
        CHECK(ElfLayout::NPos == static_cast<SizeType>(-1));

        const Synthetic shape;
        const List<Byte> image = shape.Build();
        ElfLayoutResult layout;
        CHECK(ElfLayout::Parse(AsSpan(image), layout));
        CHECK(ElfLayout::FindSection(layout, String("nope")) == ElfLayout::NPos);
        CHECK(ElfLayout::FindSection(layout, String(".text")) != ElfLayout::NPos);

        ElfLayoutResult empty;
        CHECK(ElfLayout::FindSection(empty, String(".text")) == ElfLayout::NPos);
        CHECK(ElfLayout::FirstExecutableSection(empty) == ElfLayout::NPos);
    }

    // ------------------------------------------------------------------
    //  符号表：32/64 位字段顺序不同，读错会把 size 与 info 对调
    // ------------------------------------------------------------------

    inline void TestSymbols64()
    {
        Synthetic shape;
        shape.WithSymbols = true;
        const List<Byte> image = shape.Build();

        ElfLayoutResult layout;
        CHECK(ElfLayout::Parse(AsSpan(image), layout));
        List<ElfSymbol> symbols;
        CHECK(ElfLayout::ReadSymbols(AsSpan(image), layout, symbols));
        CHECK(symbols.Count() == 2);

        CHECK(symbols[0].Name.IsEmpty());
        CHECK(symbols[0].IsUndefined());
        CHECK(symbols[0].Binding == ElfSymbolBinding::Local);

        CHECK(symbols[1].Name == String("first_symbol"));
        CHECK(symbols[1].Binding == ElfSymbolBinding::Global);
        CHECK(symbols[1].Type == ElfSymbolType::Function);
        CHECK(symbols[1].IsFunction());
        CHECK(symbols[1].IsExported());
        CHECK(!symbols[1].IsUndefined());
        CHECK(symbols[1].Value == 0);
        // 关键：大小必须是 8。把 32 位字段序套到 64 位上会把 size 读错。
        CHECK(symbols[1].Size == 8);
        CHECK(symbols[1].SectionIndex == 2);
        CHECK(symbols[1].Visibility == 0);

        List<ElfSymbol> exports;
        CHECK(ElfLayout::CollectExports(symbols, exports));
        CHECK(exports.Count() == 1);
        CHECK(exports[0].Name == String("first_symbol"));
    }

    inline void TestSymbols32()
    {
        Synthetic shape;
        shape.Is64 = false;
        shape.WithSymbols = true;
        const List<Byte> image = shape.Build();

        ElfLayoutResult layout;
        CHECK(ElfLayout::Parse(AsSpan(image), layout));
        List<ElfSymbol> symbols;
        CHECK(ElfLayout::ReadSymbols(AsSpan(image), layout, symbols));
        CHECK(symbols.Count() == 2);
        CHECK(symbols[1].Name == String("first_symbol"));
        // Elf32_Sym：value 在前、size 在后，info 在 +12
        CHECK(symbols[1].Value == 0);
        CHECK(symbols[1].Size == 8);
        CHECK(symbols[1].Binding == ElfSymbolBinding::Global);
        CHECK(symbols[1].Type == ElfSymbolType::Function);
        CHECK(symbols[1].SectionIndex == 2);
    }

    // 未定义 / 局部 / 文件 / 节 符号都不能进导出列表
    inline void TestExportExclusions()
    {
        List<ElfSymbol> symbols;

        ElfSymbol defined;
        defined.Name = String("defined_fn");
        defined.Binding = ElfSymbolBinding::Global;
        defined.Type = ElfSymbolType::Function;
        defined.SectionIndex = 2;
        symbols.Add(defined);

        ElfSymbol undefined;
        undefined.Name = String("printf");
        undefined.Binding = ElfSymbolBinding::Global;
        undefined.Type = ElfSymbolType::NoType;
        undefined.SectionIndex = 0; // SHN_UNDEF
        symbols.Add(undefined);

        ElfSymbol localSymbol;
        localSymbol.Name = String("local_fn");
        localSymbol.Binding = ElfSymbolBinding::Local;
        localSymbol.Type = ElfSymbolType::Function;
        localSymbol.SectionIndex = 2;
        symbols.Add(localSymbol);

        ElfSymbol fileSymbol;
        fileSymbol.Name = String("source.c");
        fileSymbol.Binding = ElfSymbolBinding::Global;
        fileSymbol.Type = ElfSymbolType::File;
        fileSymbol.SectionIndex = 0xFFF1; // SHN_ABS
        symbols.Add(fileSymbol);

        ElfSymbol weak;
        weak.Name = String("weak_fn");
        weak.Binding = ElfSymbolBinding::Weak;
        weak.Type = ElfSymbolType::Function;
        weak.SectionIndex = 2;
        symbols.Add(weak);

        ElfSymbol sectionSymbol;
        sectionSymbol.Name = String(".text");
        sectionSymbol.Binding = ElfSymbolBinding::Global;
        sectionSymbol.Type = ElfSymbolType::Section;
        sectionSymbol.SectionIndex = 2;
        symbols.Add(sectionSymbol);

        List<ElfSymbol> exports;
        CHECK(ElfLayout::CollectExports(symbols, exports));
        CHECK(exports.Count() == 2);
        CHECK(exports[0].Name == String("defined_fn"));
        CHECK(exports[1].Name == String("weak_fn"));

        List<ElfSymbol> none;
        List<ElfSymbol> noExports;
        CHECK(!ElfLayout::CollectExports(none, noExports));
        CHECK(noExports.IsEmpty());
    }

    // ------------------------------------------------------------------
    //  重定位：64 位 r_info 拆 >>32 / 32 位拆 >>8
    // ------------------------------------------------------------------

    inline void TestRelocations64()
    {
        Synthetic shape;
        shape.WithRelocations = true;
        const List<Byte> image = shape.Build();

        ElfLayoutResult layout;
        CHECK(ElfLayout::Parse(AsSpan(image), layout));
        List<ElfRelocation> relocations;
        CHECK(ElfLayout::ReadRelocations(AsSpan(image), layout, relocations));
        CHECK(relocations.Count() == 2);

        CHECK(relocations[0].Offset == 0);
        CHECK(relocations[0].SymbolIndex == 1);
        CHECK(relocations[0].Type == 1);
        CHECK(relocations[0].Addend == 8);
        CHECK(relocations[0].HasExplicitAddend);

        CHECK(relocations[1].Offset == 4);
        CHECK(relocations[1].SymbolIndex == 1);
        CHECK(relocations[1].Type == 1);
        CHECK(relocations[1].Addend == 9);
        CHECK(relocations[1].HasExplicitAddend);
    }

    inline void TestRelocations32()
    {
        Synthetic shape;
        shape.Is64 = false;
        shape.WithRelocations = true;
        const List<Byte> image = shape.Build();

        ElfLayoutResult layout;
        CHECK(ElfLayout::Parse(AsSpan(image), layout));
        List<ElfRelocation> relocations;
        CHECK(ElfLayout::ReadRelocations(AsSpan(image), layout, relocations));
        CHECK(relocations.Count() == 2);
        // 32 位拆法：符号下标 = info >> 8。误用 64 位拆法（>>32）会得到 0。
        CHECK(relocations[0].SymbolIndex == 1);
        CHECK(relocations[0].Type == 1);
        CHECK(relocations[0].Addend == 8);
        CHECK(relocations[1].Offset == 4);
        CHECK(relocations[1].SymbolIndex == 1);
        CHECK(relocations[1].Addend == 9);
    }

    // 缺陷回归 5：重定位节 sh_entsize 带填充时步长必须按它走。
    // 填充是 0xA5；按自然大小步进会读出 SymbolIndex = 0xA5A5A5A5。
    inline void TestRelocationEntryPadding()
    {
        for (int wide = 0; wide < 2; ++wide)
        {
            Synthetic shape;
            shape.Is64 = (wide == 0);
            shape.WithRelocations = true;
            shape.RelocationPad = 8;
            const List<Byte> image = shape.Build();

            ElfLayoutResult layout;
            CHECK(ElfLayout::Parse(AsSpan(image), layout));
            List<ElfRelocation> relocations;
            CHECK(ElfLayout::ReadRelocations(AsSpan(image), layout, relocations));
            CHECK(relocations.Count() == 2);
            CHECK(relocations[0].SymbolIndex == 1);
            CHECK(relocations[0].Type == 1);
            CHECK(relocations[0].Addend == 8);
            CHECK(relocations[1].Offset == 4);
            CHECK(relocations[1].SymbolIndex == 1);
            CHECK(relocations[1].Addend == 9);
        }
    }

    // ------------------------------------------------------------------
    //  NOBITS：文件里没有字节
    // ------------------------------------------------------------------

    inline void TestNoBitsSection()
    {
        Synthetic shape;
        shape.WithNoBits = true;
        const List<Byte> image = shape.Build();

        ElfLayoutResult layout;
        CHECK(ElfLayout::Parse(AsSpan(image), layout));
        const SizeType index = ElfLayout::FindSection(layout, String(".bss"));
        CHECK(index != ElfLayout::NPos);
        CHECK(layout.Sections[index].Type == ElfSectionType::NoBits);
        CHECK(layout.Sections[index].RawType == 8);
        CHECK(!layout.Sections[index].HasFileData()); // 文件里不占字节
        CHECK(layout.Sections[index].IsAllocated());
        CHECK(layout.Sections[index].IsWritable());
        CHECK(!layout.Sections[index].IsExecutable());
        CHECK(layout.Sections[index].Size == 64);
        // .bss 不能成为「第一个可执行节」
        CHECK(ElfLayout::FirstExecutableSection(layout) == 2);
    }

    // ------------------------------------------------------------------
    //  拒绝畸形输入
    // ------------------------------------------------------------------

    inline void TestRejection()
    {
        ElfLayoutResult layout;

        {
            // 空映像
            const List<Byte> empty;
            CHECK(!ElfLayout::Parse(Collections::Span<const Byte>(empty.Data(),
                                                                 static_cast<SizeType>(0)),
                                    layout));
            CHECK(!layout.Valid);
        }
        {
            // 没有魔数
            List<Byte> image;
            image.Resize(80);
            image[0] = static_cast<Byte>('X');
            CHECK(!ElfLayout::Parse(AsSpan(image), layout));
        }
        {
            // EI_CLASS 非法（0 / 3）
            for (UInt32 elfClass : {0u, 3u})
            {
                List<Byte> image;
                image.Resize(80);
                image[0] = 0x7F;
                image[1] = static_cast<Byte>('E');
                image[2] = static_cast<Byte>('L');
                image[3] = static_cast<Byte>('F');
                image[4] = static_cast<Byte>(elfClass);
                image[5] = 1;
                CHECK(!ElfLayout::Parse(AsSpan(image), layout));
            }
        }
        {
            // 大端必须被拒绝：不能按小端读出一堆「看起来合法」的字段
            Synthetic shape;
            List<Byte> image = shape.Build();
            image[5] = 2;
            CHECK(!ElfLayout::Parse(AsSpan(image), layout));
        }
        {
            // e_shoff 指向文件外
            Synthetic shape;
            List<Byte> image = shape.Build();
            Put64(image, 40, 0x7FFFFFF0ull);
            CHECK(!ElfLayout::Parse(AsSpan(image), layout));
        }
        {
            // e_shoff == 0：按规范是「没有节头表」
            Synthetic shape;
            List<Byte> image = shape.Build();
            Put64(image, 40, 0);
            CHECK(!ElfLayout::Parse(AsSpan(image), layout));
        }
        {
            // 节数被改成极大值：必须被范围检查挡下
            Synthetic shape;
            List<Byte> image = shape.Build();
            Put16(image, 60, 0xFFF0);
            CHECK(!ElfLayout::Parse(AsSpan(image), layout));
        }
        {
            // 截断：只留 ELF 头，节头表被切掉
            Synthetic shape;
            List<Byte> image = shape.Build();
            List<Byte> cut;
            for (SizeType index = 0; index < 64; ++index)
            {
                cut.Add(image[index]);
            }
            CHECK(!ElfLayout::Parse(AsSpan(cut), layout));
        }
        {
            // 未解析的布局上，所有下游接口都必须安全返回
            ElfLayoutResult invalid;
            const List<Byte> empty;
            List<ElfSymbol> symbols;
            CHECK(!ElfLayout::ReadSymbols(Collections::Span<const Byte>(empty.Data(),
                                                                       static_cast<SizeType>(0)),
                                          invalid, symbols));
            List<ElfRelocation> relocations;
            CHECK(!ElfLayout::ReadRelocations(Collections::Span<const Byte>(
                                                  empty.Data(), static_cast<SizeType>(0)),
                                              invalid, relocations));
            List<ElfSymbol> exports;
            CHECK(!ElfLayout::CollectExports(symbols, exports));
            CHECK(ElfLayout::FirstExecutableSection(invalid) == ElfLayout::NPos);
            CHECK(invalid.Error.IsEmpty());
        }
    }

    // 没有符号表 / 重定位表的文件：必须返回 false，而不是「空成功」
    inline void TestNoSymbolTable()
    {
        const Synthetic shape;
        const List<Byte> image = shape.Build();
        ElfLayoutResult layout;
        CHECK(ElfLayout::Parse(AsSpan(image), layout));
        List<ElfSymbol> symbols;
        CHECK(!ElfLayout::ReadSymbols(AsSpan(image), layout, symbols));
        CHECK(symbols.IsEmpty());

        List<ElfRelocation> relocations;
        CHECK(!ElfLayout::ReadRelocations(AsSpan(image), layout, relocations));
        CHECK(relocations.IsEmpty());
    }

    // 重复调用必须清空输出，不能把上一次的结果接着往下堆
    inline void TestRepeatedCalls()
    {
        Synthetic shape;
        shape.WithSymbols = true;
        shape.WithRelocations = true;
        const List<Byte> image = shape.Build();

        ElfLayoutResult layout;
        CHECK(ElfLayout::Parse(AsSpan(image), layout));
        // null + shstrtab + text + strtab + symtab + rela.text
        CHECK(layout.Sections.Count() == 6);

        List<ElfSymbol> symbols;
        CHECK(ElfLayout::ReadSymbols(AsSpan(image), layout, symbols));
        const SizeType firstCount = symbols.Count();
        CHECK(firstCount == 2);
        CHECK(ElfLayout::ReadSymbols(AsSpan(image), layout, symbols));
        CHECK(symbols.Count() == firstCount);

        List<ElfRelocation> relocations;
        CHECK(ElfLayout::ReadRelocations(AsSpan(image), layout, relocations));
        const SizeType firstRelocations = relocations.Count();
        CHECK(firstRelocations == 2);
        CHECK(ElfLayout::ReadRelocations(AsSpan(image), layout, relocations));
        CHECK(relocations.Count() == firstRelocations);

        // Parse 也要能复用同一个结果对象
        CHECK(ElfLayout::Parse(AsSpan(image), layout));
        CHECK(layout.Sections.Count() == 6);
        CHECK(layout.Sections[1].Name == String(".shstrtab"));
        CHECK(layout.Sections[4].Name == String(".symtab"));
        CHECK(layout.Sections[4].Link == 3); // 指向 .strtab
        CHECK(layout.Sections[5].Name == String(".rela.text"));
        CHECK(layout.Sections[5].Link == 4); // 指向 .symtab
        CHECK(layout.Sections[5].EntrySize == 24);
    }
} // namespace Round128Detail

inline void TestRound128()
{
    Round128Detail::TestMinimalLayout64();
    Round128Detail::TestMinimalLayout32();
    Round128Detail::TestExtendedSectionCount();
    Round128Detail::TestExtendedNameIndex();
    Round128Detail::TestSectionHeaderPadding();
    Round128Detail::TestExtendedAndPadded();
    Round128Detail::TestNoPositionSentinel();
    Round128Detail::TestSymbols64();
    Round128Detail::TestSymbols32();
    Round128Detail::TestExportExclusions();
    Round128Detail::TestRelocations64();
    Round128Detail::TestRelocations32();
    Round128Detail::TestRelocationEntryPadding();
    Round128Detail::TestNoBitsSection();
    Round128Detail::TestRejection();
    Round128Detail::TestNoSymbolTable();
    Round128Detail::TestRepeatedCalls();
}
