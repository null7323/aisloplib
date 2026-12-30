#pragma once

// ============================================================================
//  ASL/Scripting/Disassembler.h
//  字节码反汇编与静态统计（可观测性工具）
//
//  设计取舍：性能分析刻意**不在 VM 热路径插桩**。
//  --------------------------------------------------------------------------
//    给每条指令加计数器会让所有脚本为「可能的 profile」付出一次自增与一次
//    内存写的代价。这里改用编译产物的静态反汇编与指令直方图：能直接看到
//    常量池、跳转目标、名字 ID 与指令分布，足以定位绝大多数热点；
//    真正的动态计数留给宿主自行在 RegisterNative 回调里做。
//
//  用途
//  --------------------------------------------------------------------------
//    * Disassemble：人类可读的逐 chunk 反汇编文本（便于调试编译器）；
//    * Histogram：按操作码统计指令频次（判断脚本是否以全局/字段访问为主）；
//    * Summarize：模块规模的汇总数字。
// ============================================================================

#include "Bytecode.h"

#include <cstdio>
#include <string>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>编译产物的规模汇总。</summary>
    struct ScriptModuleSummary final
    {
        /// <summary>字节码块数。</summary>
        SizeType ChunkCount = 0;
        /// <summary>指令总数。</summary>
        SizeType InstructionCount = 0;
        /// <summary>常量总数。</summary>
        SizeType ConstantCount = 0;
        /// <summary>驻留名字数。</summary>
        SizeType NameCount = 0;
        /// <summary>最大局部槽数。</summary>
        SizeType MaxLocalCount = 0;
    };

    /// <summary>字节码反汇编器与静态统计。</summary>
    class Disassembler final
    {
    public:
        /// <summary>禁用实例化。</summary>
        Disassembler() = delete;

        /// <summary>取操作码名字。</summary>
        /// <param name="op">操作码。</param>
        /// <returns>名字。</returns>
        [[nodiscard]] static const char* OpName(OpCode op) noexcept
        {
            switch (op)
            {
            case OpCode::Constant: return "Constant";
            case OpCode::Undefined: return "Undefined";
            case OpCode::Null: return "Null";
            case OpCode::True: return "True";
            case OpCode::False: return "False";
            case OpCode::Dup: return "Dup";
            case OpCode::Pop: return "Pop";
            case OpCode::GetGlobal: return "GetGlobal";
            case OpCode::SetGlobal: return "SetGlobal";
            case OpCode::SetGlobalDiscard: return "SetGlobalDiscard";
            case OpCode::GetLocal: return "GetLocal";
            case OpCode::GetCapture: return "GetCapture";
            case OpCode::GetLocalCapture: return "GetLocalCapture";
            case OpCode::SetCapture: return "SetCapture";
            case OpCode::SetLocalCapture: return "SetLocalCapture";
            case OpCode::SetCaptureDiscard: return "SetCaptureDiscard";
            case OpCode::SetLocalCaptureDiscard: return "SetLocalCaptureDiscard";
            case OpCode::SetLocal: return "SetLocal";
            case OpCode::SetLocalDiscard: return "SetLocalDiscard";
            case OpCode::IncLocal: return "IncLocal";
            case OpCode::IncField: return "IncField";
            case OpCode::IncFieldDiscard: return "IncFieldDiscard";
            case OpCode::IncIndex: return "IncIndex";
            case OpCode::IncIndexDiscard: return "IncIndexDiscard";
            case OpCode::ModLocalConst: return "ModLocalConst";
            case OpCode::AddLocalLocal: return "AddLocalLocal";
            case OpCode::SubLocalLocal: return "SubLocalLocal";
            case OpCode::MulLocalLocal: return "MulLocalLocal";
            case OpCode::CompareLocalConst: return "CompareLocalConst";
            case OpCode::SwitchJump: return "SwitchJump";
            case OpCode::JumpIfIndexBeyondLength: return "JumpIfIndexBeyondLength";
            case OpCode::GetField: return "GetField";
            case OpCode::GetFieldKeep: return "GetFieldKeep";
            case OpCode::SetField: return "SetField";
            case OpCode::SetFieldDiscard: return "SetFieldDiscard";
            case OpCode::GetIndex: return "GetIndex";
            case OpCode::GetIndexKeep: return "GetIndexKeep";
            case OpCode::GetIndexLocalLocal: return "GetIndexLocalLocal";
            case OpCode::SetIndex: return "SetIndex";
            case OpCode::SetIndexDiscard: return "SetIndexDiscard";
            case OpCode::DeleteField: return "DeleteField";
            case OpCode::DeleteIndex: return "DeleteIndex";
            case OpCode::HasProperty: return "HasProperty";
            case OpCode::Add: return "Add";
            case OpCode::Sub: return "Sub";
            case OpCode::Mul: return "Mul";
            case OpCode::Div: return "Div";
            case OpCode::Mod: return "Mod";
            case OpCode::FloorDiv: return "FloorDiv";
            case OpCode::Pow: return "Pow";
            case OpCode::BitAnd: return "BitAnd";
            case OpCode::BitOr: return "BitOr";
            case OpCode::BitXor: return "BitXor";
            case OpCode::ShiftLeft: return "ShiftLeft";
            case OpCode::ShiftRight: return "ShiftRight";
            case OpCode::ShiftRightUnsigned: return "ShiftRightUnsigned";
            case OpCode::BitNot: return "BitNot";
            case OpCode::Neg: return "Neg";
            case OpCode::Not: return "Not";
            case OpCode::Concat: return "Concat";
            case OpCode::Length: return "Length";
            case OpCode::Typeof: return "Typeof";
            case OpCode::Equal: return "Equal";
            case OpCode::NotEqual: return "NotEqual";
            case OpCode::StrictEqual: return "StrictEqual";
            case OpCode::StrictNotEqual: return "StrictNotEqual";
            case OpCode::Less: return "Less";
            case OpCode::LessEqual: return "LessEqual";
            case OpCode::Greater: return "Greater";
            case OpCode::GreaterEqual: return "GreaterEqual";
            case OpCode::Jump: return "Jump";
            case OpCode::JumpIfFalse: return "JumpIfFalse";
            case OpCode::JumpIfFalseKeep: return "JumpIfFalseKeep";
            case OpCode::JumpIfTrueKeep: return "JumpIfTrueKeep";
            case OpCode::JumpIfNotNullishKeep: return "JumpIfNotNullishKeep";
            case OpCode::MakeArray: return "MakeArray";
            case OpCode::MakeObject: return "MakeObject";
            case OpCode::MakeObjectNamed: return "MakeObjectNamed";
            case OpCode::MakeFunction: return "MakeFunction";
            case OpCode::Call: return "Call";
            case OpCode::CallMethod: return "CallMethod";
            case OpCode::Return: return "Return";
            case OpCode::ObjectKeys: return "ObjectKeys";
            case OpCode::Throw: return "Throw";
            case OpCode::PushHandler: return "PushHandler";
            case OpCode::PopHandler: return "PopHandler";
            case OpCode::AddLocalConst: return "AddLocalConst";
            case OpCode::AddGlobalLocal: return "AddGlobalLocal";
            case OpCode::AddGlobalGlobal: return "AddGlobalGlobal";
            case OpCode::AddGlobalConst: return "AddGlobalConst";
            case OpCode::GetIndexLocalToGlobal: return "GetIndexLocalToGlobal";
            case OpCode::ModLocalToLocal: return "ModLocalToLocal";
            case OpCode::AddFieldGlobalConst: return "AddFieldGlobalConst";
            case OpCode::JumpIfLocalCompareFalse: return "JumpIfLocalCmpFalse";
            case OpCode::JumpIfGlobalCompareFalse: return "JumpIfGlobalCmpFalse";
            case OpCode::JumpIfCompareFalse: return "JumpIfCmpFalse";
            case OpCode::IncLocalJump: return "IncLocalJump";
            case OpCode::CalcLocalConst: return "CalcLocalConst";
            case OpCode::Dup2: return "Dup2";
            case OpCode::AddIndexConst: return "AddIndexConst";
            case OpCode::AddLocalConstJump: return "AddLocalConstJump";
            case OpCode::AddGlobalConstJump: return "AddGlobalConstJump";
            case OpCode::CallGlobalZero: return "CallGlobalZero";
            case OpCode::CallLocalZero: return "CallLocalZero";
            case OpCode::CalcLocalLocal: return "CalcLocalLocal";
            case OpCode::LocalBinaryStore: return "LocalBinaryStore";
            case OpCode::GlobalBinaryStore: return "GlobalBinaryStore";
            case OpCode::IndexUpdateAdd: return "IndexUpdateAdd";
            case OpCode::Halt: return "Halt";
            }
            return "Unknown";
        }

        /// <summary>按操作码统计指令频次。</summary>
        /// <param name="module">编译产物。</param>
        /// <returns>直方图，下标为 OpCode 枚举值。</returns>
        [[nodiscard]] static std::vector<UInt64> Histogram(const ScriptModule& module)
        {
            std::vector<UInt64> counts(static_cast<SizeType>(OpCode::Halt) + 1, 0);
            for (const ScriptChunk& chunk : module.Chunks)
            {
                for (const Instruction& instruction : chunk.Code)
                {
                    const SizeType index = static_cast<SizeType>(instruction.Op);
                    if (index < counts.size()) { ++counts[index]; }
                }
            }
            return counts;
        }

        /// <summary>汇总模块规模。</summary>
        /// <param name="module">编译产物。</param>
        /// <returns>汇总数字。</returns>
        [[nodiscard]] static ScriptModuleSummary Summarize(const ScriptModule& module)
        {
            ScriptModuleSummary summary;
            summary.ChunkCount = module.Chunks.size();
            summary.NameCount = module.Names.Count();
            for (const ScriptChunk& chunk : module.Chunks)
            {
                summary.InstructionCount += chunk.Code.size();
                summary.ConstantCount += chunk.Constants.size();
                if (chunk.LocalCount > summary.MaxLocalCount)
                {
                    summary.MaxLocalCount = chunk.LocalCount;
                }
            }
            return summary;
        }

        /// <summary>把模块反汇编成可读文本。</summary>
        /// <param name="module">编译产物。</param>
        /// <returns>反汇编文本。</returns>
        [[nodiscard]] static std::string Disassemble(const ScriptModule& module)
        {
            std::string text;
            for (SizeType chunkIndex = 0; chunkIndex < module.Chunks.size(); ++chunkIndex)
            {
                const ScriptChunk& chunk = module.Chunks[chunkIndex];
                char header[256] = {};
                std::snprintf(header, sizeof(header),
                              "; === chunk %llu <%s> params=%u locals=%u ===\n",
                              static_cast<unsigned long long>(chunkIndex), chunk.Name.CStr(),
                              chunk.ParameterCount, chunk.LocalCount);
                text += header;
                for (SizeType offset = 0; offset < chunk.Code.size(); ++offset)
                {
                    const Instruction& instruction = chunk.Code[offset];
                    char line[512] = {};
                    std::snprintf(line, sizeof(line), "%04llu  %-18s %6d  %s\n",
                                  static_cast<unsigned long long>(offset),
                                  OpName(instruction.Op), instruction.A,
                                  OperandText(module, chunk, instruction).c_str());
                    text += line;
                }
            }
            return text;
        }

    private:
        /// <summary>生成操作数注释。</summary>
        /// <param name="module">模块。</param>
        /// <param name="chunk">当前块。</param>
        /// <param name="instruction">指令。</param>
        /// <returns>注释文本。</returns>
        [[nodiscard]] static std::string OperandText(const ScriptModule& module,
                                                     const ScriptChunk& chunk,
                                                     const Instruction& instruction)
        {
            const Int32 a = instruction.A;
            switch (instruction.Op)
            {
            case OpCode::Constant:
                if (a >= 0 && a < static_cast<Int32>(chunk.Constants.size()))
                {
                    const ScriptValue& value = chunk.Constants[static_cast<SizeType>(a)];
                    if (value.IsNumber())
                    {
                        const String number = FormatNumberValue(value.AsNumber());
                        return "; " + std::string(ViewOf(number));
                    }
                    if (value.IsString())
                    {
                        return "; \"" + std::string(ViewOf(value.AsString())) + "\"";
                    }
                    return "; literal";
                }
                return "; <bad constant>";
            case OpCode::GetGlobal: case OpCode::SetGlobal:
            case OpCode::SetGlobalDiscard:
            case OpCode::GetField: case OpCode::SetField:
            case OpCode::GetFieldKeep: case OpCode::SetFieldDiscard:
            case OpCode::DeleteField:
            case OpCode::IncField: case OpCode::IncFieldDiscard:
            {
                const std::string_view name = module.Names.View(static_cast<UInt32>(a < 0 ? 0 : a));
                return std::string("; #") + std::to_string(a) + " " + std::string(name);
            }
            case OpCode::GetLocal: case OpCode::SetLocal:
            case OpCode::ModLocalConst:
            case OpCode::GetCapture: case OpCode::GetLocalCapture:
            case OpCode::SetCapture: case OpCode::SetLocalCapture:
            case OpCode::SetCaptureDiscard: case OpCode::SetLocalCaptureDiscard:
                return std::string("; slot ") + std::to_string(a);
            case OpCode::Jump: case OpCode::JumpIfFalse:
            case OpCode::JumpIfFalseKeep: case OpCode::JumpIfTrueKeep:
                return std::string("; -> ") + std::to_string(a);
            case OpCode::MakeFunction:
                if (a >= 0 && a < static_cast<Int32>(module.Chunks.size()))
                {
                    return std::string("; ") + module.Chunks[static_cast<SizeType>(a)].Name.ToStdString();
                }
                return "; <bad chunk>";
            case OpCode::Call:
                return std::string("; argc=") + std::to_string(a);
            case OpCode::MakeArray: case OpCode::MakeObject:
                return std::string("; count=") + std::to_string(a);
            default:
                return std::string();
            }
        }

        public:
        /// <summary>统计字节流中目标字节的个数（SSE2 psadbw 并行累加，标量收尾）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>命中字节数。</returns>
        [[nodiscard]] static SizeType SimdCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType total = 0, index = 0;
            #if ASL_HAS_SSE2
            const __m128i needle = _mm_set1_epi8(static_cast<char>(target));
            const __m128i zero = _mm_setzero_si128();
            __m128i accumulator = zero;
            for (; index + 16 <= length; index += 16)
            {
                const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + index));
                accumulator = _mm_add_epi64(accumulator, _mm_sad_epu8(_mm_cmpeq_epi8(block, needle), zero));
            }
            UInt64 lanes[2] = { 0, 0 };
            _mm_storeu_si128(reinterpret_cast<__m128i*>(lanes), accumulator);
            total += static_cast<SizeType>((lanes[0] + lanes[1]) / 255u);
            #endif
            for (; index < length; ++index) { if (data[index] == target) { ++total; } }
            return total;
        }

        /// <summary>查找目标字节首次出现位置（SSE2 movemask + 尾零计数）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>首次下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType SimdIndexOfByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            if (data == nullptr || length == 0) { return InvalidIndex; }
            SizeType index = 0;
            #if ASL_HAS_SSE2
            const __m128i needle = _mm_set1_epi8(static_cast<char>(target));
            for (; index + 16 <= length; index += 16)
            {
                const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + index));
                const UInt32 mask = static_cast<UInt32>(_mm_movemask_epi8(_mm_cmpeq_epi8(block, needle)));
                if (mask != 0) { return index + static_cast<SizeType>(BitOperations::CountTrailingZeros(mask)); }
            }
            #endif
            for (; index < length; ++index) { if (data[index] == target) { return index; } }
            return InvalidIndex;
        }

        /// <summary>统计两个字节数组相同位置相等的个数（SSE2 并行比较）。</summary>
        /// <param name="first">左侧数组。</param>
        /// <param name="second">右侧数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>相等位置的个数。</returns>
        [[nodiscard]] static SizeType SimdCountEq(const UInt8* first, const UInt8* second, SizeType length) noexcept
        {
            if (first == nullptr || second == nullptr || length == 0) { return 0; }
            SizeType total = 0, index = 0;
            #if ASL_HAS_SSE2
            const __m128i zero = _mm_setzero_si128();
            __m128i accumulator = zero;
            for (; index + 16 <= length; index += 16)
            {
                const __m128i a = _mm_loadu_si128(reinterpret_cast<const __m128i*>(first + index));
                const __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(second + index));
                accumulator = _mm_add_epi64(accumulator, _mm_sad_epu8(_mm_cmpeq_epi8(a, b), zero));
            }
            UInt64 lanes[2] = { 0, 0 };
            _mm_storeu_si128(reinterpret_cast<__m128i*>(lanes), accumulator);
            total += static_cast<SizeType>((lanes[0] + lanes[1]) / 255u);
            #endif
            for (; index < length; ++index) { if (first[index] == second[index]) { ++total; } }
            return total;
        }

        /// <summary>字节数组逐位相等判定（SSE2 块比较 + 标量收尾）。</summary>
        /// <param name="first">左侧数组。</param>
        /// <param name="second">右侧数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>全部相等返回 true。</returns>
        [[nodiscard]] static bool SimdEqual(const UInt8* first, const UInt8* second, SizeType length) noexcept
        {
            if (length == 0) { return true; }
            if (first == nullptr || second == nullptr) { return false; }
            SizeType index = 0;
            #if ASL_HAS_SSE2
            for (; index + 16 <= length; index += 16)
            {
                const __m128i a = _mm_loadu_si128(reinterpret_cast<const __m128i*>(first + index));
                const __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(second + index));
                if (_mm_movemask_epi8(_mm_cmpeq_epi8(a, b)) != 0xFFFF) { return false; }
            }
            #endif
            for (; index < length; ++index) { if (first[index] != second[index]) { return false; } }
            return true;
        }

        /// <summary>按 8 字节字折叠异或（硬件友好的块状摘要，不用于密码学）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>折叠得到的 64 位摘要。</returns>
        [[nodiscard]] static UInt64 SimdXorFold(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            UInt64 result = 0, index = 0;
            for (; index + 8 <= length; index += 8)
            {
                UInt64 word = 0;
                for (SizeType k = 0; k < 8; ++k) { word |= static_cast<UInt64>(data[index + k]) << (k * 8); }
                result ^= word;
            }
            UInt64 tail = 0;
            for (SizeType k = index; k < length; ++k)
            {
                tail |= static_cast<UInt64>(data[k]) << ((k - index) * 8);
            }
            return result ^ tail;
        }

    };
}  // namespace ASL::Scripting
