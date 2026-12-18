// ============================================================================
//  ASL/ReverseEngineering/CoffSymbols.h
//  COFF 目标文件解析：文件头 / 节表 / 符号表 / 字符串表
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  ReverseEngineering/ 已有 PE、ELF、Mach-O 视图，缺 COFF 目标文件（.obj/.o）。
//  做链接期分析、LTCG 产物排查、静态库符号清单时，第一步就是读 COFF 的
//  20 字节文件头 + 40 字节节表 + 18 字节符号表项。这里把这三段连同
//  **字符串表间接命名**（名字前 4 字节为 0 时后 4 字节是偏移）一起实现。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 所有读取都做边界检查，越界即判为无效并给出中文说明；
//  * 支持 "/N" 形式的节名与长符号名（两者都走字符串表）；
//  * 辅助符号（AuxiliaryCount）会被跳过，不进入符号列表；
//  * 机器类型映射 x86 / x64 / ARM / ARM64 / 未知。
// ============================================================================
#ifndef ASL_REVERSEENGINEERING_COFFSYMBOLS_H
#define ASL_REVERSEENGINEERING_COFFSYMBOLS_H

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::ReverseEngineering
{
    /// <summary>COFF 节头。</summary>
    struct CoffSection final
    {
        /// <summary>节名（已解出字符串表间接命名）。</summary>
        String Name;
        /// <summary>虚拟大小。</summary>
        UInt32 VirtualSize = 0;
        /// <summary>虚拟地址。</summary>
        UInt32 VirtualAddress = 0;
        /// <summary>原始数据大小。</summary>
        UInt32 RawSize = 0;
        /// <summary>原始数据偏移。</summary>
        UInt32 RawPointer = 0;
        /// <summary>节属性。</summary>
        UInt32 Characteristics = 0;
    };

    /// <summary>COFF 符号表项（辅助符号已跳过）。</summary>
    struct CoffSymbol final
    {
        /// <summary>符号名（已解出字符串表间接命名）。</summary>
        String Name;
        /// <summary>值（节内偏移或地址）。</summary>
        UInt32 Value = 0;
        /// <summary>所属节号；0 表示未定义，负数表示绝对/调试。</summary>
        Int16 SectionNumber = 0;
        /// <summary>类型字段（原始值）。</summary>
        UInt16 Type = 0;
        /// <summary>存储类。</summary>
        UInt8 StorageClass = 0;
        /// <summary>跟随的辅助符号个数（已跳过）。</summary>
        UInt8 AuxiliaryCount = 0;
    };

    /// <summary>COFF 解析结果。</summary>
    struct CoffObject final
    {
        /// <summary>是否解析成功。</summary>
        bool Valid = false;
        /// <summary>机器类型。</summary>
        UInt16 Machine = 0;
        /// <summary>时间戳。</summary>
        UInt32 TimeDateStamp = 0;
        /// <summary>符号表文件偏移。</summary>
        UInt32 PointerToSymbolTable = 0;
        /// <summary>符号表项数（含辅助符号）。</summary>
        UInt32 NumberOfSymbols = 0;
        /// <summary>节列表。</summary>
        Collections::List<CoffSection> Sections;
        /// <summary>符号列表。</summary>
        Collections::List<CoffSymbol> Symbols;
        /// <summary>错误说明（<c>Valid</c> 为 false 时有效）。</summary>
        String Error;

        /// <summary>机器类型的可读名字。</summary>
        /// <returns>x86 / x64 / ARM / ARM64 / unknown。</returns>
        [[nodiscard]] String MachineName() const;
    };

    /// <summary>COFF 解析器。</summary>
    class CoffFile final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CoffFile() = delete;

        /// <summary>解析一个 COFF 目标文件。</summary>
        /// <param name="image">完整文件内容。</param>
        /// <param name="result">输出结果（失败时 <c>Valid</c> 为 false 且带 <c>Error</c>）。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(Collections::Span<const Byte> image, CoffObject& result)
        {
            result = CoffObject();
            if (image.Count() < 20)
            {
                result.Error = String("文件太小，不足 COFF 文件头");
                return false;
            }
            result.Machine = Read16(image, 0);
            const UInt16 sectionCount = Read16(image, 2);
            result.TimeDateStamp = Read32(image, 4);
            result.PointerToSymbolTable = Read32(image, 8);
            result.NumberOfSymbols = Read32(image, 12);
            const UInt16 optionalHeaderSize = Read16(image, 16);
            if (sectionCount > 1000)
            {
                result.Error = String("节数量异常");
                return false;
            }
            const UInt64 sectionTableStart = 20u + optionalHeaderSize;
            const UInt64 sectionTableEnd =
                sectionTableStart + static_cast<UInt64>(sectionCount) * 40u;
            if (sectionTableEnd > image.Count())
            {
                result.Error = String("节表越界");
                return false;
            }
            // 字符串表：紧跟符号表，前 4 字节是长度（含自身）
            UInt64 stringTableStart = 0;
            UInt64 stringTableEnd = 0;
            if (result.NumberOfSymbols > 0)
            {
                if (result.PointerToSymbolTable == 0)
                {
                    result.Error = String("符号表指针为空但符号数非零");
                    return false;
                }
                const UInt64 symbolTableEnd =
                    static_cast<UInt64>(result.PointerToSymbolTable) +
                    static_cast<UInt64>(result.NumberOfSymbols) * 18u;
                if (symbolTableEnd + 4 > image.Count())
                {
                    result.Error = String("符号表越界");
                    return false;
                }
                stringTableStart = symbolTableEnd;
                const UInt32 declared = Read32(image, stringTableStart);
                if (declared < 4)
                {
                    result.Error = String("字符串表长度非法");
                    return false;
                }
                stringTableEnd = stringTableStart + declared;
                if (stringTableEnd > image.Count())
                {
                    result.Error = String("字符串表越界");
                    return false;
                }
            }
            // ---- 节表 ----
            for (UInt16 index = 0; index < sectionCount; ++index)
            {
                const UInt64 offset =
                    sectionTableStart + static_cast<UInt64>(index) * 40u;
                CoffSection section;
                if (!ResolveSectionName(image, offset, stringTableStart, stringTableEnd,
                                        section.Name))
                {
                    result.Error = String("节名越界");
                    return false;
                }
                section.VirtualSize = Read32(image, offset + 8);
                section.VirtualAddress = Read32(image, offset + 12);
                section.RawSize = Read32(image, offset + 16);
                section.RawPointer = Read32(image, offset + 20);
                section.Characteristics = Read32(image, offset + 36);
                result.Sections.PushBack(section);
            }
            // ---- 符号表 ----
            if (result.NumberOfSymbols > 0)
            {
                UInt64 offset = result.PointerToSymbolTable;
                UInt32 remaining = result.NumberOfSymbols;
                while (remaining > 0)
                {
                    CoffSymbol symbol;
                    symbol.Value = Read32(image, offset + 8);
                    symbol.SectionNumber =
                        static_cast<Int16>(Read16(image, offset + 12));
                    symbol.Type = Read16(image, offset + 14);
                    symbol.StorageClass = image[static_cast<SizeType>(offset + 16)];
                    symbol.AuxiliaryCount = image[static_cast<SizeType>(offset + 17)];
                    const UInt32 zeroField = Read32(image, offset);
                    if (zeroField == 0)
                    {
                        const UInt32 nameOffset = Read32(image, offset + 4);
                        if (!ResolveStringTable(image, stringTableStart, stringTableEnd,
                                                nameOffset, symbol.Name))
                        {
                            result.Error = String("符号名越界");
                            return false;
                        }
                    }
                    else
                    {
                        for (SizeType byteIndex = 0; byteIndex < 8; ++byteIndex)
                        {
                            const char c = static_cast<char>(
                                image[static_cast<SizeType>(offset + byteIndex)]);
                            if (c == '\0') { break; }
                            symbol.Name.PushBack(c);
                        }
                    }
                    const UInt32 skip = 1u + symbol.AuxiliaryCount;
                    if (skip > remaining)
                    {
                        result.Error = String("辅助符号数量越界");
                        return false;
                    }
                    result.Symbols.PushBack(symbol);
                    offset += static_cast<UInt64>(skip) * 18u;
                    remaining -= skip;
                }
            }
            result.Valid = true;
            return true;
        }

        /// <summary>机器类型映射。</summary>
        /// <param name="machine">机器字段。</param>
        /// <returns>可读名字。</returns>
        static String MachineName(UInt16 machine)
        {
            switch (machine)
            {
                case 0x014C: return String("x86");
                case 0x8664: return String("x64");
                case 0x01C0: return String("ARM");
                case 0x01C4: return String("ARMv7");
                case 0xAA64: return String("ARM64");
                default: break;
            }
            return String("unknown");
        }

        /// <summary>在指定偏移读 16 位小端；越界返回 0。</summary>
        /// <param name="image">文件内容。</param>
        /// <param name="offset">偏移。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt16 Read16(Collections::Span<const Byte> image, UInt64 offset)
        {
            if (offset + 2 > image.Count()) { return 0; }
            return static_cast<UInt16>(image[static_cast<SizeType>(offset)]) |
                   static_cast<UInt16>(
                       static_cast<UInt16>(image[static_cast<SizeType>(offset + 1)]) << 8);
        }

        /// <summary>在指定偏移读 32 位小端；越界返回 0。</summary>
        /// <param name="image">文件内容。</param>
        /// <param name="offset">偏移。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 Read32(Collections::Span<const Byte> image, UInt64 offset)
        {
            if (offset + 4 > image.Count()) { return 0; }
            UInt32 value = 0;
            for (SizeType index = 0; index < 4; ++index)
            {
                value |= static_cast<UInt32>(image[static_cast<SizeType>(offset + index)])
                         << (index * 8);
            }
            return value;
        }

    private:
        /// <summary>解析节名（8 字节或 "/N" 间接命名）。</summary>
        /// <param name="image">文件内容。</param>
        /// <param name="offset">节头偏移。</param>
        /// <param name="stringTableStart">字符串表起始。</param>
        /// <param name="stringTableEnd">字符串表结束。</param>
        /// <param name="name">输出节名。</param>
        /// <returns>成功返回 true。</returns>
        static bool ResolveSectionName(Collections::Span<const Byte> image, UInt64 offset,
                                       UInt64 stringTableStart, UInt64 stringTableEnd,
                                       String& name)
        {
            if (stringTableStart != 0 && image[static_cast<SizeType>(offset)] == '/')
            {
                // "/123" 形式：十进制偏移
                UInt32 value = 0;
                for (SizeType index = 1; index < 8; ++index)
                {
                    const char c =
                        static_cast<char>(image[static_cast<SizeType>(offset + index)]);
                    if (c < '0' || c > '9') { break; }
                    value = value * 10 + static_cast<UInt32>(c - '0');
                }
                if (value == 0) { return false; }
                return ResolveStringTable(image, stringTableStart, stringTableEnd, value, name);
            }
            for (SizeType index = 0; index < 8; ++index)
            {
                const char c = static_cast<char>(image[static_cast<SizeType>(offset + index)]);
                if (c == '\0') { break; }
                name.PushBack(c);
            }
            return true;
        }

        /// <summary>从字符串表读一个以 NUL 结尾的名字。</summary>
        /// <param name="image">文件内容。</param>
        /// <param name="start">字符串表起始。</param>
        /// <param name="end">字符串表结束。</param>
        /// <param name="offset">相对偏移（含 4 字节长度头）。</param>
        /// <param name="name">输出名字。</param>
        /// <returns>成功返回 true。</returns>
        static bool ResolveStringTable(Collections::Span<const Byte> image, UInt64 start,
                                       UInt64 end, UInt32 offset, String& name)
        {
            if (start == 0 || offset < 4) { return false; }
            const UInt64 position = start + offset;
            if (position >= end || position >= image.Count()) { return false; }
            for (UInt64 cursor = position; cursor < end && cursor < image.Count(); ++cursor)
            {
                const char c = static_cast<char>(image[static_cast<SizeType>(cursor)]);
                if (c == '\0') { return true; }
                name.PushBack(c);
            }
            return false;
        }
    };

    /// <summary>机器类型的可读名字（结果对象方法实现）。</summary>
    /// <returns>x86 / x64 / ARM / ARM64 / unknown。</returns>
    inline String CoffObject::MachineName() const
    {
        return CoffFile::MachineName(Machine);
    }
}  // namespace ASL::ReverseEngineering

#endif  // ASL_REVERSEENGINEERING_COFFSYMBOLS_H
