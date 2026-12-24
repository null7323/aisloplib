// ============================================================================
//  ASL/Scripting/RegisterMachine.h
//  寄存器式虚拟机（对比既有栈式 VirtualMachine）：三地址指令 + 立即数 + 标签跳转。
//
//  指令集
//  --------------------------------------------------------------------------
//    nop                    ; 空操作
//    loadimm rd, imm        ; rd = imm
//    mov     rd, ra         ; rd = ra
//    add/sub/mul/div/mod rd, ra, rb
//    neg     rd, ra
//    load    rd, ra, imm    ; rd = mem[ra + imm]
//    store   rb, imm, rs    ; mem[rb + imm] = rs
//    jmp     target         ; 无条件跳转（target 为标签或序号）
//    jz      ra, target     ; ra == 0 时跳转
//    jnz     ra, target     ; ra != 0 时跳转
//    jl      ra, rb, target ; ra < rb 时跳转
//    halt                   ; 停机
//
//  内存与寄存器
//  --------------------------------------------------------------------------
//    * 32 个 64 位寄存器（r0..r31），初始为 0；
//    * 64K 个 64 位内存单元，初始为 0；
//    * 除零、寄存器/内存越界、超出步数上限都会返回 false 并给出中文错误。
// ============================================================================
#ifndef ASL_SCRIPTING_REGISTERMACHINE_H
#define ASL_SCRIPTING_REGISTERMACHINE_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Scripting
{
    /// <summary>寄存器虚拟机的操作码。</summary>
    enum class RegisterOpcode : UInt8
    {
        /// <summary>空操作。</summary>
        Nop = 0,
        /// <summary>装入立即数。</summary>
        LoadImm = 1,
        /// <summary>寄存器复制。</summary>
        Move = 2,
        /// <summary>加法。</summary>
        Add = 3,
        /// <summary>减法。</summary>
        Sub = 4,
        /// <summary>乘法。</summary>
        Mul = 5,
        /// <summary>除法（整除）。</summary>
        Div = 6,
        /// <summary>取余。</summary>
        Mod = 7,
        /// <summary>取负。</summary>
        Neg = 8,
        /// <summary>内存读取。</summary>
        Load = 9,
        /// <summary>内存写入。</summary>
        Store = 10,
        /// <summary>无条件跳转。</summary>
        Jump = 11,
        /// <summary>为零跳转。</summary>
        JumpIfZero = 12,
        /// <summary>非零跳转。</summary>
        JumpIfNotZero = 13,
        /// <summary>小于跳转。</summary>
        JumpIfLess = 14,
        /// <summary>停机。</summary>
        Halt = 15
    };

    /// <summary>一条寄存器指令。</summary>
    struct RegisterInstruction
    {
        /// <summary>操作码。</summary>
        RegisterOpcode Op = RegisterOpcode::Nop;
        /// <summary>目标/第一个源寄存器。</summary>
        UInt8 Destination = 0;
        /// <summary>第二个源寄存器。</summary>
        UInt8 SourceA = 0;
        /// <summary>第三个源寄存器。</summary>
        UInt8 SourceB = 0;
        /// <summary>立即数（含跳转目标序号）。</summary>
        Int64 Immediate = 0;
    };

    /// <summary>寄存器式虚拟机。</summary>
    class RegisterMachine final
    {
    public:
        /// <summary>寄存器数量。</summary>
        static constexpr Int32 RegisterCount = 32;
        /// <summary>内存单元数量。</summary>
        static constexpr SizeType MemorySize = 1u << 16;

        /// <summary>程序指令。</summary>
        Collections::List<RegisterInstruction> Code;
        /// <summary>寄存器堆。</summary>
        Int64 Registers[RegisterCount] = {};
        /// <summary>内存（64 位单元）。</summary>
        Collections::List<Int64> Memory;
        /// <summary>程序计数器。</summary>
        Int32 ProgramCounter = 0;
        /// <summary>是否已停机。</summary>
        bool Halted = false;
        /// <summary>已执行指令数。</summary>
        Int64 Cycles = 0;

        /// <summary>构造：初始化内存。</summary>
        RegisterMachine()
        {
            Memory.Reserve(MemorySize);
            for (SizeType index = 0; index < MemorySize; ++index)
            {
                Memory.PushBack(0);
            }
        }

        /// <summary>清除寄存器、内存与运行状态（保留程序）。</summary>
        void Reset()
        {
            for (Int32 index = 0; index < RegisterCount; ++index)
            {
                Registers[index] = 0;
            }
            for (SizeType index = 0; index < Memory.Count(); ++index)
            {
                Memory[index] = 0;
            }
            ProgramCounter = 0;
            Halted = false;
            Cycles = 0;
        }

        /// <summary>取寄存器值（越界返回 0）。</summary>
        /// <param name="index">寄存器下标。</param>
        /// <returns>值。</returns>
        [[nodiscard]] Int64 RegisterValue(Int32 index) const noexcept
        {
            if (index < 0 || index >= RegisterCount) { return 0; }
            return Registers[index];
        }

        /// <summary>汇编加载程序（支持 `标签:` 与 `;`/`#` 注释）。</summary>
        /// <param name="text">汇编文本。</param>
        /// <param name="error">可选错误说明（含行号）。</param>
        /// <returns>成功返回 true。</returns>
        static bool Assemble(StringView text, Collections::List<RegisterInstruction>& code,
                             String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            struct RawLine
            {
                StringView Mnemonic;
                StringView OperandText;
                Int32 LineNumber = 0;
            };
            Collections::List<RawLine> lines;
            Collections::List<std::pair<String, Int32>> labels;
            SizeType position = 0;
            Int32 lineNumber = 0;
            while (position <= text.Length())
            {
                SizeType end = position;
                while (end < text.Length() && text.Data()[end] != '\n') { ++end; }
                StringView line = text.SubString(position, end - position);
                if (!line.IsEmpty() && line.Data()[line.Length() - 1] == '\r')
                {
                    line = StringView(line.Data(), line.Length() - 1);
                }
                ++lineNumber;
                SizeType comment = line.IndexOf(';');
                const SizeType hash = line.IndexOf('#');
                if (hash != InvalidIndex && (comment == InvalidIndex || hash < comment))
                {
                    comment = hash;
                }
                if (comment != InvalidIndex) { line = line.SubString(0, comment); }
                StringView trimmed = line.Trim();
                if (!trimmed.IsEmpty())
                {
                    const SizeType colon = trimmed.IndexOf(':');
                    if (colon != InvalidIndex)
                    {
                        const StringView labelName = trimmed.SubString(0, colon).Trim();
                        if (!labelName.IsEmpty())
                        {
                            if (FindLabel(labels, String(labelName)) != nullptr)
                            {
                                SetLineError(error, lineNumber, "标签重复定义");
                                return false;
                            }
                            labels.PushBack({String(labelName),
                                             static_cast<Int32>(lines.Count())});
                        }
                        trimmed = trimmed.SubString(colon + 1).Trim();
                    }
                    if (!trimmed.IsEmpty())
                    {
                        RawLine raw;
                        SizeType space = 0;
                        while (space < trimmed.Length() && trimmed.Data()[space] != ' ' &&
                               trimmed.Data()[space] != '\t')
                        {
                            ++space;
                        }
                        raw.Mnemonic = trimmed.SubString(0, space);
                        raw.OperandText = trimmed.SubString(space).Trim();
                        raw.LineNumber = lineNumber;
                        lines.PushBack(raw);
                    }
                }
                if (end >= text.Length()) { break; }
                position = end + 1;
            }

            Collections::List<RegisterInstruction> assembled;
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                RegisterInstruction instruction;
                if (!AssembleLine(lines[index].Mnemonic, lines[index].OperandText,
                                  lines[index].LineNumber, labels,
                                  static_cast<Int32>(lines.Count()), instruction, error))
                {
                    return false;
                }
                assembled.PushBack(instruction);
            }
            code = std::move(assembled);
            return true;
        }

        /// <summary>汇编加载到本虚拟机（替换现有程序并重置状态）。</summary>
        /// <param name="text">汇编文本。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        bool LoadAssembly(StringView text, String* error = nullptr)
        {
            Collections::List<RegisterInstruction> code;
            if (!Assemble(text, code, error)) { return false; }
            Code = std::move(code);
            Reset();
            return true;
        }

        /// <summary>执行程序。</summary>
        /// <param name="maxSteps">最大执行步数（防止死循环）。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>正常停机或到达程序末尾返回 true。</returns>
        bool Run(SizeType maxSteps = 1000000, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SizeType steps = 0;
            while (!Halted && ProgramCounter >= 0 &&
                   ProgramCounter < static_cast<Int32>(Code.Count()))
            {
                if (steps >= maxSteps)
                {
                    SetError(error, "超出最大步数");
                    return false;
                }
                const RegisterInstruction& instruction = Code[ProgramCounter];
                if (!Execute(instruction, error)) { return false; }
                ++steps;
                ++Cycles;
            }
            Halted = true;
            return true;
        }

        /// <summary>反汇编为文本（每行一条）。</summary>
        /// <returns>汇编文本。</returns>
        [[nodiscard]] String Disassemble() const
        {
            String text;
            const SizeType CodeCount = Code.Count();
            for (SizeType index = 0; index < CodeCount; ++index)
            {
                const RegisterInstruction& instruction = Code[index];
                text.Append(OpcodeName(instruction.Op));
                switch (instruction.Op)
                {
                    case RegisterOpcode::LoadImm:
                        text.Append(" r");
                        AppendInt(text, instruction.Destination);
                        text.Append(", ");
                        AppendInt(text, instruction.Immediate);
                        break;
                    case RegisterOpcode::Move:
                    case RegisterOpcode::Neg:
                        text.Append(" r");
                        AppendInt(text, instruction.Destination);
                        text.Append(", r");
                        AppendInt(text, instruction.SourceA);
                        break;
                    case RegisterOpcode::Add:
                    case RegisterOpcode::Sub:
                    case RegisterOpcode::Mul:
                    case RegisterOpcode::Div:
                    case RegisterOpcode::Mod:
                        text.Append(" r");
                        AppendInt(text, instruction.Destination);
                        text.Append(", r");
                        AppendInt(text, instruction.SourceA);
                        text.Append(", r");
                        AppendInt(text, instruction.SourceB);
                        break;
                    case RegisterOpcode::Load:
                        text.Append(" r");
                        AppendInt(text, instruction.Destination);
                        text.Append(", r");
                        AppendInt(text, instruction.SourceA);
                        text.Append(", ");
                        AppendInt(text, instruction.Immediate);
                        break;
                    case RegisterOpcode::Store:
                        text.Append(" r");
                        AppendInt(text, instruction.Destination);
                        text.Append(", ");
                        AppendInt(text, instruction.Immediate);
                        text.Append(", r");
                        AppendInt(text, instruction.SourceB);
                        break;
                    case RegisterOpcode::Jump:
                        text.Append(' ');
                        AppendInt(text, instruction.Immediate);
                        break;
                    case RegisterOpcode::JumpIfZero:
                    case RegisterOpcode::JumpIfNotZero:
                        text.Append(" r");
                        AppendInt(text, instruction.SourceA);
                        text.Append(", ");
                        AppendInt(text, instruction.Immediate);
                        break;
                    case RegisterOpcode::JumpIfLess:
                        text.Append(" r");
                        AppendInt(text, instruction.SourceA);
                        text.Append(", r");
                        AppendInt(text, instruction.SourceB);
                        text.Append(", ");
                        AppendInt(text, instruction.Immediate);
                        break;
                    default:
                        break;
                }
                text.PushBack('\n');
            }
            return text;
        }

        /// <summary>操作码转小写名称。</summary>
        /// <param name="op">操作码。</param>
        /// <returns>名称。</returns>
        [[nodiscard]] static String OpcodeName(RegisterOpcode op)
        {
            switch (op)
            {
                case RegisterOpcode::Nop: return String("nop");
                case RegisterOpcode::LoadImm: return String("loadimm");
                case RegisterOpcode::Move: return String("mov");
                case RegisterOpcode::Add: return String("add");
                case RegisterOpcode::Sub: return String("sub");
                case RegisterOpcode::Mul: return String("mul");
                case RegisterOpcode::Div: return String("div");
                case RegisterOpcode::Mod: return String("mod");
                case RegisterOpcode::Neg: return String("neg");
                case RegisterOpcode::Load: return String("load");
                case RegisterOpcode::Store: return String("store");
                case RegisterOpcode::Jump: return String("jmp");
                case RegisterOpcode::JumpIfZero: return String("jz");
                case RegisterOpcode::JumpIfNotZero: return String("jnz");
                case RegisterOpcode::JumpIfLess: return String("jl");
                case RegisterOpcode::Halt: return String("halt");
                default: return String("nop");
            }
        }

        /// <summary>解析操作码。</summary>
        /// <param name="text">名称（大小写不敏感）。</param>
        /// <param name="op">输出操作码。</param>
        /// <returns>成功返回 true。</returns>
        static bool TryParseOpcode(StringView text, RegisterOpcode& op)
        {
            const String name(text);
            const String lower = name.ToLower();
            if (lower == String("nop")) { op = RegisterOpcode::Nop; }
            else if (lower == String("loadimm")) { op = RegisterOpcode::LoadImm; }
            else if (lower == String("mov")) { op = RegisterOpcode::Move; }
            else if (lower == String("add")) { op = RegisterOpcode::Add; }
            else if (lower == String("sub")) { op = RegisterOpcode::Sub; }
            else if (lower == String("mul")) { op = RegisterOpcode::Mul; }
            else if (lower == String("div")) { op = RegisterOpcode::Div; }
            else if (lower == String("mod")) { op = RegisterOpcode::Mod; }
            else if (lower == String("neg")) { op = RegisterOpcode::Neg; }
            else if (lower == String("load")) { op = RegisterOpcode::Load; }
            else if (lower == String("store")) { op = RegisterOpcode::Store; }
            else if (lower == String("jmp")) { op = RegisterOpcode::Jump; }
            else if (lower == String("jz")) { op = RegisterOpcode::JumpIfZero; }
            else if (lower == String("jnz")) { op = RegisterOpcode::JumpIfNotZero; }
            else if (lower == String("jl")) { op = RegisterOpcode::JumpIfLess; }
            else if (lower == String("halt")) { op = RegisterOpcode::Halt; }
            else { return false; }
            return true;
        }

    private:
        /// <summary>执行一条指令。</summary>
        /// <param name="instruction">指令。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        bool Execute(const RegisterInstruction& instruction, String* error)
        {
            const auto readRegister = [this, error](UInt8 index, Int64& value) -> bool
            {
                if (index >= RegisterCount)
                {
                    SetError(error, "寄存器越界");
                    return false;
                }
                value = Registers[index];
                return true;
            };
            Int64 left = 0;
            Int64 right = 0;
            switch (instruction.Op)
            {
                case RegisterOpcode::Nop:
                    ++ProgramCounter;
                    return true;
                case RegisterOpcode::LoadImm:
                    if (instruction.Destination >= RegisterCount)
                    {
                        SetError(error, "寄存器越界");
                        return false;
                    }
                    Registers[instruction.Destination] = instruction.Immediate;
                    ++ProgramCounter;
                    return true;
                case RegisterOpcode::Move:
                case RegisterOpcode::Neg:
                {
                    if (!readRegister(instruction.SourceA, left)) { return false; }
                    if (instruction.Destination >= RegisterCount)
                    {
                        SetError(error, "寄存器越界");
                        return false;
                    }
                    Registers[instruction.Destination] =
                        instruction.Op == RegisterOpcode::Neg ? -left : left;
                    ++ProgramCounter;
                    return true;
                }
                case RegisterOpcode::Add:
                case RegisterOpcode::Sub:
                case RegisterOpcode::Mul:
                case RegisterOpcode::Div:
                case RegisterOpcode::Mod:
                case RegisterOpcode::JumpIfLess:
                {
                    if (!readRegister(instruction.SourceA, left) ||
                        !readRegister(instruction.SourceB, right))
                    {
                        return false;
                    }
                    if (instruction.Op == RegisterOpcode::JumpIfLess)
                    {
                        if (left < right) { ProgramCounter = static_cast<Int32>(instruction.Immediate); }
                        else { ++ProgramCounter; }
                        return true;
                    }
                    if ((instruction.Op == RegisterOpcode::Div ||
                         instruction.Op == RegisterOpcode::Mod) && right == 0)
                    {
                        SetError(error, "除数为零");
                        return false;
                    }
                    Int64 result = 0;
                    switch (instruction.Op)
                    {
                        case RegisterOpcode::Add: result = left + right; break;
                        case RegisterOpcode::Sub: result = left - right; break;
                        case RegisterOpcode::Mul: result = left * right; break;
                        case RegisterOpcode::Div: result = left / right; break;
                        default: result = left % right; break;
                    }
                    if (instruction.Destination >= RegisterCount)
                    {
                        SetError(error, "寄存器越界");
                        return false;
                    }
                    Registers[instruction.Destination] = result;
                    ++ProgramCounter;
                    return true;
                }
                case RegisterOpcode::Load:
                case RegisterOpcode::Store:
                {
                    const UInt8 baseIndex = instruction.Op == RegisterOpcode::Load
                                                ? instruction.SourceA
                                                : instruction.Destination;
                    if (baseIndex >= RegisterCount)
                    {
                        SetError(error, "寄存器越界");
                        return false;
                    }
                    const Int64 address = Registers[baseIndex] + instruction.Immediate;
                    if (address < 0 || address >= static_cast<Int64>(MemorySize))
                    {
                        SetError(error, "内存越界");
                        return false;
                    }
                    if (instruction.Op == RegisterOpcode::Load)
                    {
                        if (instruction.Destination >= RegisterCount)
                        {
                            SetError(error, "寄存器越界");
                            return false;
                        }
                        Registers[instruction.Destination] = Memory[static_cast<SizeType>(address)];
                    }
                    else
                    {
                        if (!readRegister(instruction.SourceB, left)) { return false; }
                        Memory[static_cast<SizeType>(address)] = left;
                    }
                    ++ProgramCounter;
                    return true;
                }
                case RegisterOpcode::Jump:
                    ProgramCounter = static_cast<Int32>(instruction.Immediate);
                    return true;
                case RegisterOpcode::JumpIfZero:
                case RegisterOpcode::JumpIfNotZero:
                {
                    if (!readRegister(instruction.SourceA, left)) { return false; }
                    const bool take = instruction.Op == RegisterOpcode::JumpIfZero
                                          ? left == 0
                                          : left != 0;
                    ProgramCounter = take ? static_cast<Int32>(instruction.Immediate)
                                          : ProgramCounter + 1;
                    return true;
                }
                case RegisterOpcode::Halt:
                    Halted = true;
                    return true;
                default:
                    SetError(error, "未知操作码");
                    return false;
            }
        }

        /// <summary>按名称查标签。</summary>
        /// <param name="labels">标签表。</param>
        /// <param name="name">标签名。</param>
        /// <returns>标签下标指针；未找到返回 nullptr。</returns>
        static const Int32* FindLabel(
            const Collections::List<std::pair<String, Int32>>& labels, const String& name)
        {
            for (SizeType index = 0; index < labels.Count(); ++index)
            {
                if (labels[index].first == name) { return &labels[index].second; }
            }
            return nullptr;
        }

        /// <summary>拆分操作数（按逗号）。</summary>
        /// <param name="text">操作数文本。</param>
        /// <param name="parts">输出片段。</param>
        static void SplitOperands(StringView text,
                                  Collections::List<String>& parts)
        {
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text.Data()[end] != ',') { ++end; }
                const StringView piece = text.SubString(start, end - start).Trim();
                if (!piece.IsEmpty()) { parts.PushBack(String(piece)); }
                if (end >= text.Length()) { break; }
                start = end + 1;
            }
        }

        /// <summary>解析寄存器操作数（r0..r31）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="index">输出下标。</param>
        /// <returns>成功返回 true。</returns>
        static bool TryParseRegister(StringView text, UInt8& index)
        {
            if (text.Length() < 2) { return false; }
            if (text.Data()[0] != 'r' && text.Data()[0] != 'R') { return false; }
            Int32 value = 0;
            for (SizeType position = 1; position < text.Length(); ++position)
            {
                const char c = text.Data()[position];
                if (c < '0' || c > '9') { return false; }
                value = value * 10 + (c - '0');
                if (value >= RegisterCount) { return false; }
            }
            index = static_cast<UInt8>(value);
            return true;
        }

        /// <summary>解析整数（支持可选取负号）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool TryParseInt(StringView text, Int64& value)
        {
            const StringView trimmed = text.Trim();
            if (trimmed.IsEmpty()) { return false; }
            SizeType position = 0;
            bool negative = false;
            if (trimmed.Data()[0] == '-' || trimmed.Data()[0] == '+')
            {
                negative = trimmed.Data()[0] == '-';
                ++position;
            }
            if (position >= trimmed.Length()) { return false; }
            Int64 result = 0;
            for (; position < trimmed.Length(); ++position)
            {
                const char c = trimmed.Data()[position];
                if (c < '0' || c > '9') { return false; }
                result = result * 10 + (c - '0');
            }
            value = negative ? -result : result;
            return true;
        }

        /// <summary>解析跳转目标（标签或绝对序号）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="labels">标签表。</param>
        /// <param name="instructionCount">指令总数（用于范围校验）。</param>
        /// <param name="target">输出目标。</param>
        /// <returns>成功返回 true。</returns>
        static bool TryParseTarget(StringView text,
                                   const Collections::List<std::pair<String, Int32>>& labels,
                                   Int32 instructionCount, Int64& target)
        {
            const StringView trimmed = text.Trim();
            if (trimmed.IsEmpty()) { return false; }
            Int64 numeric = 0;
            if (TryParseInt(trimmed, numeric))
            {
                if (numeric < 0 || numeric > instructionCount) { return false; }
                target = numeric;
                return true;
            }
            const Int32* found = FindLabel(labels, String(trimmed));
            if (found == nullptr) { return false; }
            target = *found;
            return true;
        }

        /// <summary>汇编一行。</summary>
        /// <param name="mnemonic">助记符。</param>
        /// <param name="operandText">操作数文本。</param>
        /// <param name="lineNumber">行号。</param>
        /// <param name="labels">标签表。</param>
        /// <param name="instructionCount">指令总数。</param>
        /// <param name="instruction">输出指令。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool AssembleLine(
            StringView mnemonic, StringView operandText, Int32 lineNumber,
            const Collections::List<std::pair<String, Int32>>& labels,
            Int32 instructionCount, RegisterInstruction& instruction, String* error)
        {
            RegisterOpcode op = RegisterOpcode::Nop;
            if (!TryParseOpcode(mnemonic, op))
            {
                SetLineError(error, lineNumber, "未知指令");
                return false;
            }
            Collections::List<String> operands;
            SplitOperands(operandText, operands);
            const auto fail = [error, lineNumber](const char* message)
            {
                SetLineError(error, lineNumber, message);
                return false;
            };
            instruction = RegisterInstruction();
            instruction.Op = op;
            UInt8 registerA = 0;
            UInt8 registerB = 0;
            UInt8 registerC = 0;
            Int64 immediate = 0;
            switch (op)
            {
                case RegisterOpcode::Nop:
                case RegisterOpcode::Halt:
                    if (!operands.IsEmpty()) { return fail("该指令不接受操作数"); }
                    return true;
                case RegisterOpcode::LoadImm:
                    if (operands.Count() != 2) { return fail("操作数数量不符"); }
                    if (!TryParseRegister(StringView(operands[0]), registerA))
                    {
                        return fail("寄存器非法");
                    }
                    if (!TryParseInt(StringView(operands[1]), immediate))
                    {
                        return fail("立即数非法");
                    }
                    instruction.Destination = registerA;
                    instruction.Immediate = immediate;
                    return true;
                case RegisterOpcode::Move:
                case RegisterOpcode::Neg:
                    if (operands.Count() != 2) { return fail("操作数数量不符"); }
                    if (!TryParseRegister(StringView(operands[0]), registerA) ||
                        !TryParseRegister(StringView(operands[1]), registerB))
                    {
                        return fail("寄存器非法");
                    }
                    instruction.Destination = registerA;
                    instruction.SourceA = registerB;
                    return true;
                case RegisterOpcode::Add:
                case RegisterOpcode::Sub:
                case RegisterOpcode::Mul:
                case RegisterOpcode::Div:
                case RegisterOpcode::Mod:
                    if (operands.Count() != 3) { return fail("操作数数量不符"); }
                    if (!TryParseRegister(StringView(operands[0]), registerA) ||
                        !TryParseRegister(StringView(operands[1]), registerB) ||
                        !TryParseRegister(StringView(operands[2]), registerC))
                    {
                        return fail("寄存器非法");
                    }
                    instruction.Destination = registerA;
                    instruction.SourceA = registerB;
                    instruction.SourceB = registerC;
                    return true;
                case RegisterOpcode::Load:
                    if (operands.Count() != 3) { return fail("操作数数量不符"); }
                    if (!TryParseRegister(StringView(operands[0]), registerA) ||
                        !TryParseRegister(StringView(operands[1]), registerB))
                    {
                        return fail("寄存器非法");
                    }
                    if (!TryParseInt(StringView(operands[2]), immediate))
                    {
                        return fail("偏移非法");
                    }
                    instruction.Destination = registerA;
                    instruction.SourceA = registerB;
                    instruction.Immediate = immediate;
                    return true;
                case RegisterOpcode::Store:
                    if (operands.Count() != 3) { return fail("操作数数量不符"); }
                    if (!TryParseRegister(StringView(operands[0]), registerA) ||
                        !TryParseRegister(StringView(operands[2]), registerB))
                    {
                        return fail("寄存器非法");
                    }
                    if (!TryParseInt(StringView(operands[1]), immediate))
                    {
                        return fail("偏移非法");
                    }
                    instruction.Destination = registerA;
                    instruction.SourceB = registerB;
                    instruction.Immediate = immediate;
                    return true;
                case RegisterOpcode::Jump:
                    if (operands.Count() != 1) { return fail("操作数数量不符"); }
                    if (!TryParseTarget(StringView(operands[0]), labels, instructionCount,
                                        immediate))
                    {
                        return fail("跳转目标非法");
                    }
                    instruction.Immediate = immediate;
                    return true;
                case RegisterOpcode::JumpIfZero:
                case RegisterOpcode::JumpIfNotZero:
                    if (operands.Count() != 2) { return fail("操作数数量不符"); }
                    if (!TryParseRegister(StringView(operands[0]), registerA))
                    {
                        return fail("寄存器非法");
                    }
                    if (!TryParseTarget(StringView(operands[1]), labels, instructionCount,
                                        immediate))
                    {
                        return fail("跳转目标非法");
                    }
                    instruction.SourceA = registerA;
                    instruction.Immediate = immediate;
                    return true;
                case RegisterOpcode::JumpIfLess:
                    if (operands.Count() != 3) { return fail("操作数数量不符"); }
                    if (!TryParseRegister(StringView(operands[0]), registerA) ||
                        !TryParseRegister(StringView(operands[1]), registerB))
                    {
                        return fail("寄存器非法");
                    }
                    if (!TryParseTarget(StringView(operands[2]), labels, instructionCount,
                                        immediate))
                    {
                        return fail("跳转目标非法");
                    }
                    instruction.SourceA = registerA;
                    instruction.SourceB = registerB;
                    instruction.Immediate = immediate;
                    return true;
                default:
                    return fail("未知指令");
            }
        }

        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>拼接带行号的错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="lineNumber">行号。</param>
        /// <param name="message">说明。</param>
        static void SetLineError(String* error, Int32 lineNumber, const char* message)
        {
            if (error == nullptr) { return; }
            String text("第 ");
            AppendInt(text, lineNumber);
            text.Append(" 行：");
            text.Append(message);
            *error = std::move(text);
        }

        /// <summary>追加十进制整数。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendInt(String& text, Int64 value)
        {
            if (value < 0)
            {
                text.PushBack('-');
                value = -value;
            }
            char buffer[24];
            SizeType length = 0;
            do
            {
                buffer[length++] = static_cast<char>('0' + value % 10);
                value /= 10;
            } while (value != 0 && length < 24);
            while (length > 0) { text.PushBack(buffer[--length]); }
        }
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_REGISTERMACHINE_H
