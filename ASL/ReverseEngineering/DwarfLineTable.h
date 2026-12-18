// ============================================================================
//  ASL/ReverseEngineering/DwarfLineTable.h
//  DWARF .debug_line 行号程序解析（版本 2/3/4）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  要把崩溃地址还原成「文件:行号」，只有符号表还不够，必须叠加 .debug_line
//  的行号程序。它是 DWARF 里少见的**字节码虚拟机**：头部声明 opcode_base、
//  line_base/line_range 与最小指令长度，程序体用特殊操作码把 (address, line)
//  打包成一条字节，再靠标准操作码做推进与状态设置。本文件给出确定性解析，
//  输出可直接与 addr2line 对拍的行表。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 支持 v2/v3/v4（v4 才有 maximum_operations_per_instruction）；
//  * 特殊操作码按规范展开：地址增量 = (adjusted / line_range) × min_inst × max_ops，
//    行增量 = line_base + adjusted % line_range；
//  * 标准操作码覆盖 copy / advance_pc / advance_line / set_file / set_column /
//    negate_stmt / const_add_pc / fixed_advance_pc 等；未知标准操作码按长度表跳过；
//  * 扩展操作码只处理 end_sequence（会产出一行并复位状态），其余按长度跳过。
// ============================================================================
#ifndef ASL_REVERSEENGINEERING_DWARFLINETABLE_H
#define ASL_REVERSEENGINEERING_DWARFLINETABLE_H

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::ReverseEngineering
{
    /// <summary>一个源文件条目。</summary>
    struct DwarfLineFile
    {
        /// <summary>文件名。</summary>
        String Name;
        /// <summary>目录下标（1 起；0 表示编译目录）。</summary>
        UInt32 DirectoryIndex = 0;
        /// <summary>修改时间（原样保留）。</summary>
        UInt32 ModifiedTime = 0;
        /// <summary>文件长度（原样保留）。</summary>
        UInt32 Length = 0;
    };

    /// <summary>行号表中的一行。</summary>
    struct DwarfLineRow
    {
        /// <summary>指令地址。</summary>
        UInt64 Address = 0;
        /// <summary>文件下标（1 起）。</summary>
        UInt32 File = 1;
        /// <summary>行号（可因 advance_line 出现负值，保留原始语义）。</summary>
        Int64 Line = 1;
        /// <summary>列号。</summary>
        UInt32 Column = 0;
        /// <summary>是否为序列结束行。</summary>
        bool EndSequence = false;
        /// <summary>该行是否对应一条语句。</summary>
        bool Statement = false;
    };

    /// <summary>行号程序解析结果。</summary>
    struct DwarfLineProgram
    {
        /// <summary>是否解析成功。</summary>
        bool Valid = false;
        /// <summary>版本。</summary>
        UInt16 Version = 0;
        /// <summary>最小指令长度。</summary>
        UInt8 MinimumInstructionLength = 1;
        /// <summary>每条指令的最大操作数（v4 起有效）。</summary>
        UInt8 MaximumOperationsPerInstruction = 1;
        /// <summary>默认 is_stmt。</summary>
        bool DefaultIsStatement = true;
        /// <summary>行增量基数（有符号）。</summary>
        Int8 LineBase = 0;
        /// <summary>行增量范围。</summary>
        UInt8 LineRange = 1;
        /// <summary>操作码基数。</summary>
        UInt8 OpcodeBase = 13;
        /// <summary>include_directories。</summary>
        Collections::List<String> IncludeDirectories;
        /// <summary>文件表。</summary>
        Collections::List<DwarfLineFile> Files;
        /// <summary>行表。</summary>
        Collections::List<DwarfLineRow> Rows;
        /// <summary>错误说明。</summary>
        String Error;
    };

    /// <summary>.debug_line 行号程序解析器。</summary>
    class DwarfLineTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DwarfLineTable() = delete;

        /// <summary>解析一个行号程序单元。</summary>
        /// <param name="unit">从单元长度字段开始的字节。</param>
        /// <param name="result">输出结果；失败时 <c>Valid</c> 为 false。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(Collections::Span<const Byte> unit, DwarfLineProgram& result)
        {
            result = DwarfLineProgram();
            if (unit.Count() < 10)
            {
                result.Error = String("单元太小");
                return false;
            }
            SizeType position = 0;
            UInt64 unitLength = 0;
            if (!Read32(unit, position, unitLength))
            {
                result.Error = String("单元长度越界");
                return false;
            }
            if (unitLength < 6 || unitLength + 4 > unit.Count())
            {
                result.Error = String("单元长度非法");
                return false;
            }
            const SizeType unitEnd = static_cast<SizeType>(unitLength + 4);
            UInt64 version = 0;
            if (!Read16(unit, position, version) || version < 2 || version > 4)
            {
                result.Error = String("不支持的版本");
                return false;
            }
            result.Version = static_cast<UInt16>(version);
            UInt64 headerLength = 0;
            if (!Read32(unit, position, headerLength))
            {
                result.Error = String("头部长度越界");
                return false;
            }
            const SizeType programStart =
                static_cast<SizeType>(position + headerLength);
            if (programStart > unitEnd)
            {
                result.Error = String("头部长度非法");
                return false;
            }
            if (position >= unitEnd) { result.Error = String("头部截断"); return false; }
            result.MinimumInstructionLength = unit[position++];
            if (result.Version >= 4)
            {
                if (position >= unitEnd) { result.Error = String("头部截断"); return false; }
                result.MaximumOperationsPerInstruction = unit[position++];
                if (result.MaximumOperationsPerInstruction == 0)
                {
                    result.Error = String("最大操作数不能为 0");
                    return false;
                }
            }
            if (position + 4 > unitEnd) { result.Error = String("头部截断"); return false; }
            result.DefaultIsStatement = unit[position] != 0;
            ++position;
            result.LineBase = static_cast<Int8>(unit[position]);
            ++position;
            result.LineRange = unit[position];
            ++position;
            result.OpcodeBase = unit[position];
            ++position;
            if (result.LineRange == 0)
            {
                result.Error = String("行范围不能为 0");
                return false;
            }
            if (result.OpcodeBase < 1)
            {
                result.Error = String("操作码基数非法");
                return false;
            }
            Collections::List<UInt8> standardLengths;
            for (UInt8 opcode = 1; opcode < result.OpcodeBase; ++opcode)
            {
                if (position >= unitEnd) { result.Error = String("头部截断"); return false; }
                standardLengths.PushBack(unit[position]);
                ++position;
            }
            // include_directories
            while (true)
            {
                String directory;
                if (!ReadCString(unit, position, unitEnd, directory))
                {
                    result.Error = String("目录列表截断");
                    return false;
                }
                if (directory.IsEmpty()) { break; }
                result.IncludeDirectories.PushBack(directory);
            }
            // file_names
            while (true)
            {
                String name;
                if (!ReadCString(unit, position, unitEnd, name))
                {
                    result.Error = String("文件列表截断");
                    return false;
                }
                if (name.IsEmpty()) { break; }
                DwarfLineFile file;
                file.Name = name;
                UInt64 value = 0;
                if (!ReadULEB(unit, position, unitEnd, value))
                {
                    result.Error = String("文件目录下标非法");
                    return false;
                }
                file.DirectoryIndex = static_cast<UInt32>(value);
                if (!ReadULEB(unit, position, unitEnd, value))
                {
                    result.Error = String("文件时间非法");
                    return false;
                }
                file.ModifiedTime = static_cast<UInt32>(value);
                if (!ReadULEB(unit, position, unitEnd, value))
                {
                    result.Error = String("文件长度非法");
                    return false;
                }
                file.Length = static_cast<UInt32>(value);
                result.Files.PushBack(file);
            }
            if (position > programStart)
            {
                result.Error = String("头部声明长度小于实际长度");
                return false;
            }
            position = programStart;
            // ---- 程序执行 ----
            UInt64 address = 0;
            UInt32 file = 1;
            Int64 line = 1;
            UInt32 column = 0;
            bool isStatement = result.DefaultIsStatement;
            [[maybe_unused]] bool basicBlock = false;
            [[maybe_unused]] bool prologueEnd = false;
            [[maybe_unused]] bool epilogueBegin = false;
            [[maybe_unused]] UInt32 discriminator = 0;
            const UInt32 maximumOperations = result.MaximumOperationsPerInstruction == 0
                                                 ? 1
                                                 : result.MaximumOperationsPerInstruction;
            while (position < unitEnd)
            {
                const UInt8 opcode = unit[position];
                ++position;
                if (opcode >= result.OpcodeBase)
                {
                    const UInt32 adjusted =
                        static_cast<UInt32>(opcode - result.OpcodeBase);
                    const UInt32 addressAdvance =
                        (adjusted / result.LineRange) * result.MinimumInstructionLength *
                        maximumOperations;
                    address += addressAdvance;
                    line += static_cast<Int64>(result.LineBase) +
                            static_cast<Int64>(adjusted % result.LineRange);
                    AppendRow(result, address, file, line, column, isStatement, false);
                    basicBlock = false;
                    prologueEnd = false;
                    epilogueBegin = false;
                    discriminator = 0;
                    continue;
                }
                switch (opcode)
                {
                    case 0:
                    {
                        UInt64 length = 0;
                        if (!ReadULEB(unit, position, unitEnd, length))
                        {
                            result.Error = String("扩展操作码长度非法");
                            return false;
                        }
                        if (length == 0 || position + length > unitEnd)
                        {
                            result.Error = String("扩展操作码越界");
                            return false;
                        }
                        const SizeType next = static_cast<SizeType>(position + length);
                        const UInt8 subOpcode = unit[position];
                        ++position;
                        if (subOpcode == 1)
                        {
                            AppendRow(result, address, file, line, column, isStatement, true);
                            address = 0;
                            file = 1;
                            line = 1;
                            column = 0;
                            isStatement = result.DefaultIsStatement;
                            basicBlock = false;
                            prologueEnd = false;
                            epilogueBegin = false;
                            discriminator = 0;
                        }
                        position = next;
                        continue;
                    }
                    case 1:   // copy
                        AppendRow(result, address, file, line, column, isStatement, false);
                        basicBlock = false;
                        prologueEnd = false;
                        epilogueBegin = false;
                        discriminator = 0;
                        continue;
                    case 2:   // advance_pc
                    {
                        UInt64 advance = 0;
                        if (!ReadULEB(unit, position, unitEnd, advance))
                        {
                            result.Error = String("advance_pc 参数非法");
                            return false;
                        }
                        address += advance * result.MinimumInstructionLength;
                        continue;
                    }
                    case 3:   // advance_line
                    {
                        Int64 advance = 0;
                        if (!ReadSLEB(unit, position, unitEnd, advance))
                        {
                            result.Error = String("advance_line 参数非法");
                            return false;
                        }
                        line += advance;
                        continue;
                    }
                    case 4:   // set_file
                    {
                        UInt64 value = 0;
                        if (!ReadULEB(unit, position, unitEnd, value))
                        {
                            result.Error = String("set_file 参数非法");
                            return false;
                        }
                        file = static_cast<UInt32>(value);
                        continue;
                    }
                    case 5:   // set_column
                    {
                        UInt64 value = 0;
                        if (!ReadULEB(unit, position, unitEnd, value))
                        {
                            result.Error = String("set_column 参数非法");
                            return false;
                        }
                        column = static_cast<UInt32>(value);
                        continue;
                    }
                    case 6:
                        isStatement = !isStatement;
                        continue;
                    case 7:
                        basicBlock = true;
                        continue;
                    case 8:
                        address += ((255u - result.OpcodeBase) / result.LineRange) *
                                   result.MinimumInstructionLength * maximumOperations;
                        continue;
                    case 9:
                    {
                        UInt64 value = 0;
                        if (!Read16(unit, position, value))
                        {
                            result.Error = String("fixed_advance_pc 参数非法");
                            return false;
                        }
                        address += value;
                        continue;
                    }
                    case 10:
                        prologueEnd = true;
                        continue;
                    case 11:
                        epilogueBegin = true;
                        continue;
                    case 12:
                    {
                        UInt64 value = 0;
                        if (!ReadULEB(unit, position, unitEnd, value))
                        {
                            result.Error = String("set_isa 参数非法");
                            return false;
                        }
                        continue;
                    }
                    default:
                    {
                        // 未知标准操作码：按头部长度表跳过操作数
                        const SizeType index = static_cast<SizeType>(opcode) - 1;
                        const UInt8 operandCount =
                            index < standardLengths.Count() ? standardLengths[index] : 0;
                        for (UInt8 operand = 0; operand < operandCount; ++operand)
                        {
                            UInt64 ignored = 0;
                            if (!ReadULEB(unit, position, unitEnd, ignored))
                            {
                                result.Error = String("未知操作码参数非法");
                                return false;
                            }
                        }
                        continue;
                    }
                }
            }
            result.Valid = true;
            return true;
        }

    private:
        /// <summary>追加一行。</summary>
        /// <param name="program">结果。</param>
        /// <param name="address">地址。</param>
        /// <param name="file">文件下标。</param>
        /// <param name="line">行号。</param>
        /// <param name="column">列号。</param>
        /// <param name="statement">是否语句。</param>
        /// <param name="endSequence">是否序列结束。</param>
        static void AppendRow(DwarfLineProgram& program, UInt64 address, UInt32 file,
                              Int64 line, UInt32 column, bool statement, bool endSequence)
        {
            DwarfLineRow row;
            row.Address = address;
            row.File = file;
            row.Line = line;
            row.Column = column;
            row.Statement = statement;
            row.EndSequence = endSequence;
            program.Rows.PushBack(row);
        }

        /// <summary>读 16 位小端。</summary>
        /// <param name="data">字节。</param>
        /// <param name="position">游标（前进）。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool Read16(Collections::Span<const Byte> data, SizeType& position,
                           UInt64& value)
        {
            if (position + 2 > data.Count()) { return false; }
            value = static_cast<UInt64>(data[position]) |
                    (static_cast<UInt64>(data[position + 1]) << 8);
            position += 2;
            return true;
        }

        /// <summary>读 32 位小端。</summary>
        /// <param name="data">字节。</param>
        /// <param name="position">游标（前进）。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool Read32(Collections::Span<const Byte> data, SizeType& position,
                           UInt64& value)
        {
            if (position + 4 > data.Count()) { return false; }
            value = 0;
            for (SizeType index = 0; index < 4; ++index)
            {
                value |= static_cast<UInt64>(data[position + index]) << (index * 8);
            }
            position += 4;
            return true;
        }

        /// <summary>读 ULEB128。</summary>
        /// <param name="data">字节。</param>
        /// <param name="position">游标（前进）。</param>
        /// <param name="limit">读取上限。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadULEB(Collections::Span<const Byte> data, SizeType& position,
                             SizeType limit, UInt64& value)
        {
            value = 0;
            int shift = 0;
            while (position < limit && position < data.Count())
            {
                const Byte current = data[position];
                ++position;
                value |= static_cast<UInt64>(current & 0x7F) << shift;
                if ((current & 0x80) == 0) { return true; }
                shift += 7;
                if (shift > 63) { return false; }
            }
            return false;
        }

        /// <summary>读 SLEB128。</summary>
        /// <param name="data">字节。</param>
        /// <param name="position">游标（前进）。</param>
        /// <param name="limit">读取上限。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadSLEB(Collections::Span<const Byte> data, SizeType& position,
                             SizeType limit, Int64& value)
        {
            value = 0;
            int shift = 0;
            while (position < limit && position < data.Count())
            {
                const Byte current = data[position];
                ++position;
                value |= static_cast<Int64>(current & 0x7F) << shift;
                shift += 7;
                if ((current & 0x80) == 0)
                {
                    if (shift < 64 && (current & 0x40) != 0)
                    {
                        value |= -(static_cast<Int64>(1) << shift);
                    }
                    return true;
                }
                if (shift > 63) { return false; }
            }
            return false;
        }

        /// <summary>读一个 NUL 结尾字符串。</summary>
        /// <param name="data">字节。</param>
        /// <param name="position">游标（前进）。</param>
        /// <param name="limit">读取上限。</param>
        /// <param name="value">输出文本。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadCString(Collections::Span<const Byte> data, SizeType& position,
                                SizeType limit, String& value)
        {
            while (position < limit && position < data.Count())
            {
                const char c = static_cast<char>(data[position]);
                ++position;
                if (c == '\0') { return true; }
                value.PushBack(c);
            }
            return false;
        }
    };
}  // namespace ASL::ReverseEngineering

#endif  // ASL_REVERSEENGINEERING_DWARFLINETABLE_H
