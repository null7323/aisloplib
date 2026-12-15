// ============================================================================
//  第 126 轮：反向工程工具集（字节签名扫描 + PE 布局解析）
//  断言的真值来自测试内**手工构造**的合成数据，不依赖库内的任何中间量。
// ============================================================================
#include "../ASL/ReverseEngineering/ReverseEngineering.h"

namespace Round126Detail
{
    using ReverseEngineering::BytePatternScanner;
    using ReverseEngineering::CompiledPattern;
    using ReverseEngineering::PatternMatch;
    using ReverseEngineering::PatternParseResult;
    using ReverseEngineering::PeExport;
    using ReverseEngineering::PeImport;
    using ReverseEngineering::PeLayout;
    using ReverseEngineering::PeLayoutResult;

    template <typename TValue>
    using List = Collections::List<TValue>;

    // ------------------------------------------------------------------
    //  字节模式
    // ------------------------------------------------------------------

    /// <summary>把「值 + 掩码」构造成模式（测试自用，不走库的解析）。</summary>
    inline bool CompileRaw(const List<Byte>& values, const List<Byte>& mask,
                           CompiledPattern& pattern)
    {
        return BytePatternScanner::TryCompileMasked(values, mask, pattern);
    }

    inline void TestSignatureParsing()
    {
        // 同一含义的五种写法必须解析出完全相同的模式
        const char* spellings[] = {
            "48 8B ?? ??",
            "488B????",
            "48 8b ? ?",
            "  48   8B   ??   ??  ",
            "48\t8B\t??\t??",
        };
        for (const char* signature : spellings)
        {
            PatternParseResult parsed;
            CHECK(BytePatternScanner::TryParse(StringView(signature), parsed));
            CHECK(parsed.Valid);
            CHECK(parsed.Pattern.Length == 4);
            CHECK(parsed.Pattern.Values.Count() == 4);
            CHECK(parsed.Pattern.Values[0] == 0x48);
            CHECK(parsed.Pattern.Values[1] == 0x8B);
            CHECK(parsed.Pattern.Mask[2] == 0);
            CHECK(parsed.Pattern.Mask[3] == 0);
            // 锚点必须是第一个确定字节
            CHECK(parsed.Pattern.AnchorIndex == 0);
            CHECK(parsed.Pattern.AnchorValue == 0x48);
        }
        // 紧凑写法的通配符必须成对：单个 '?' 应被拒绝而不是当一个字节
        {
            PatternParseResult parsed;
            CHECK(!BytePatternScanner::TryParse(StringView("48?"), parsed));
            CHECK(!parsed.Valid);
        }
        // 非法输入必须被拒绝
        const char* bad[] = {
            "",
            "48 8B 0x05",
            "4G",
            "488",
            "48 ?8",
            "48 8B ??ZZ",
        };
        for (const char* signature : bad)
        {
            PatternParseResult parsed;
            CHECK(!BytePatternScanner::TryParse(StringView(signature), parsed));
            CHECK(!parsed.Valid);
        }
    }

    inline void TestScanning()
    {
        // 重叠命中必须全部报出
        List<Byte> haystack;
        haystack.Add(0xAA);
        haystack.Add(0xAA);
        haystack.Add(0xAA);
        haystack.Add(0xBB);
        haystack.Add(0xAA);
        haystack.Add(0xAA);
        List<Byte> patternBytes;
        patternBytes.Add(0xAA);
        patternBytes.Add(0xAA);
        List<Byte> patternMask;
        patternMask.Add(0xFF);
        patternMask.Add(0xFF);
        CompiledPattern pattern;
        CHECK(CompileRaw(patternBytes, patternMask, pattern));
        List<SizeType> matches;
        const Collections::Span<const Byte> view(haystack.Data(), haystack.Count());
        CHECK(BytePatternScanner::ScanAll(view, pattern, matches));
        CHECK(matches.Count() == 3);
        CHECK(matches[0] == 0);
        CHECK(matches[1] == 1);
        CHECK(matches[2] == 4);
        CHECK(BytePatternScanner::FindFirst(view, pattern) == 0);

        // 半字节掩码必须被真正支持（0xF0 只比高 4 位）
        {
            List<Byte> values;
            List<Byte> mask;
            values.Add(0x40);
            mask.Add(0xF0);
            CompiledPattern nibble;
            CHECK(CompileRaw(values, mask, nibble));
            List<Byte> data;
            data.Add(0x30);
            data.Add(0x4A);
            data.Add(0x4F);
            data.Add(0x50);
            List<SizeType> hits;
            const Collections::Span<const Byte> nibbleView(data.Data(), data.Count());
            CHECK(BytePatternScanner::ScanAll(nibbleView, nibble, hits));
            CHECK(hits.Count() == 2);
            CHECK(hits[0] == 1);
            CHECK(hits[1] == 2);
        }
        // 全通配模式没有锚点，但在每个合法位置都命中
        {
            List<Byte> values;
            List<Byte> mask;
            values.Add(0);
            values.Add(0);
            mask.Add(0);
            mask.Add(0);
            CompiledPattern wild;
            CHECK(CompileRaw(values, mask, wild));
            CHECK(!wild.HasAnchor());
            List<SizeType> hits;
            CHECK(BytePatternScanner::ScanAll(view, wild, hits));
            CHECK(hits.Count() + 2 == haystack.Count() + 1);
        }
        // 多模式扫描的结果必须等于逐个单模式扫描的并集，并保持排序
        {
            List<CompiledPattern> patterns;
            for (SizeType slot = 0; slot < 2; ++slot)
            {
                List<Byte> values;
                List<Byte> mask;
                values.Add(slot == 0 ? 0xAA : 0xBB);
                mask.Add(0xFF);
                CompiledPattern item;
                CHECK(CompileRaw(values, mask, item));
                patterns.Add(item);
            }
            List<PatternMatch> multi;
            CHECK(BytePatternScanner::ScanMultiple(view, patterns, multi));
            // 两个模式都是**单字节**，所以在 `AA AA AA BB AA AA` 上：
            //   0xAA 命中 0,1,2,4,5（5 次），0xBB 命中 3（1 次），共 6 次。
            // 这里必须逐个单模式独立枚举，而不是凭直觉写「AA 在 0,1,4」——
            // 那是双字节模式的答案，写错期望值会让测试本身成为假阳性的来源。
            CHECK(multi.Count() == 6);
            const SizeType expectedOffsets[] = {0, 1, 2, 3, 4, 5};
            const SizeType expectedPatterns[] = {0, 0, 0, 1, 0, 0};
            for (SizeType index = 0; index < 6; ++index)
            {
                CHECK(multi[index].Offset == expectedOffsets[index]);
                CHECK(multi[index].PatternIndex == expectedPatterns[index]);
            }
            for (SizeType index = 1; index < multi.Count(); ++index)
            {
                CHECK(multi[index - 1].Offset <= multi[index].Offset);
            }
        }
    }

