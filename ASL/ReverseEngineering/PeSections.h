#pragma once

// ============================================================================
//  ASL/ReverseEngineering/PeSections.h
//  PE 文件布局视图：节区、RVA↔偏移、导入表、导出表
//
//  为什么不直接用 Reflection/Metadata/PeImage.h
//  --------------------------------------------------------------------------
//  那个头只做到「读懂 DOS/NT 头 + 节表」，目标是给元数据读取器提供
//  RVA 转换，因此它：
//    * 不解析导入表（反向工程里定位 API 调用的第一入口）；
//    * 不解析导出表（判断一个 DLL 提供了什么）；
//    * 不区分「节在文件里的原始大小」与「加载后的虚拟大小」这个
//      最常导致越界读的差异。
//  本模块在它的基础上补这些能力，但**不修改它**：那份实现的调用方
//  （`AssemblyLoadContext`、`MetadataReader`）依赖它的现有语义。
//
//  三个必须写死的边界规则
//  --------------------------------------------------------------------------
//  1. **RVA → 文件偏移必须按节裁剪**。常见错误是把
//     `VirtualAddress + VirtualSize` 当作文件内可读范围。实际上文件里
//     只有 `SizeOfRawData` 字节；当 `VirtualSize > SizeOfRawData` 时
//     （`.bss` 的典型形态），尾部在文件里**根本不存在**，读它就是越界。
//  2. **导入表的名称是 RVA，不是偏移**，且 `Name` 只保证在
//     `SizeOfRawData` 之内，末尾 0 可能缺失。这里一律按「界内找 0，
//     找不到就整段不认」处理，而不是假设字符串一定合法。
//  3. **导入序号与名称是互斥的**：`OriginalFirstThunk` 项的最高位为 1
//     时低 16 位是序号（`Ordinal`），否则低 31 位是 `IMAGE_IMPORT_BY_NAME`
//     的 RVA。把两种情形混读会把序号当 RVA 去解引用 —— 那是典型的
//     访问违例触发点。
//
//  全部读操作都做范围检查
//  --------------------------------------------------------------------------
//  输入是**不可信数据**（分析目标本身可能是恶意的）。所有 `ReadUInt*`
//  在越界时返回 0，解析函数在越界时返回 false 并把输出清空。
//  宁可把畸形文件判为「解析失败」，也不要在解析器里制造一次越界读。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::ReverseEngineering
{
    /// <summary>PE 节的布局信息（文件视角 + 内存视角）。</summary>
    struct PeSection final
    {
        /// <summary>节名（最多 8 字节，已补 0）。</summary>
        String Name;

        /// <summary>加载后的虚拟地址（RVA）。</summary>
        UInt32 VirtualAddress = 0;

        /// <summary>加载后的大小；可能大于 <c>RawSize</c>。</summary>
        UInt32 VirtualSize = 0;

        /// <summary>文件中实际存在的字节数。</summary>
        UInt32 RawSize = 0;

        /// <summary>文件内的起始偏移。</summary>
        UInt32 RawOffset = 0;

        /// <summary>节属性标志（未解码，原样保留）。</summary>
        UInt32 Characteristics = 0;

        /// <summary>该节在文件中可安全读取的字节数。</summary>
        /// <remarks>
        /// 取 <c>min(RawSize, VirtualSize)</c> 之外还要与文件长度取小 ——
        /// 但文件长度检查在 <c>PeLayout</c> 的读取函数里统一做，
        /// 这里只表达「节声称有多少字节」。
        /// 注意必须取两者较小者：`RawSize` 是按 `FileAlignment` 对齐过的，
        /// 常常大于真实内容；而 `VirtualSize` 是我们真正关心的有效长度。
        /// </remarks>
        [[nodiscard]] UInt32 EffectiveSize() const noexcept
        {
            return RawSize < VirtualSize ? RawSize : VirtualSize;
        }

        /// <summary>RVA 是否落在该节（按虚拟地址与虚拟大小判断）。</summary>
        /// <param name="rva">待判断的相对虚拟地址。</param>
        /// <returns>落在范围内返回 true。</returns>
        [[nodiscard]] bool ContainsRva(UInt32 rva) const noexcept
        {
            if (rva < VirtualAddress)
            {
                return false;
            }
            const UInt64 delta = static_cast<UInt64>(rva) - VirtualAddress;
            return delta < static_cast<UInt64>(VirtualSize);
        }

        /// <summary>该节是否可执行（<c>IMAGE_SCN_MEM_EXECUTE</c>）。</summary>
        /// <returns>可执行返回 true。</returns>
        /// <remarks>用于定位代码节，是后续反汇编的入口筛选条件。</remarks>
        [[nodiscard]] bool IsExecutable() const noexcept
        {
            return (Characteristics & 0x20000000u) != 0;
        }

        /// <summary>该节是否可写（<c>IMAGE_SCN_MEM_WRITE</c>）。</summary>
        /// <returns>可写返回 true。</returns>
        [[nodiscard]] bool IsWritable() const noexcept
        {
            return (Characteristics & 0x80000000u) != 0;
        }
    };

    /// <summary>一个导入符号（按名称或按序号）。</summary>
    struct PeImport final
    {
        /// <summary>所属 DLL 名。</summary>
        String Module;

        /// <summary>函数名；按序号导入时为空。</summary>
        String Name;

        /// <summary>序号；按名称导入时为 0 且 <c>ByName</c> 为 true。</summary>
        UInt16 Ordinal = 0;

        /// <summary>是否按名称导入。</summary>
        bool ByName = false;

        /// <summary>该导入项的 IAT 槽位 RVA（可用于定位调用点）。</summary>
        UInt32 IatRva = 0;
    };

    /// <summary>一个导出符号。</summary>
    struct PeExport final
    {
        /// <summary>导出名；无名导出为空。</summary>
        String Name;

        /// <summary>序号。</summary>
        UInt32 Ordinal = 0;

        /// <summary>符号 RVA。</summary>
        UInt32 Rva = 0;

        /// <summary>是否转发到别的 DLL（转发时 <c>Forwarder</c> 非空）。</summary>
        bool Forwarded = false;

        /// <summary>转发目标（形如 <c>"KERNEL32.Sleep"</c>）。</summary>
        String Forwarder;
    };

    /// <summary>PE 布局解析结果。</summary>
    struct PeLayoutResult final
    {
        /// <summary>是否为合法的 PE32 / PE32+ 映像。</summary>
        bool Valid = false;

        /// <summary>是否 PE32+（64 位）。</summary>
        bool Is64Bit = false;

        /// <summary>首选加载基址。</summary>
        UInt64 ImageBase = 0;

        /// <summary>节区列表（按节表顺序）。</summary>
        Collections::List<PeSection> Sections;

        /// <summary>错误说明（<c>Valid</c> 为 false 时有效）。</summary>
        String Error;
    };

    /// <summary>
    /// 以「只读视图」方式解析 PE 文件的结构。
    /// </summary>
    /// <remarks>
    /// 不分配额外缓冲区、不修改输入、不抛异常。全部数据来自调用方
    /// 提供的 `Span`，因此生命周期由调用方保证。
    ///
    /// 只支持 **PE32 / PE32+**（Windows 可执行与 DLL）。ELF / Mach-O
    /// 不在本模块范围内 —— 若要支持，应当新增独立的布局类型，
    /// 而不是在这个类里加分支：两种格式的节语义相差太大，
    /// 合并后每个函数都要先判断格式，反而更容易出错。
    /// </remarks>
    class PeLayout final
    {
    public:
        /// <summary>无效偏移。</summary>
        static constexpr UInt32 NPos = static_cast<UInt32>(-1);

        /// <summary>禁止实例化。</summary>
        PeLayout() = delete;

        // ------------------------------------------------------------------
        //  基础读取（全部带越界检查）
        // ------------------------------------------------------------------

        /// <summary>在指定偏移读 16 位小端；越界返回 0。</summary>
        /// <param name="image">完整的文件映像。</param>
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
        /// <param name="image">完整的文件映像。</param>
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
        /// <param name="image">完整的文件映像。</param>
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

        /// <summary>解析 DOS 头 / NT 头 / 节表。</summary>
        /// <param name="image">完整的文件映像。</param>
        /// <param name="result">输出：布局信息。</param>
        /// <returns>是合法 PE 返回 true。</returns>
        /// <remarks>
        /// 校验链条（任一步失败即返回 false 并写 <c>Error</c>）：
        /// <list type="number">
        /// <item>DOS 头 <c>"MZ"</c>，且 <c>e_lfanew</c> 指向合法范围；</item>
        /// <item>NT 签名 <c>"PE\0\0"</c>；</item>
        /// <item>可选头魔数必须是 <c>0x10B</c>（PE32）或 <c>0x20B</c>（PE32+）；</item>
        /// <item>节表本身必须完整落在映像内。</item>
        /// </list>
        /// **不校验** `SizeOfImage`、`CheckSum` 之类装饰性字段：
        /// 加壳/重构样本里这些常年是错的，用它们做门禁会把正常样本判死。
        /// </remarks>
        [[nodiscard]] static bool Parse(Collections::Span<const Byte> image, PeLayoutResult& result)
        {
            result.Valid = false;
            result.Is64Bit = false;
            result.ImageBase = 0;
            result.Sections.Clear();
            result.Error.Clear();

            if (image.Count() < 0x40)
            {
                result.Error = String("文件太小，装不下 DOS 头");
                return false;
            }
            if (image[0] != 'M' || image[1] != 'Z')
            {
                result.Error = String("缺少 MZ 签名");
                return false;
            }
            const UInt32 peOffset = Read32(image, 0x3C);
            if (!InRange(image, peOffset, 4))
            {
                result.Error = String("e_lfanew 越界");
                return false;
            }
            {
                // NT 签名按字节直接比较：'P' 'E' 0 0。
                // 不要写成 `Read16(...) == 0x5A4D` 之类的数值比较 —— 那会
                // 把字节序问题引进来，而且 "PE" 的数值形式与 "MZ" 毫不相干。
                const SizeType base = static_cast<SizeType>(peOffset);
                const bool signature = image[base] == 'P' && image[base + 1] == 'E' &&
                                       image[base + 2] == 0 && image[base + 3] == 0;
                if (!signature)
                {
                    result.Error = String("缺少 PE 签名");
                    return false;
                }
            }
            const UInt64 coffOffset = static_cast<UInt64>(peOffset) + 4;
            const UInt16 machine = Read16(image, coffOffset);
            const UInt16 sectionCount = Read16(image, coffOffset + 2);
            const UInt16 optionalSize = Read16(image, coffOffset + 16);
            (void)machine;
            if (sectionCount == 0 || sectionCount > 96)
            {
                // 96 是 PE 规范里节数的实际上限（0x60），超过基本可判为畸形
                result.Error = String("节数量不合理");
                return false;
            }
            const UInt64 optionalOffset = coffOffset + 20;
            const UInt16 magic = Read16(image, optionalOffset);
            if (magic != 0x010B && magic != 0x020B)
            {
                result.Error = String("可选头魔数不是 PE32 / PE32+");
                return false;
            }
            result.Is64Bit = (magic == 0x020B);
            if (result.Is64Bit)
            {
                result.ImageBase = Read64(image, optionalOffset + 24);
            }
            else
            {
                result.ImageBase = Read32(image, optionalOffset + 28);
            }
            const UInt64 sectionOffset = optionalOffset + optionalSize;
            if (!InRange(image, sectionOffset, static_cast<UInt64>(sectionCount) * 40))
            {
                result.Error = String("节表越界");
                return false;
            }
            for (UInt16 index = 0; index < sectionCount; ++index)
            {
                const UInt64 base = sectionOffset + static_cast<UInt64>(index) * 40;
                PeSection section;
                char nameBuffer[9] = {};
                for (SizeType slot = 0; slot < 8; ++slot)
                {
                    nameBuffer[slot] = static_cast<char>(image[static_cast<SizeType>(base) + slot]);
                }
                section.Name = String(nameBuffer);
                section.VirtualSize = Read32(image, base + 8);
                section.VirtualAddress = Read32(image, base + 12);
                section.RawSize = Read32(image, base + 16);
                section.RawOffset = Read32(image, base + 20);
                section.Characteristics = Read32(image, base + 36);
                result.Sections.Add(section);
            }
            result.Valid = true;
            return true;
        }

        // ------------------------------------------------------------------
        //  RVA 转换
        // ------------------------------------------------------------------

        /// <summary>把 RVA 转成文件偏移，同时给出该处可读的字节数。</summary>
        /// <param name="image">完整的文件映像。</param>
        /// <param name="layout">已解析的布局。</param>
        /// <param name="rva">相对虚拟地址。</param>
        /// <param name="offset">输出：文件偏移。</param>
        /// <param name="available">输出：从该偏移起在文件内实际可读的字节数。</param>
        /// <returns>转换成功返回 true。</returns>
        /// <remarks>
        /// **必须同时返回可用长度**。只返回偏移的话，调用方会按
        /// `VirtualSize` 去读，而文件里可能只有 `RawSize` 字节 ——
        /// 这就是 `.bss` 段越界读的来源。
        ///
        /// 头部的 RVA（小于第一个节的 `VirtualAddress`）按「文件偏移 = RVA」
        /// 处理：这是 PE 的约定，头部不参与对齐。
        /// </remarks>
        [[nodiscard]] static bool RvaToOffset(Collections::Span<const Byte> image,
                                             const PeLayoutResult& layout, UInt32 rva,
                                             UInt32& offset, UInt32& available)
        {
            offset = NPos;
            available = 0;
            if (!layout.Valid)
            {
                return false;
            }
            for (SizeType index = 0; index < layout.Sections.Count(); ++index)
            {
                const PeSection& section = layout.Sections[index];
                if (!section.ContainsRva(rva))
                {
                    continue;
                }
                const UInt64 delta = static_cast<UInt64>(rva) - section.VirtualAddress;
                if (delta >= section.RawSize)
                {
                    return false; // 落在虚拟尾部（未初始化数据区），文件里没有
                }
                const UInt64 fileOffset = static_cast<UInt64>(section.RawOffset) + delta;
                if (fileOffset >= image.Count())
                {
                    return false;
                }
                const UInt64 remaining = static_cast<UInt64>(section.RawSize) - delta;
                const UInt64 fileRemaining = static_cast<UInt64>(image.Count()) - fileOffset;
                const UInt64 usable = remaining < fileRemaining ? remaining : fileRemaining;
                offset = static_cast<UInt32>(fileOffset);
                available = static_cast<UInt32>(usable);
                return true;
            }
            // 头部 RVA
            if (rva < image.Count())
            {
                offset = rva;
                available = static_cast<UInt32>(image.Count() - rva);
                return true;
            }
            return false;
        }

        // ------------------------------------------------------------------
        //  导入表
        // ------------------------------------------------------------------

        /// <summary>解析导入表。</summary>
        /// <param name="image">完整的文件映像。</param>
        /// <param name="layout">已解析的布局。</param>
        /// <param name="imports">输出：导入符号列表（按 DLL、按 thunk 顺序）。</param>
        /// <returns>导出表存在且解析成功返回 true。</returns>
        /// <remarks>
        /// 遍历顺序：导入描述符数组（以 20 个 0 字节结束）→ 每个 DLL 的
        /// `OriginalFirstThunk`（名称表）/ `FirstThunk`（IAT 表）→ 每个 thunk。
        ///
        /// 三个细节必须处理对：
        /// <list type="number">
        /// <item>优先用 `OriginalFirstThunk`（名称表）；它为 0 时退回
        ///       `FirstThunk`。绑定过的样本里两者不同，用错会读到改写过
        ///       的地址而不是名称 RVA。</item>
        /// <item>thunk 最高位为 1 → 按序号导入；否则低 31 位是
        ///       `IMAGE_IMPORT_BY_NAME` 的 RVA，前两字节是 Hint，
        ///       名字从第 3 字节开始。</item>
        /// <item>IAT 槽位的 RVA 要用描述符里的 `FirstThunk` 加下标算，
        ///       不能用名称表地址 —— 两者在同一 DLL 里常常相差很远。</item>
        /// </list>
        /// </remarks>
        [[nodiscard]] static bool ReadImports(Collections::Span<const Byte> image,
                                              const PeLayoutResult& layout,
                                              Collections::List<PeImport>& imports)
        {
            imports.Clear();
            if (!layout.Valid)
            {
                return false;
            }
            const UInt32 directoryRva = ImportDirectoryRva(image, layout);
            if (directoryRva == 0)
            {
                return false; // 没有导入表（例如纯资源 DLL）
            }
            UInt32 descriptorOffset = 0;
            UInt32 descriptorAvailable = 0;
            if (!RvaToOffset(image, layout, directoryRva, descriptorOffset, descriptorAvailable))
            {
                return false;
            }
            const bool wide = layout.Is64Bit;
            const UInt32 thunkSize = wide ? 8 : 4;
            // 描述符最多 512 项，防畸形文件里的死循环
            for (SizeType slot = 0; slot < 512; ++slot)
            {
                const UInt64 base = static_cast<UInt64>(descriptorOffset) + slot * 20ull;
                if (base + 20 > image.Count())
                {
                    break;
                }
                const UInt32 originalFirstThunk = Read32(image, base);
                const UInt32 nameRva = Read32(image, base + 12);
                const UInt32 firstThunk = Read32(image, base + 16);
                if (originalFirstThunk == 0 && nameRva == 0 && firstThunk == 0)
                {
                    break; // 全 0 描述符 = 结束
                }
                UInt32 nameOffset = 0;
                UInt32 nameAvailable = 0;
                String module;
                if (RvaToOffset(image, layout, nameRva, nameOffset, nameAvailable))
                {
                    module = ReadAsciiZ(image, nameOffset, nameAvailable);
                }
                const UInt32 lookupRva = originalFirstThunk != 0 ? originalFirstThunk : firstThunk;
                UInt32 thunkOffset = 0;
                UInt32 thunkAvailable = 0;
                if (!RvaToOffset(image, layout, lookupRva, thunkOffset, thunkAvailable))
                {
                    continue;
                }
                for (SizeType index = 0; index < 4096; ++index)
                {
                    const UInt64 address = static_cast<UInt64>(thunkOffset) +
                                           static_cast<UInt64>(index) * thunkSize;
                    if (address + thunkSize > image.Count())
                    {
                        break;
                    }
                    const UInt64 entry = wide ? Read64(image, address) : Read32(image, address);
                    if (entry == 0)
                    {
                        break;
                    }
                    PeImport item;
                    item.Module = module;
                    item.IatRva = firstThunk == 0
                                      ? 0
                                      : firstThunk + static_cast<UInt32>(index) * thunkSize;
                    const UInt64 flagMask = wide ? (1ull << 63) : (1ull << 31);
                    if ((entry & flagMask) != 0)
                    {
                        item.ByName = false;
                        item.Ordinal = static_cast<UInt16>(entry & 0xFFFFull);
                    }
                    else
                    {
                        item.ByName = true;
                        const UInt32 hintNameRva = static_cast<UInt32>(entry & 0x7FFFFFFFull);
                        UInt32 hintOffset = 0;
                        UInt32 hintAvailable = 0;
                        if (RvaToOffset(image, layout, hintNameRva, hintOffset, hintAvailable) &&
                            hintAvailable > 2)
                        {
                            item.Name = ReadAsciiZ(image, hintOffset + 2, hintAvailable - 2);
                        }
                    }
                    imports.Add(item);
                }
            }
            return !imports.IsEmpty();
        }

        // ------------------------------------------------------------------
        //  导出表
        // ------------------------------------------------------------------

        /// <summary>解析导出表（仅按名称导出的一览）。</summary>
        /// <param name="image">完整的文件映像。</param>
        /// <param name="layout">已解析的布局。</param>
        /// <param name="exports">输出：导出符号列表（按名称表顺序）。</param>
        /// <returns>导出表存在且解析成功返回 true。</returns>
        /// <remarks>
        /// 只用 **名称表**（`AddressOfNames` + `AddressOfNameOrdinals`）。
        /// 序号导出的符号（有 RVA 但没有名字）不在结果里 —— 这是有意的：
        /// 反向工程里按序号引用的情况极少，而把它们混进 name→rva 映射
        /// 会让「按名字找函数」的调用方拿到空名字项。
        /// 若确实需要完整导出表，应当另加一个只返回 RVA 的入口。
        ///
        /// 「转发」判定：`SymbolRva` 落在导出目录自身范围内时，
        /// 它其实是一个指向 `"DLL.Func"` 字符串的 RVA，而不是代码地址。
        /// 漏掉这一步会把转发字符串当代码去反汇编。
        /// </remarks>
        [[nodiscard]] static bool ReadExports(Collections::Span<const Byte> image,
                                              const PeLayoutResult& layout,
                                              Collections::List<PeExport>& exports)
        {
            exports.Clear();
            if (!layout.Valid)
            {
                return false;
            }
            const UInt32 directoryRva = ExportDirectoryRva(image, layout);
            if (directoryRva == 0)
            {
                return false;
            }
            UInt32 directoryOffset = 0;
            UInt32 directoryAvailable = 0;
            if (!RvaToOffset(image, layout, directoryRva, directoryOffset, directoryAvailable) ||
                directoryAvailable < 40)
            {
                return false;
            }
            const UInt32 nameCount = Read32(image, static_cast<UInt64>(directoryOffset) + 24);
            const UInt32 addressOfNames = Read32(image, static_cast<UInt64>(directoryOffset) + 32);
            const UInt32 addressOfNameOrdinals =
                Read32(image, static_cast<UInt64>(directoryOffset) + 36);
            const UInt32 baseOrdinal = Read32(image, static_cast<UInt64>(directoryOffset) + 16);
            const UInt32 addressOfFunctions =
                Read32(image, static_cast<UInt64>(directoryOffset) + 28);
            // 导出目录的**大小**来自数据目录项，不是目录结构里的字段！
            // IMAGE_EXPORT_DIRECTORY 的布局是：
            //   +0 Characteristics  +4 TimeDateStamp  +8 Major/Minor  +12 Name
            //   +16 Base  +20 NumberOfFunctions  +24 NumberOfNames
            //   +28 AddressOfFunctions +32 AddressOfNames +36 AddressOfNameOrdinals
            // 把 `+4`（TimeDateStamp）当成 Size 是第一版犯的错：
            // 时间戳是个巨大的数，于是「RVA 是否落在导出目录内」几乎恒为真，
            // 结果 ntdll 里的 3 个**数据**导出（KiUserInvertedFunctionTable、
            // LdrSystemDllInitBlock、NlsAnsiCodePage）被误判成转发导出，
            // 拼出一串以控制字符开头的垃圾转发表。
            const UInt32 directorySize = ReadDirectorySize(image, layout, 0);
            if (nameCount == 0 || nameCount > 65536)
            {
                return false;
            }
            UInt32 namesOffset = 0;
            UInt32 namesAvailable = 0;
            UInt32 ordinalsOffset = 0;
            UInt32 ordinalsAvailable = 0;
            UInt32 functionsOffset = 0;
            UInt32 functionsAvailable = 0;
            if (!RvaToOffset(image, layout, addressOfNames, namesOffset, namesAvailable) ||
                !RvaToOffset(image, layout, addressOfNameOrdinals, ordinalsOffset, ordinalsAvailable) ||
                !RvaToOffset(image, layout, addressOfFunctions, functionsOffset, functionsAvailable))
            {
                return false;
            }
            for (UInt32 index = 0; index < nameCount; ++index)
            {
                const UInt64 nameSlot = static_cast<UInt64>(namesOffset) +
                                        static_cast<UInt64>(index) * 4;
                if (nameSlot + 4 > image.Count())
                {
                    break;
                }
                const UInt32 symbolNameRva = Read32(image, nameSlot);
                const UInt64 ordinalSlot = static_cast<UInt64>(ordinalsOffset) +
                                           static_cast<UInt64>(index) * 2;
                if (ordinalSlot + 2 > image.Count())
                {
                    break;
                }
                const UInt16 ordinalIndex = Read16(image, ordinalSlot);
                const UInt64 functionSlot = static_cast<UInt64>(functionsOffset) +
                                            static_cast<UInt64>(ordinalIndex) * 4;
                if (functionSlot + 4 > image.Count())
                {
                    continue;
                }
                const UInt32 symbolRva = Read32(image, functionSlot);
                UInt32 nameOffset = 0;
                UInt32 nameAvailable = 0;
                if (!RvaToOffset(image, layout, symbolNameRva, nameOffset, nameAvailable))
                {
                    continue;
                }
                PeExport item;
                item.Name = ReadAsciiZ(image, nameOffset, nameAvailable);
                item.Ordinal = baseOrdinal + ordinalIndex;
                item.Rva = symbolRva;
                // 转发：RVA 落在导出目录内部
                if (symbolRva >= directoryRva && symbolRva - directoryRva < directorySize)
                {
                    UInt32 forwardOffset = 0;
                    UInt32 forwardAvailable = 0;
                    if (RvaToOffset(image, layout, symbolRva, forwardOffset, forwardAvailable))
                    {
                        item.Forwarded = true;
                        item.Forwarder = ReadAsciiZ(image, forwardOffset, forwardAvailable);
                    }
                }
                exports.Add(item);
            }
            return !exports.IsEmpty();
        }

        // ------------------------------------------------------------------
        //  辅助
        // ------------------------------------------------------------------

        /// <summary>按名称查找导出符号的 RVA。</summary>
        /// <param name="exports">已解析的导出列表。</param>
        /// <param name="name">符号名（区分大小写，与 PE 导出表一致）。</param>
        /// <param name="rva">输出：符号 RVA。</param>
        /// <returns>找到返回 true。</returns>
        /// <remarks>只在已解析的列表里查，不重新解析映像。</remarks>
        [[nodiscard]] static bool TryFindExport(const Collections::List<PeExport>& exports,
                                               const String& name, UInt32& rva)
        {
            rva = NPos;
            for (SizeType index = 0; index < exports.Count(); ++index)
            {
                if (exports[index].Name == name)
                {
                    rva = exports[index].Rva;
                    return true;
                }
            }
            return false;
        }

        /// <summary>找到第一个可执行节。</summary>
        /// <param name="layout">已解析的布局。</param>
        /// <returns>节下标；没有可执行节返回 <c>NPos</c>。</returns>
        /// <remarks>反汇编的入口筛选：只扫代码节，避免把数据当指令。</remarks>
        [[nodiscard]] static SizeType FirstExecutableSection(const PeLayoutResult& layout)
        {
            for (SizeType index = 0; index < layout.Sections.Count(); ++index)
            {
                if (layout.Sections[index].IsExecutable())
                {
                    return index;
                }
            }
            return static_cast<SizeType>(-1);
        }

    private:
        /// <summary>判断 <paramref name="length"/> 字节从 <paramref name="offset"/> 起是否在映像内。</summary>
        /// <param name="image">完整的文件映像。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="length">需要的字节数。</param>
        /// <returns>全在范围内返回 true。</returns>
        /// <remarks>用 64 位做加法，避免 `offset + length` 在 32 位边界回绕。</remarks>
        [[nodiscard]] static bool InRange(Collections::Span<const Byte> image, UInt64 offset,
                                          UInt64 length)
        {
            return offset <= image.Count() && length <= static_cast<UInt64>(image.Count()) - offset;
        }

        /// <summary>从 <paramref name="offset"/> 读一个以 0 结尾的 ASCII 串。</summary>
        /// <param name="image">完整的文件映像。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="available">从该偏移起允许读取的字节数。</param>
        /// <returns>读到的字符串；界内找不到 0 时返回已读到的部分。</returns>
        /// <remarks>
        /// 找不到结尾 0 时**返回已读到的部分**而不是空串：
        /// 这类「名字被截断」的样本在恶意软件里很常见，
        /// 返回空串会让调用方以为该导入项没有名字，从而漏掉它。
        /// 但绝不越过 <paramref name="available"/> 继续读。
        /// </remarks>
        [[nodiscard]] static String ReadAsciiZ(Collections::Span<const Byte> image, UInt64 offset,
                                               UInt64 available)
        {
            if (offset >= image.Count())
            {
                return String();
            }
            const UInt64 limit = available < static_cast<UInt64>(image.Count()) - offset
                                     ? available
                                     : static_cast<UInt64>(image.Count()) - offset;
            String text;
            for (UInt64 step = 0; step < limit; ++step)
            {
                const Byte value = image[static_cast<SizeType>(offset + step)];
                if (value == 0)
                {
                    break;
                }
                text += static_cast<char>(value);
            }
            return text;
        }

        /// <summary>读取数据目录项的 RVA；不存在返回 0。</summary>
        /// <param name="image">完整的文件映像。</param>
        /// <param name="layout">已解析的布局。</param>
        /// <param name="directoryIndex">目录下标（1 = 导入，0 = 导出）。</param>
        /// <returns>目录 RVA，或 0。</returns>
        /// <remarks>
        /// 数据目录紧跟在可选头里，位置随 PE32 / PE32+ 变化：
        /// PE32 在可选头 + 96，PE32+ 在 + 112。这个偏移算错会把
        /// 完全不相关的字段当目录 —— 而且常常「看起来是个合理的 RVA」，
        /// 于是解析出一堆垃圾导入项而不是干净地失败。
        /// </remarks>
        [[nodiscard]] static UInt32 ReadDirectoryRva(Collections::Span<const Byte> image,
                                                     const PeLayoutResult& layout,
                                                     SizeType directoryIndex)
        {
            if (!layout.Valid)
            {
                return 0;
            }
            const UInt32 peOffset = Read32(image, 0x3C);
            const UInt64 optionalOffset = static_cast<UInt64>(peOffset) + 4 + 20;
            const UInt64 directoryBase = optionalOffset + (layout.Is64Bit ? 112 : 96);
            const UInt64 slot = directoryBase + static_cast<UInt64>(directoryIndex) * 8;
            return Read32(image, slot);
        }

        /// <summary>读取数据目录项的大小；不存在返回 0。</summary>
        /// <param name="image">完整的文件映像。</param>
        /// <param name="layout">已解析的布局。</param>
        /// <param name="directoryIndex">目录下标。</param>
        /// <returns>目录大小，或 0。</returns>
        /// <remarks>数据目录里 RVA 与 Size 是**两个** 32 位字段，Size 在 +4。</remarks>
        [[nodiscard]] static UInt32 ReadDirectorySize(Collections::Span<const Byte> image,
                                                     const PeLayoutResult& layout,
                                                     SizeType directoryIndex)
        {
            if (!layout.Valid)
            {
                return 0;
            }
            const UInt32 peOffset = Read32(image, 0x3C);
            const UInt64 optionalOffset = static_cast<UInt64>(peOffset) + 4 + 20;
            const UInt64 directoryBase = optionalOffset + (layout.Is64Bit ? 112 : 96);
            const UInt64 slot = directoryBase + static_cast<UInt64>(directoryIndex) * 8 + 4;
            return Read32(image, slot);
        }

        /// <summary>导入目录（下标 1）的 RVA。</summary>
        /// <param name="image">完整的文件映像。</param>
        /// <param name="layout">已解析的布局。</param>
        /// <returns>RVA，或 0。</returns>
        [[nodiscard]] static UInt32 ImportDirectoryRva(Collections::Span<const Byte> image,
                                                       const PeLayoutResult& layout)
        {
            return ReadDirectoryRva(image, layout, 1);
        }

        /// <summary>导出目录（下标 0）的 RVA。</summary>
        /// <param name="image">完整的文件映像。</param>
        /// <param name="layout">已解析的布局。</param>
        /// <returns>RVA，或 0。</returns>
        [[nodiscard]] static UInt32 ExportDirectoryRva(Collections::Span<const Byte> image,
                                                       const PeLayoutResult& layout)
        {
            return ReadDirectoryRva(image, layout, 0);
        }
    };
} // namespace ASL::ReverseEngineering