    // ------------------------------------------------------------------
    //  PE 布局：在内存里手工拼一个最小可解析的 PE32 映像
    // ------------------------------------------------------------------

    /// <summary>写小端 16 位。</summary>
    inline void Put16(List<Byte>& image, SizeType offset, UInt16 value)
    {
        image[offset] = static_cast<Byte>(value & 0xFF);
        image[offset + 1] = static_cast<Byte>((value >> 8) & 0xFF);
    }

    /// <summary>写小端 32 位。</summary>
    inline void Put32(List<Byte>& image, SizeType offset, UInt32 value)
    {
        image[offset] = static_cast<Byte>(value & 0xFF);
        image[offset + 1] = static_cast<Byte>((value >> 8) & 0xFF);
        image[offset + 2] = static_cast<Byte>((value >> 16) & 0xFF);
        image[offset + 3] = static_cast<Byte>((value >> 24) & 0xFF);
    }

    inline void PutName(List<Byte>& image, SizeType offset, const char* text, SizeType count)
    {
        for (SizeType index = 0; index < count; ++index)
        {
            image[offset + index] = static_cast<Byte>(text[index]);
        }
    }

    /// <summary>
    /// 构造一个 PE32 映像：
    ///   .text  RVA 0x1000 / vsize 0x200 / raw 0x200，可执行
    ///   .data  RVA 0x2000 / vsize 0x100 / raw 0x000（纯虚拟，测越界）
    /// </summary>
    inline List<Byte> BuildMinimalPe()
    {
        List<Byte> image;
        image.Resize(0x600);
        // DOS 头
        image[0] = 'M';
        image[1] = 'Z';
        Put32(image, 0x3C, 0x80);
        // NT 头
        image[0x80] = 'P';
        image[0x81] = 'E';
        image[0x82] = 0;
        image[0x83] = 0;
        Put16(image, 0x84, 0x014C);      // Machine = i386
        Put16(image, 0x86, 2);           // NumberOfSections
        Put16(image, 0x94, 0xE0);        // SizeOfOptionalHeader
        // 可选头
        Put16(image, 0x98, 0x010B);      // PE32
        Put32(image, 0x98 + 28, 0x00400000); // ImageBase
        // 节表（0x98 + 0xE0 = 0x178）
        const SizeType sectionTable = 0x98 + 0xE0;
        PutName(image, sectionTable, ".text", 5);
        Put32(image, sectionTable + 8, 0x200);
        Put32(image, sectionTable + 12, 0x1000);
        Put32(image, sectionTable + 16, 0x200);
        Put32(image, sectionTable + 20, 0x200);
        Put32(image, sectionTable + 36, 0x60000020);
        PutName(image, sectionTable + 40, ".data", 5);
        Put32(image, sectionTable + 48, 0x100);
        Put32(image, sectionTable + 52, 0x2000);
        Put32(image, sectionTable + 56, 0);
        Put32(image, sectionTable + 60, 0);
        Put32(image, sectionTable + 76, 0xC0000040);
        // 代码内容
        for (SizeType index = 0; index < 0x200; ++index)
        {
            image[0x200 + index] = static_cast<Byte>(index & 0xFF);
        }
        return image;
    }

    inline void TestPeLayout()
    {
        const List<Byte> image = BuildMinimalPe();
        const Collections::Span<const Byte> view(image.Data(), image.Count());
        PeLayoutResult layout;
        CHECK(PeLayout::Parse(view, layout));
        CHECK(layout.Valid);
        CHECK(!layout.Is64Bit);
        CHECK(layout.ImageBase == 0x00400000);
        CHECK(layout.Sections.Count() == 2);

        CHECK(layout.Sections[0].Name == String(".text"));
        CHECK(layout.Sections[0].VirtualAddress == 0x1000);
        CHECK(layout.Sections[0].VirtualSize == 0x200);
        CHECK(layout.Sections[0].RawSize == 0x200);
        CHECK(layout.Sections[0].RawOffset == 0x200);
        CHECK(layout.Sections[0].IsExecutable());
        CHECK(!layout.Sections[0].IsWritable());

        CHECK(layout.Sections[1].Name == String(".data"));
        CHECK(layout.Sections[1].IsWritable());
        CHECK(!layout.Sections[1].IsExecutable());
        // .data 在文件里没有字节：EffectiveSize 必须是 0
        CHECK(layout.Sections[1].EffectiveSize() == 0);

        // RVA 转换：节内有文件字节
        UInt32 offset = 0;
        UInt32 available = 0;
        CHECK(PeLayout::RvaToOffset(view, layout, 0x1010, offset, available));
        CHECK(offset == 0x210);
        CHECK(available == 0x1F0);   // 0x200 - 0x10
        // 头部 RVA 直接用偏移
        CHECK(PeLayout::RvaToOffset(view, layout, 0x80, offset, available));
        CHECK(offset == 0x80);
        // 纯虚拟节（raw=0）必须转换失败，而不是返回一个可读偏移
        CHECK(!PeLayout::RvaToOffset(view, layout, 0x2010, offset, available));
        // 完全没有映射的 RVA
        CHECK(!PeLayout::RvaToOffset(view, layout, 0x900000, offset, available));

        // 可执行节筛选
        CHECK(PeLayout::FirstExecutableSection(layout) == 0);

        // 畸形输入
        {
            List<Byte> junk;
            junk.Resize(64);
            for (SizeType index = 0; index < 64; ++index)
            {
                junk[index] = 0x41;
            }
            PeLayoutResult bad;
            const Collections::Span<const Byte> junkView(junk.Data(), junk.Count());
            CHECK(!PeLayout::Parse(junkView, bad));
            CHECK(!bad.Valid);
        }
        {
            const List<Byte> empty;
            PeLayoutResult bad;
            const Collections::Span<const Byte> emptyView(empty.Data(), empty.Count());
            CHECK(!PeLayout::Parse(emptyView, bad));
        }
        {
            // MZ 但 e_lfanew 越界
            List<Byte> truncated;
            truncated.Resize(64);
            truncated[0] = 'M';
            truncated[1] = 'Z';
            Put32(truncated, 0x3C, 0xFFFF);
            PeLayoutResult bad;
            const Collections::Span<const Byte> truncatedView(truncated.Data(), truncated.Count());
            CHECK(!PeLayout::Parse(truncatedView, bad));
        }
        {
            // MZ + 正确 e_lfanew 但缺少 PE 签名
            List<Byte> noSignature = BuildMinimalPe();
            noSignature[0x80] = 'X';
            PeLayoutResult bad;
            const Collections::Span<const Byte> noSignatureView(noSignature.Data(),
                                                                 noSignature.Count());
            CHECK(!PeLayout::Parse(noSignatureView, bad));
        }
    }

    inline void TestPeImportsExportsEmpty()
    {
        // 没有导入 / 导出目录时，两个入口都必须返回 false 且输出清空
        const List<Byte> image = BuildMinimalPe();
        const Collections::Span<const Byte> view(image.Data(), image.Count());
        PeLayoutResult layout;
        CHECK(PeLayout::Parse(view, layout));
        List<PeImport> imports;
        CHECK(!PeLayout::ReadImports(view, layout, imports));
        CHECK(imports.IsEmpty());
        List<PeExport> exports;
        CHECK(!PeLayout::ReadExports(view, layout, exports));
        CHECK(exports.IsEmpty());
        // 未解析的布局上调用也必须安全失败
        PeLayoutResult invalid;
        List<PeImport> invalidImports;
        CHECK(!PeLayout::ReadImports(view, invalid, invalidImports));
        // 查不存在的导出名
        UInt32 rva = 0;
        CHECK(!PeLayout::TryFindExport(exports, String("Nope"), rva));
        CHECK(rva == PeLayout::NPos);
    }
} // namespace Round126Detail

/// <summary>
/// 第 126 轮测试入口：反向工程工具集 —— 字节签名扫描（解析 / 通配符 /
/// 掩码 / 多模式）与 PE 布局解析（节区 / RVA 转换 / 畸形输入拒绝）。
/// </summary>
inline void TestRound126()
{
    Round126Detail::TestSignatureParsing();
    Round126Detail::TestScanning();
    Round126Detail::TestPeLayout();
    Round126Detail::TestPeImportsExportsEmpty();
}
